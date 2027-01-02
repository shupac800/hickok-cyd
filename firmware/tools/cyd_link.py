"""Wireless link to the Hickok CYD.

python tools/cyd_link.py wifi            store WiFi settings on the CYD (USB only, tester disconnected)
python tools/cyd_link.py listen          find the CYD, show live readings and record the session
python tools/cyd_link.py listen --host DEVICE_ADDRESS

A session folder gets log.txt (every firmware line), waves.jsonl.gz (raw sample
windows), live.csv (one row per window) and latest.json (the newest values).
"""
import argparse
import csv
import datetime
import getpass
import gzip
import json
import math
import pathlib
import socket
import sys
import time

import numpy as np

TCP_PORT, UDP_PORT = 5390, 5391
COMMON_NAMES = {0: "bias_hi", 1: "bias_lo", 2: "filament_hi", 3: "current", 4: "grid", 5: "plate", 6: "screen"}
PROFILES = {
    "rev-b": {**COMMON_NAMES, 7: "filament_lo", 8: "line_secondary"},
    "rev-a-2ohm": {**COMMON_NAMES, 7: "line_secondary"},
}
ORDERS = [1, 2, 3, 4, 5, 6, 8, 10, 12]        # as in pod_gm.c
MORE = sorted(ORDERS + [7, 9, 11, 14, 16])    # what the firmware lumps into "other"


def find_port():
    import serial.tools.list_ports
    ports = [p.device for p in serial.tools.list_ports.comports() if p.vid == 0x1A86]  # CH340
    if len(ports) != 1:
        sys.exit(f"Expected one CYD on USB, found {ports or 'none'}. Use --port to choose.")
    return ports[0]


def store_wifi(port):
    import serial
    port = port or find_port()
    print("CYD on", port)
    ssid = input("WiFi name (2.4 GHz network): ").strip("\r\n")
    password = getpass.getpass("WiFi password (not shown): ")
    if not 1 <= len(ssid.encode()) <= 32 or len(password.encode()) > 64:
        sys.exit("The name must be 1 to 32 bytes and the password at most 64.")
    line = f"\nWIFI {ssid.encode().hex()} {password.encode().hex()}\n".encode()
    with serial.Serial(port=None, baudrate=115200, timeout=.2) as p:
        p.port, p.dtr, p.rts = port, False, False
        p.open()
        time.sleep(4)                         # opening the port may restart the CYD
        p.reset_input_buffer()
        for k in range(0, len(line), 8):
            p.write(line[k:k+8])
            p.flush()
            time.sleep(.03)
        end, seen = time.monotonic() + 25, b""
        shown = 0
        while time.monotonic() < end:
            seen += p.read(4096)
            lines = [x for x in seen.decode("utf-8", "replace").split("\n")[:-1] if "POD WIFI" in x]
            for x in lines[shown:]:
                print(x.strip())
            shown = len(lines)
            if any("| connected |" in x for x in lines):
                print("The CYD is on the network.")
                return
    sys.exit("The CYD did not report a connection within 25 seconds.")


def discover(seconds=3.0):
    """Try the router's name for the CYD, then broadcast on every local interface."""
    try:
        return socket.gethostbyname("hickok-cyd")
    except OSError:
        pass
    found = set()
    addresses = {a[4][0] for a in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET)}
    socks = []
    for address in addresses:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
        s.settimeout(.05)
        try:
            s.bind((address, 0))
            socks.append(s)
        except OSError:
            s.close()
    end, ask = time.monotonic() + seconds, 0
    while time.monotonic() < end and not found:
        if time.monotonic() >= ask:
            ask = time.monotonic() + .7
            for s in socks:
                try:
                    s.sendto(b"HICKOK?", ("255.255.255.255", UDP_PORT))
                except OSError:
                    pass
        for s in socks:
            try:
                data, peer = s.recvfrom(64)
                if data.startswith(b"HICKOK-CYD"):
                    found.add(peer[0])
            except OSError:
                pass
    for s in socks:
        s.close()
    return found.pop() if found else None


def parse_slot(text, count):
    f = text.split(" ")
    if len(f) not in (7, 8) or len(f[-1]) != 7 * count:
        raise ValueError("bad sample line")
    d = f[-1]
    step = np.array([int(d[k:k+4], 16) for k in range(0, len(d), 7)])
    code = np.array([int(d[k+4:k+7], 16) for k in range(0, len(d), 7)])
    return {"channel": int(f[1]), "zero": float(f[2]), "per_code": float(f[3]), "offset": float(f[4]),
            "unit": f[6] if len(f) == 8 else "legacy_scaled",
            "at_us": int(f[5]) + np.cumsum(step), "code": code}


def values(slot):
    return (slot["code"] - slot["zero"]) * slot["per_code"] + slot["offset"]


def harmonics(slot, hz, start, orders):
    """Harmonic RMS by order, leftover RMS and fundamental phasor, over whole cycles."""
    t, y = slot["at_us"] * 1e-6, values(slot)
    cycles = math.floor((t[-1] - start) * hz)
    m = (t >= start) & (t <= start + cycles / hz)
    x = 2 * math.pi * hz * (t[m] - start)
    a = np.column_stack([np.ones(m.sum())] + [f(n * x) for n in orders for f in (np.sin, np.cos)])
    c = np.linalg.lstsq(a, y[m], rcond=None)[0]
    rms = {n: float(np.hypot(c[2*i+1], c[2*i+2]) / math.sqrt(2)) for i, n in enumerate(orders)}
    return rms, float(np.std(y[m] - a @ c)), complex(c[1], c[2])


def analyse(wave):
    profile = wave.get("profile")
    names = PROFILES.get(profile, {})
    out = {"kind": wave["kind"], "seq": wave["seq"], "buttons": wave["buttons"], "hz": round(wave["hz"], 4),
           "profile": profile or "unknown", "firmware": wave.get("firmware", "unknown"),
           "mapping_status": "mapped" if names else "profile_required"}
    slots = {s["channel"]: s for s in wave["slots"]}
    unmapped = sorted(set(slots) - names.keys())
    out["unmapped_channels"] = ",".join(map(str, unmapped))
    if names and unmapped:
        out["mapping_status"] = "unknown_channels"
    bad_units = set()
    for ch, s in slots.items():
        if ch not in names:
            continue
        expected = {"mA"} if ch == 3 else {"V"}
        if names[ch] == "line_secondary":
            expected.add("V_secondary_nominal")
        if wave.get("protocol", 1) == 1:
            expected.add("legacy_scaled")
        if s["unit"] not in expected:
            bad_units.add(ch)
    if bad_units:
        out["mapping_status"] = "unit_mismatch"
    for ch, s in slots.items():
        v, name = values(s), names.get(ch, f"channel_{ch}") if ch not in bad_units else f"channel_{ch}"
        if name == "line_secondary" and s["unit"] == "V":
            name = "line_bench"  # Rev A's optional DC bench mode, not T1 AC
        out[name + "_mean"], out[name + "_ac_rms"] = float(v.mean()), float(v.std())
        out[name + "_unit"] = s["unit"]
        out[name + "_min_code"], out[name + "_max_code"] = int(s["code"].min()), int(s["code"].max())
    fil = [ch for ch in slots if ch not in bad_units and names.get(ch) in ("filament_hi", "filament_lo")]
    if len(fil) == 1:
        name = names[fil[0]]
        out["filament_range"] = "low" if fil[0] == 7 else "high"
        for key in ("mean", "ac_rms", "unit"):
            out["filament_" + key] = out[name + "_" + key]
    if names and 4 not in bad_units and wave["kind"] == "M" and 4 in slots and 45 <= wave["hz"] <= 65:
        start = max(s["at_us"][0] for s in slots.values()) * 1e-6
        rms, rest, g = harmonics(slots[4], wave["hz"], start, ORDERS)
        odd = math.sqrt(sum(v * v for n, v in rms.items() if n % 2 and n > 1))
        even = math.sqrt(sum(v * v for n, v in rms.items() if n % 2 == 0))
        out |= {"grid_60": rms[1], "grid_even": even, "grid_odd": odd, "grid_rest": rest,
                "distortion_pct": 100 * math.hypot(odd, rest) / rms[1] if rms[1] > 1e-6 else None}
        full, rest2, _ = harmonics(slots[4], wave["hz"], start, MORE)
        out["grid_harmonics"], out["grid_rest_16"] = {str(n): round(v, 5) for n, v in full.items()}, rest2
        if 3 in slots and 3 not in bad_units:
            i = harmonics(slots[3], wave["hz"], start, ORDERS)[2]
            if rms[1] >= .05:                 # same regression as the firmware, without its rejection
                out["gm_uncensored_us"] = 1000 * (i * g.conjugate()).real / abs(g) ** 2
    return out


FIELDS = ["pc_time", "kind", "seq", "buttons", "hz", "profile", "firmware", "mapping_status", "unmapped_channels",
          "filament_range", "grid_60", "grid_even", "grid_odd", "grid_rest", "grid_rest_16",
          "distortion_pct", "gm_uncensored_us"] + [f"{n}_{k}" for n in
          [*COMMON_NAMES.values(), "filament_lo", "filament", "line_secondary", "line_bench"]
          for k in ("mean", "ac_rms", "unit")]


class Session:
    def __init__(self, folder, quiet=False, profile=None):
        if profile is not None and profile not in PROFILES:
            raise ValueError("unknown hardware profile")
        self.requested_profile = self.profile = profile
        self.firmware = "unknown"
        self.protocol = 1
        self.folder, self.quiet = pathlib.Path(folder), quiet
        self.folder.mkdir(parents=True, exist_ok=True)
        path = self.folder / "live.csv"
        new = not path.exists()
        if not new:
            with path.open(encoding="utf-8", newline="") as existing:
                if next(csv.reader(existing), []) != FIELDS:
                    raise ValueError("CSV schema differs; choose a new session folder")
        self.log = open(self.folder / "log.txt", "a", encoding="utf-8", buffering=1)
        self.waves = gzip.open(self.folder / "waves.jsonl.gz", "at", encoding="utf-8")
        self.table = open(path, "a", encoding="utf-8", newline="", buffering=1)
        self.csv = csv.DictWriter(self.table, FIELDS, extrasaction="ignore")
        if new:
            self.csv.writeheader()
        self.latest, self.wave, self.raw, self.lost, self.last_seq, self.shown = {}, None, None, 0, None, 0
        self.flushed = time.monotonic()

    def line(self, text):
        stamp = datetime.datetime.now().isoformat(timespec="milliseconds")
        kind, rest = text[:1], text[2:]
        if kind == "W":
            f = rest.split()
            self.wave = {"kind": f[0], "seq": int(f[1]), "start_us": int(f[2]), "hz": float(f[3]),
                         "buttons": int(f[4]), "count": int(f[5]), "slots": [],
                         "profile": self.profile, "firmware": self.firmware, "protocol": self.protocol}
            self.raw = [text]
        elif kind == "S" and self.wave:
            self.wave["slots"].append(parse_slot(text, self.wave["count"]))
            self.raw.append(text)
        elif kind == "E" and self.wave:
            self.finish(stamp)
        else:
            self.log.write(f"{stamp} {text}\n")
            if kind == "H":
                fields = rest.split()
                metadata = dict(x.split("=", 1) for x in fields[2:] if "=" in x)
                source_profile = metadata.get("profile")
                self.protocol = 2 if fields[:2] == ["hickok-cyd", "2"] else 1
                self.profile = source_profile if self.protocol == 2 and source_profile in PROFILES else None
                if fields[:2] == ["hickok-cyd", "1"]:
                    self.profile = self.requested_profile
                if source_profile and self.requested_profile and source_profile != self.requested_profile:
                    self.profile = None  # never override contradictory source identity
                self.firmware = metadata.get("firmware", "unknown")
                self.wave = None
            if kind in "HN":
                self.latest["link"] = rest
                if kind == "H" and not self.quiet:
                    print(stamp, rest)

    def finish(self, stamp):
        wave, self.wave = self.wave, None
        self.waves.write(json.dumps({"pc_time": stamp, "profile": wave["profile"], "protocol": wave["protocol"],
                                     "firmware": wave["firmware"], "raw": self.raw}) + "\n")
        if self.last_seq is not None and wave["seq"] > self.last_seq + 1:
            self.lost += wave["seq"] - self.last_seq - 1
        self.last_seq = wave["seq"]
        row = analyse(wave)
        if row["mapping_status"] != "mapped":
            self.log.write(f"{stamp} PC channel mapping unavailable: {row['mapping_status']} "
                           f"channels={row['unmapped_channels']} (raw retained)\n")
        self.csv.writerow({"pc_time": stamp, **row})
        self.latest |= {"pc_time": stamp, wave["kind"]: row, "windows_missed": self.lost}
        temporary = self.folder / "latest.tmp"
        temporary.write_text(json.dumps(self.latest, indent=1), encoding="utf-8")
        try:
            temporary.replace(self.folder / "latest.json")
        except PermissionError:
            pass                              # someone is reading it; the next one will do
        now = time.monotonic()
        if now - self.flushed > 5:
            self.waves.flush()
            self.flushed = now
        if wave["kind"] == "M" and not self.quiet and now - self.shown >= 1:
            self.shown = now
            show = lambda k, f: format(row[k], f) if row.get(k) is not None else "---"
            print(f"{stamp[11:19]} buttons 0x{row['buttons']:02x} | grid {show('grid_60', '.3f')} V, ripple "
                  f"{show('grid_even', '.3f')} V, distortion {show('distortion_pct', '.0f')}% | plate "
                  f"{show('current_mean', '.1f')} mA | Gm uncensored {show('gm_uncensored_us', '.0f')}", flush=True)

    def close(self):
        for f in (self.waves, self.log, self.table):
            f.close()


def receive(host, port, session, stop=None):
    """Read one connection until it closes."""
    with socket.create_connection((host, port), timeout=6) as s:
        session.profile, session.firmware, session.protocol = session.requested_profile, "unknown", 1
        session.wave = None  # a reconnect cannot inherit the previous device's identity
        s.settimeout(8)
        rest = b""
        while not (stop and stop()):
            data = s.recv(65536)
            if not data:
                return
            *lines, rest = (rest + data).split(b"\n")
            for one in lines:
                try:
                    session.line(one.decode("utf-8", "replace").rstrip("\r"))
                except (ValueError, IndexError) as error:
                    session.wave = None
                    session.log.write(f"PC could not read a line: {error}\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="action", required=True)
    w = sub.add_parser("wifi")
    w.add_argument("--port")
    r = sub.add_parser("listen")
    r.add_argument("--host")
    r.add_argument("--out")
    r.add_argument("--seconds", type=float)
    r.add_argument("--profile", choices=PROFILES, help="Explicit hardware identity for old protocol-1 streams")
    a = parser.parse_args()
    if a.action == "wifi":
        return store_wifi(a.port)
    root = pathlib.Path(__file__).resolve().parents[1] / "build" / "sessions"
    session = Session(a.out or root / datetime.datetime.now().strftime("%Y%m%d-%H%M%S"), profile=a.profile)
    print("Recording to", session.folder, flush=True)
    end = time.monotonic() + a.seconds if a.seconds else math.inf
    waiting = False
    try:
        while time.monotonic() < end:
            host = a.host or discover()
            if host:
                waiting = False
                print("Connecting to", host, flush=True)
                try:
                    receive(host, TCP_PORT, session, lambda: time.monotonic() >= end)
                except OSError as error:
                    print("Link lost:", error, flush=True)
            elif not waiting:
                waiting = True
                print("Looking for the CYD...", flush=True)
            time.sleep(1)
    except KeyboardInterrupt:
        pass
    finally:
        session.close()


if __name__ == "__main__":
    main()
