"""Deterministic host entry point: python tests/run_tests.py [--cc path/to/cc]."""
import argparse
import pathlib
import os
import shutil
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--cc", default=shutil.which("cc") or shutil.which("gcc") or
                    ("C:/msys64/mingw64/bin/gcc.exe" if sys.platform == "win32" else "cc"))
parser.add_argument("--only", action="append", help="Run a named host case; may be repeated.")
args = parser.parse_args()
if sys.platform == "win32":
    os.environ["PATH"] = str(pathlib.Path(args.cc).resolve().parent) + os.pathsep + os.environ["PATH"]
dest = root / "build" / "host-tests"
dest.mkdir(parents=True, exist_ok=True)
cases = [(name, name, sources, []) for name, sources in {
    "pod_wave": ["pod_line"], "pod_grid": ["pod_line"],
    "pod_filament": ["pod_line"], "pod_range": ["pod_range"],
    "pod_gm": ["pod_gm", "pod_test", "pod_line"], "pod_test": ["pod_test"],
    "pod_cal_sample": ["pod_cal_sample"], "pod_message": ["pod_message"],
}.items()]
cases += [
    ("pod_gm_a2", "pod_gm", ["pod_gm", "pod_test", "pod_line"], ["-DPOD_A_CURRENT=1"]),
    ("pod_calibration_a", "pod_calibration", ["pod_calibration"], []),
    ("pod_calibration_a2", "pod_calibration", ["pod_calibration"], ["-DPOD_A_CURRENT=1"]),
    ("pod_cal_ui_a2", "pod_cal_ui", ["pod_cal_ui", "pod_cal_sample", "pod_calibration"], ["-DPOD_A_CURRENT=1"]),
    ("pod_cal_ui_revb", "pod_cal_ui", ["pod_cal_ui", "pod_cal_sample", "pod_calibration"], ["-DPOD_REV_B=1", "-DPOD_INTEGRATED=1"]),
]
# Exercise the integrated estimator explicitly under the public Rev B profile.
cases = [("pod_gm_revb" if name == "pod_gm" else name, test, sources,
          ["-DPOD_REV_B=1", "-DPOD_INTEGRATED=1"] if name == "pod_gm" else defines)
         for name, test, sources, defines in cases]
if args.only:
    unknown = set(args.only) - {case[0] for case in cases}
    if unknown:
        parser.error("Unknown host case(s): " + ", ".join(sorted(unknown)))
    cases = [case for case in cases if case[0] in args.only]
for name, test, sources, defines in cases:
    exe = dest / (name + (".exe" if sys.platform == "win32" else ""))
    command = [args.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(root / "main"),
               "-I", str(root / "tests" / "stubs"), *defines,
               "-I", str(root / "main"),
               str(root / "tests" / (test + "_test.c"))]
    command += [str(root / "main" / (s + ".c")) for s in sources]
    subprocess.run(command + ["-lm", "-o", str(exe)], cwd=root, check=True)
    subprocess.run([str(exe)], cwd=root, check=True)
print(f"All {len(cases)} firmware host suites passed.")
