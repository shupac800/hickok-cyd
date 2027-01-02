# Firmware

## Compiling, loading and using it

The firmware runs on the display's ESP32. It is written in C for ESP-IDF 6.0.2, with no Arduino or PlatformIO code. It was developed on a Hosyond 3.5-inch ESP32-32E display, model E32R35T. The 4.0-inch E32R40T uses the same pin assignments and should also work. Other "CYD" displays will not; see [which display to buy](hardware.md#which-display-to-buy).

## 1. Compile it

1. Install [ESP-IDF v6.0.2](https://github.com/espressif/esp-idf/tree/v6.0.2) following Espressif's instructions.
2. Open an ESP-IDF terminal and change to this repository's `firmware` folder. On Windows, keep the repository in a short path such as `C:\hickok-cyd`, because long paths can break the compiler.
3. Run:

```text
idf.py -B build-rev-b -DIDF_TARGET=esp32 -DPOD_REV_B=ON -DPOD_A_CURRENT=OFF build
```

To add Wi-Fi logging, append `-DPOD_WIFI=ON` and use a new folder name such as `build-rev-b-wifi`.

The `POD_A_CURRENT` option is for the author's prototype, whose board files are not published. It reads different inputs and uses a different current scale, so leave it off.

## 2. Load it onto the display

**Disconnect the display from the Pod and the tester first.** Then connect USB and run this, using your own port and build folder:

```text
idf.py -B build-rev-b -p COM3 flash monitor
```

The display uses a CH340 USB chip, which may need a driver. Press `Ctrl+]` to leave the monitor. Updating the firmware keeps saved calibration. Erasing the flash deletes it.

With nothing connected, the display should light up and show dashes (`---`) in most boxes.

## 3. Using the display

The dashboard has eight boxes: bias, filament, grid signal, plate voltage, screen voltage, Line Adj, plate current and Gm. An asterisk beside a name means that input has been calibrated. The row at the bottom shows the push buttons, and a button lights when pressed.

### Taking a Gm reading

1. Set up the tube on the 539A as usual.
2. Press and hold P4. Adjust LINE ADJUST, then bias, then check the line again.
3. Wait two or three seconds after the last adjustment before reading.
4. Release P4. The Gm and plate-current boxes keep the last good reading.

The Gm figure is the average of up to five readings, covering about three seconds. It starts over with each press of P4. The touchscreen shows Gm in microsiemens, which are the same as Hickok's micromhos.

When current has no measurable grid-frequency response, the numeric fit remains visible in amber with `?` and `Path unverified`. The log says `no measurable response / current path unverified`. This can reflect a nonresponding tube, a disconnected or bypassed path, or response below the diagnostic floor; it is not a bad-tube verdict. The reading is excluded from the average and is not held after P4 release. A small resolved response, including a near-zero in-phase result with measurable quadrature response, retains the normal calculation.

The gas test also works. Press P5, wait for `Now add P6`, then add P6 while still holding P5. The touchscreen shows the change in bias and plate current. It needs the bias inputs calibrated. For P1, P2, P3 and P7, use the 539A's own analog meter.

### Messages

| Message | Meaning |
| --- | --- |
| `Press P4` | Ready |
| `Measuring...` | Waiting for the reading to settle |
| `Live reading` / `Reading held` | P4 is down / showing the last reading after release |
| `No reading yet` | P4 was released too soon, or contact was lost |
| `Not calibrated` | Gm needs both the grid and plate-current inputs calibrated |
| `See other boxes` | One of the other inputs is missing or bad. Gm needs all of them, including Line Adj |
| `Grid distortion` | Usually appears while you are adjusting line or bias. Wait for it to settle |
| `No signal` | No plate-current waveform. Check J1 pins 15 and 16, and see the plate-cap note in the [wiring guide](hookup.md#3-plate-current-connection) |
| `Path unverified` | No measurable current response; numeric fit is diagnostic and cannot be held |
| `No grid signal` | The selected Gm range is not supplying a grid signal |
| `OVERLOAD` | The input is outside its range |
| `---` in every box | No data from the Pod. Check its power and SPI wiring |
| `Button cable?` | No data from SwitchSense |

### Settings

Settings has the light or dark theme, 180-degree rotation, screen saver delay and touch alignment. Line Adj mode is fixed. The firmware version is at the lower right.

## 4. Logging over Wi-Fi (optional)

This sends readings and raw waveforms to one PC, so you can record data without a USB cable. The PC cannot send commands to the display.

Install the Python packages from the repository's top folder. The tool needs `pyserial` and `numpy`:

```text
python -m pip install pyserial==3.5 numpy
```

Then, from the `firmware` folder:

1. Disconnect the display from the Pod and tester, and connect USB. Run `python tools/cyd_link.py wifi` and type your network name and password. The network must be 2.4 GHz.
2. Unplug USB. Installation is subject to the [hardware safety notes](hardware.md#insulate-the-display).
3. Run `python tools/cyd_link.py listen`. If it cannot find the display, add `--host` and the display's IP address.

Recordings go in `firmware/build/sessions`. Each has a text log, a CSV of readings and the raw waveforms.

Protocol 2 identifies the hardware profile, firmware version and each waveform's units. Rev B channel 2 is high filament, 7 is low filament, and 8 is Line Adj's transformer secondary. The CSV keeps separate `filament_hi` and `filament_lo` columns, plus the selected `filament` value and `filament_range`. `line_secondary_ac_rms` is in nominal secondary volts (`V_secondary_nominal`), about 0.397 V at a nominal 120 V primary. It is not a calibrated primary reading; the dashboard applies a separate conversion and calibration that these waveform fields do not carry. Raw ADC codes and timestamps remain in `waves.jsonl.gz`.

Old protocol-1 streams lack hardware identity. Specify `listen --profile rev-b` or `--profile rev-a-2ohm` only for the known source board. Legacy profile channel 7 remains line input; the receiver labels its supplied scale `legacy_scaled`. With no known profile, it retains raw data and reports unavailable channel mapping instead of assigning physical names. Use a new session folder for the revised CSV schema. `gm_uncensored_us` is PC waveform regression without the display's button, calibration and quality gates; it is not an accepted display result.

Anyone on the same network can read this data, and the Wi-Fi password is stored unencrypted in the display. Use a network you trust. The link uses UDP port 5391 and TCP port 5390.

## 5. Running the tests

The measurement code can be tested on a PC with no hardware. You need Python, `numpy` and a C compiler such as GCC. From the `firmware` folder:

```text
python tests/run_tests.py --cc gcc
python tests/cyd_link_test.py
```

These check the calculations, button handling and calibration storage. They cannot check your wiring or your boards.

## 6. Where things are in the code

| File in `firmware/main` | Purpose |
| --- | --- |
| `main.c` | Startup, sampling, dashboard |
| `board.h` | Display pin assignments |
| `pod_profile.h` | Plate-current scaling |
| `pod_line.c` | AC and DC measurement |
| `pod_gm.c` | Gm calculation |
| `pod_test.c`, `pod_switches.c` | Button handling |
| `pod_range.c` | Range switching |
| `pod_calibration.c`, `pod_cal_ui.c` | Calibration storage and screens |
| `pod_message.c` | Text of the screen messages |
| `pod_net.c` | Wi-Fi logging |

The line input is named `LINE_AUX` in the code and logs, and "Line Adj" on the screen.
