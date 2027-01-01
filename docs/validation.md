# What has been tested

## Test results for release v0.1.2, and what they do not cover

**In short:** Rev A works in one tester. Rev B exists only on paper. The published firmware compiles and passes its PC tests, but this exact version has not been run on a display.

## 1. On real hardware

These results come from a Rev A build running an earlier build of this firmware.

| Item | Result |
| --- | --- |
| Dashboard readings in a 539A | Working |
| Plate current and Gm | Working. Compared with the tester's meter on one 6L6GC and one section of a 12AU7; see the [README](../README.md#results-so-far) |
| Filament readings on low settings | Working down to the 0.6 V setting. Accuracy there was not measured |
| SwitchSense | Detects all eight button positions |
| Wi-Fi logging | Working |
| Rev B | Never built |

## 2. Firmware

All four builds compile with ESP-IDF 6.0.2: Rev A and Rev B, each with and without Wi-Fi. The PC tests pass. They cover the measurement calculations, Gm, button handling, range switching, calibration and the Wi-Fi link.

The hardware results above came from an earlier build. The font, screen saver, version label and the "Line Adj" name have changed since then, so check the screens when you first load this version. File sizes and checksums for the test builds are in [`validation-builds.json`](validation-builds.json).

## 3. Schematics and board layouts

These are results from KiCad 10.0.8's own checks. ERC checks the schematic. DRC checks the layout.

| Design | ERC messages | DRC messages | Unconnected | Notes |
| --- | ---: | ---: | ---: | --- |
| Rev A Pod | 2 | 0 | 0 | Both are warnings about how power labels are named |
| Rev B Pod | 0 | 0 | 0 | |
| Line-voltage board | 0 | 0 | 0 | |
| SwitchSense | 0 | 26 | 0 | All 26 are unused copper areas that help toner stick |
| Plate-current board | 0 | 21 | 0 | 20 say that a part outline differs from KiCad's library copy. One is a harmless stub of trace. KiCad also notes that two unused AMC3301 pins have no net name |

Passing these checks means that the layout matches the schematic and keeps the set clearances. It does not show that the circuit works or is safe.

The files were edited slightly for publication: names, notes and title blocks changed, and vendor 3D models were removed. A comparison confirmed that the connections, part values, part positions and copper did not change, with these exceptions:

- **Mounting holes.** The Rev A Pod, Rev B Pod and plate-current boards were made taller and their holes moved away from high voltage. Part of one copper area on Rev B was cut back near a hole. This step moved no traces, pads or parts.
- **Rev A Pod circuit.** Six parts at J4 now have the plate-current values used in the working unit. A regulator (U10) and two capacitors (C16, C17) were added to make 3.3 V on the display side, and J10 pin 1 was disconnected. The working unit has the same regulator circuit, wired on by hand. A netlist comparison found no other connection changed.
- **Plate-current board.** Spare copper was removed from the isolation gap, from around one mounting hole and from the board edge. Every circuit connection is intact, with 7.85 mm between the two sides.

| Board | Size before | Size now | Closest tester-side copper to a 7 mm washer, before | Now |
| --- | --- | --- | ---: | ---: |
| Rev A Pod | 100 x 100 mm | 100 x 112 mm | 3.0 mm | 8.9 mm |
| Plate-current board | 80 x 56 mm | 80 x 69 mm | none (washer overlapped copper) | 7.4 mm |
| Rev B Pod | 109 x 150 mm | 109 x 156 mm | 6.1 mm | 8.2 mm |
| Line-voltage board | 82 x 40 mm | unchanged | 7.2 mm | 7.2 mm |

These distances allow 0.2 mm for screw movement in the hole. Each board's KiCad rules now require at least 6.4 mm, and the earlier Rev A, Rev B and plate-current layouts fail those rules. The rules also check the gap between the display side and tester side: at least 6.0 mm on the Rev A Pod, limited by the pins of its isolated converter, and 7.8 mm on the plate-current board. Spacing was measured in the layout only; no board has been tested at high voltage.

Details are in [`validation-hardware.json`](validation-hardware.json) and [`validation-geometry.json`](validation-geometry.json). The geometry file records the comparison made before the outlines and holes were changed.

## 4. Not tested

- Isolation at high voltage, and behavior when a part fails
- Accuracy across a range of tubes, or against a laboratory Gm measurement
- Accuracy at full plate and screen voltage
- Phase shift between the grid and plate-current inputs
- The line-voltage board's accuracy and temperature drift
- Any tester other than one 539A
- The fit of the printed housing on another 539A

The [first power-up checklist](bring-up.md) covers the checks you should make on your own unit.
