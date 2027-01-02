"""PC receiver against a stand-in CYD: python tests/cyd_link_test.py"""
import json
import csv
import gzip
import math
import pathlib
import socket
import sys
import tempfile
import threading

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
import cyd_link as link


def slot(ch, zero, per_code, offset, f, first, unit=None):
    out, last = "", first
    for k in range(400):
        t = first + 500 * k + (k * 7) % 12
        code = round(zero + (f(t * 1e-6) - offset) / per_code)
        out += f"{t - last if k else 0:04x}{code:03x}"
        last = t
    return f"S {ch} {zero} {per_code} {offset} {first} " + (f"{unit} " if unit else "") + out + "\n"


w = 2 * math.pi * 60
grid = lambda t: .2 * 2**.5 * math.sin(w*t) + .5 * math.cos(2*w*t) + .03 * 2**.5 * math.sin(3*w*t)
current = lambda t: 47 + 5.6 * .2 * 2**.5 * math.sin(w*t)
wave = ("W M 7 123456 60.000000 16 400\n" + slot(4, 2048, .00287, 0, grid, 100,"V") +
        slot(3, 2048, .067, .344, current, 300,"mA") + "E\n")
data = ("H hickok-cyd 2 profile=rev-a-2ohm firmware=test heap=1\nL POD INPUTS | hello\n" + wave + wave.replace("W M 7", "W M 9") +
        "W M 10 1 60 0 400\nS 4 broken\nE\nN rssi=-50\n").encode()
server = socket.create_server(("127.0.0.1", 0))


def serve():
    c, _ = server.accept()
    for k in range(0, len(data), 777):  # split lines across packets
        c.sendall(data[k:k+777])
    c.close()


threading.Thread(target=serve, daemon=True).start()
with tempfile.TemporaryDirectory() as folder:
    s = link.Session(folder, quiet=True)
    link.receive("127.0.0.1", server.getsockname()[1], s)
    s.close()
    latest = json.loads((pathlib.Path(folder) / "latest.json").read_text())
    log = (pathlib.Path(folder) / "log.txt").read_text()
    rows = (pathlib.Path(folder) / "live.csv").read_text().splitlines()
m = latest["M"]
near = lambda a, b, tol: abs(a - b) <= tol or sys.exit(f"{a} is not {b}")
near(m["grid_60"], .2, .001)
near(m["grid_even"], .5 / 2**.5, .001)
near(m["grid_odd"], .03, .001)
near(m["distortion_pct"], 15, 1)
near(m["current_mean"], 47, .1)
near(m["gm_uncensored_us"], 5600, 60)
assert m["seq"] == 9 and latest["windows_missed"] == 1 and len(rows) == 3
assert "hello" in log and "could not read" in log

def record(text, profile=None):
    """Use the real socket receiver, session parser and on-disk CSV/JSON/gzip."""
    with socket.create_server(("127.0.0.1", 0)) as fake:
        def send():
            with fake.accept()[0] as client:
                encoded = text.encode()
                for k in range(0, len(encoded), 503):
                    client.sendall(encoded[k:k+503])
        sender = threading.Thread(target=send)
        sender.start()
        with tempfile.TemporaryDirectory() as folder:
            session = link.Session(folder, quiet=True, profile=profile)
            link.receive("127.0.0.1", fake.getsockname()[1], session)
            session.close()
            path = pathlib.Path(folder)
            rows = list(csv.DictReader((path / "live.csv").open(newline="")))
            latest = json.loads((path / "latest.json").read_text())
            with gzip.open(path / "waves.jsonl.gz", "rt") as raw:
                windows = [json.loads(line) for line in raw]
            log = (path / "log.txt").read_text()
        sender.join()
    return rows, latest, windows, log

filament = lambda t: 6.3 * 2**.5 * math.sin(w*t)
line = lambda t: .397 * 2**.5 * math.sin(w*t)
for ch in (2, 7):
    samples = slot(ch,2048,.005,0,filament,100,"V") + slot(8,2048,.001,0,line,300,"V_secondary_nominal")
    text = "H hickok-cyd 2 profile=rev-b firmware=test\nW M 1 0 60 8 400\n" + samples + "E\n"
    rows, latest, raw, log = record(text)
    row = rows[0]
    near(float(row["filament_ac_rms"]),6.3,.04)
    near(float(row["line_secondary_ac_rms"]),.397,.004)
    assert row["filament_range"] == ("low" if ch==7 else "high")
    assert row["line_secondary_unit"] == "V_secondary_nominal" and row["filament_unit"] == "V"
    assert row["mapping_status"] == "mapped" and row["profile"] == "rev-b"
    assert not row["line_bench_ac_rms"] and "line_ac_rms" not in row
    assert raw[0]["profile"] == "rev-b" and raw[0]["raw"][1:]==samples.strip().splitlines()
    assert "primary" not in " ".join(latest["M"])  # no invented accepted primary value

legacy = ("H hickok-cyd 1 heap=1\nW M 1 0 60 8 400\n" +
          slot(2,2048,.005,0,filament,100) + slot(7,2048,.001,0,line,300) + "E\n")
rows, latest, raw, log = record(legacy,"rev-a-2ohm")
near(float(rows[0]["line_secondary_ac_rms"]),.397,.004)
near(float(rows[0]["filament_ac_rms"]),6.3,.04)
assert rows[0]["line_secondary_unit"] == "legacy_scaled" and not rows[0]["filament_lo_ac_rms"]
rows, latest, raw, log = record(legacy)
assert rows[0]["mapping_status"] == "profile_required" and not rows[0]["line_secondary_ac_rms"]
assert "mapping unavailable" in log and len(raw)==1 and "channel_7_ac_rms" in latest["M"]
# Profile override also supports pre-metadata Rev B, without primary claims.
old_b = legacy.replace("S 7 ","S 8 ")
rows, _, _, _ = record(old_b,"rev-b")
near(float(rows[0]["line_secondary_ac_rms"]),.397,.004)
# Unknown channels/profile and conflicting identities cannot borrow old mappings.
rows, _, raw, log = record(text.replace("S 8 ","S 19 "))
assert rows[0]["mapping_status"] == "unknown_channels" and "19" in log and len(raw)==1
rows, _, _, _ = record(text,"rev-a-2ohm")
assert rows[0]["mapping_status"] == "profile_required"
rows, _, _, _ = record(text + legacy)
assert rows[-1]["mapping_status"] == "profile_required"
rows, latest, raw, _ = record(text.replace("V_secondary_nominal","mA"))
assert rows[0]["mapping_status"] == "unit_mismatch" and not rows[0]["line_secondary_ac_rms"]
assert "channel_8_ac_rms" in latest["M"] and len(raw)==1
# Old Rev A bench DC keeps its distinct quantity instead of becoming line AC.
bench = text.replace("profile=rev-b","profile=rev-a-2ohm").replace("S 8 ","S 7 ").replace("V_secondary_nominal","V")
rows, _, _, _ = record(bench)
assert rows[0]["line_bench_unit"] == "V" and not rows[0]["line_secondary_ac_rms"]
print("cyd_link_test PASS")
