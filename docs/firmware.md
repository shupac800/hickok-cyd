# Firmware build and optional telemetry

## Two explicit hardware profiles, no hardware programming in this release process

**Toolchain:** ESP-IDF v6.0.2, target esp32, Xtensa GCC 15.2.0<br>
**Display:** Hosyond E32R35T-family 480 by 320 SPI display; verify actual board and pinout.

## Executive summary

The public source supports modified Rev A and unbuilt Rev B. It includes local display/touch code rather than relying on private sibling projects. Wi-Fi is optional and disabled by default. The publication process builds images but does not connect to a serial device, flash a board or interrupt live telemetry.

## 1. Build from the public entry point

Install the official [ESP-IDF v6.0.2 toolchain](https://github.com/espressif/esp-idf/tree/v6.0.2) using its normal platform instructions, activate its environment, and run these commands from the repository's `firmware` directory. Windows users should use the ESP-IDF PowerShell environment. Use a short checkout/build path on Windows to avoid native compiler path-length limits. Use a separate build directory for each profile and explicitly select the target on a clean configuration. No PlatformIO or Arduino dependency is required.

```text
idf.py -B build-rev-a -DIDF_TARGET=esp32 -DPOD_A_CURRENT=ON -DPOD_REV_B=OFF build
idf.py -B build-rev-b -DIDF_TARGET=esp32 -DPOD_REV_B=ON -DPOD_A_CURRENT=OFF build
```

Selecting neither or both is a configuration error. Original voltage-only Rev A and superseded integrated prototypes are not public build options. Rev A requires the documented J4 restuff, the 2 ohm daughterboard and host-side power confirmation. Rev B requires its own unbuilt hardware design and has a different 0.5 ohm scaling and calibration store. Do not select a profile by guessing from a quiet ADC pedestal.

For optional wireless builds, add `-DPOD_WIFI=ON` to the appropriate command and use a new build directory (for example `build-rev-a-wifi`). `sdkconfig.defaults` is supplied; local generated `sdkconfig` is not versioned. The expected display/sampling settings include 240 MHz CPU, 1000 Hz RTOS tick, 4 MB flash and UART 115200. Verify flash/partition requirements against the actual board before any separately authorized programming.

The compiled application is `hickok_pod_cyd.bin` under its build directory. This release intentionally distributes source and no flashable image: the public assets, revision identifiers and Line Adj label differ from the running private build, and these exact public images have not been hardware tested. Building successfully does not verify safe programming or connection to a tester.

## 2. Host tests and dependencies

From `firmware`, run:

```text
python tests/run_tests.py --cc gcc
python tests/cyd_link_test.py
```

Select an installed native C compiler with `--cc` if necessary. The suites use C11 and warnings as errors. They exercise waveform integration, grid extraction, filament RMS, range selection, effective Gm, button epochs, stale/invalid captures, calibration persistence, physical crest limits and calibration UI validation. They do not simulate leakage, creepage, sensor phase, EMC or electrical fault energy.

Python 3.13 and ESP-IDF's supported Python environment were used locally; consult [validation](validation.md) for exact results. Firmware dependencies come from ESP-IDF v6.0.2; no vendored network stack or third-party component manager downloads are needed. Optional host telemetry uses pyserial 3.5. Documentation/font tools use Markdown 3.10.2 and Pillow 11.2.1, pinned in `requirements-tools.txt`. Generated font data is checked in so those two packages are not needed to compile firmware. `third_party/` contains the licensed DejaVu Sans Mono Bold input and its notices.

## 3. Wi-Fi and service isolation

The network code sends read-only logs and timestamped sample windows to one client, using discovery and a TCP stream. It accepts no remote control commands. Discovery and stream ports are 5391/UDP and 5390/TCP. The stream is unauthenticated and unencrypted; use only a trusted local network. Credentials are provisioned locally and stored unencrypted in the device's NVS. No credential, NVS backup, session recording or device address belongs in this repository or an issue report.

Provisioning requires a separately qualified **USB-only** service state: tester, Pod and peripheral harnesses physically disconnected and hazardous sources absent. Then `python tools/cyd_link.py wifi` asks interactively for network name and password without echoing the password. A Wi-Fi-enabled build is required. Do not put credentials into source, command-line arguments, build definitions or logs. After disconnecting PC USB and establishing a qualified tester installation, `python tools/cyd_link.py listen` discovers the display; `--host DEVICE_ADDRESS` is an optional manual address supplied locally. The tool writes private session files; keep them outside this repository.

**Never attach PC USB while the CYD is wired to the tester.** No serial device was opened during publication. Wi-Fi is an observation aid, not an isolation component or a protection mechanism. The prototype's running wireless session is independent of the new source tree.

## 4. Release changes and behavior

The public display says “Line Adj”; `LINE_AUX` channel, calibration and telemetry identifiers remain stable. The original logo screensaver is replaced with an original moving geometric block, and the privately rasterized Consolas font is replaced by licensed DejaVu Sans Mono Bold in the same fixed cell sizes. Those visual changes require a hardware screen check. The earliest application action requests backlight on; ROM/bootloader behavior before the application is outside that claim.

Current and grid windows retain their own timestamps. A valid P4 epoch must remain settled and unchanged during acquisition; stale, overloaded, short, interrupted, uncalibrated or missing data suppress the computed result. HOLD keeps its original capture conditions. Optical failure invalidates capture. P4 locking is observed only; firmware cannot release the mechanism or cut power. The current source includes averaging and capture policy from the working prototype, with the physical limitations in the calibration note.
