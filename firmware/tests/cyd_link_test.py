"""PC receiver against a stand-in CYD: python tests/cyd_link_test.py"""
import json
import math
import pathlib
import socket
import sys
import tempfile
import threading

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))
import cyd_link as link


def slot(ch, zero, per_code, offset, f, first):
    out, last = "", first
    for k in range(400):
        t = first + 500 * k + (k * 7) % 12
        code = round(zero + (f(t * 1e-6) - offset) / per_code)
        out += f"{t - last if k else 0:04x}{code:03x}"
        last = t
    return f"S {ch} {zero} {per_code} {offset} {first} {out}\n"


w = 2 * math.pi * 60
grid = lambda t: .2 * 2**.5 * math.sin(w*t) + .5 * math.cos(2*w*t) + .03 * 2**.5 * math.sin(3*w*t)
current = lambda t: 47 + 5.6 * .2 * 2**.5 * math.sin(w*t)
wave = ("W M 7 123456 60.000000 16 400\n" + slot(4, 2048, .00287, 0, grid, 100) +
        slot(3, 2048, .067, .344, current, 300) + "E\n")
data = ("H hickok-cyd 1 heap=1\nL POD INPUTS | hello\n" + wave + wave.replace("W M 7", "W M 9") +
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
print("cyd_link_test PASS")
