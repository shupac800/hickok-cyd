# What has been tested

## Test results, and what they do not cover

**In short:** the author's prototype works in one tester. The Rev B Pod published here exists only on paper. The firmware compiles and passes its PC tests, but this exact version has not been run on a display.

## 1. On real hardware

These results come from the author's prototype, an earlier set of boards with hand-wired changes, running an earlier build of this firmware. **They do not show that the Rev B Pod works.** Its plate-current resistor, range switching and power supply are different.

| Item | Result |
| --- | --- |
| Dashboard readings in a 539A | Working |
| Plate current and Gm | Working. Compared with the tester's meter on one 6L6GC and one section of a 12AU7; see the [README](../README.md#results-so-far) |
| Filament readings on low settings | Working down to the 0.6 V setting. Accuracy there was not measured |
| SwitchSense | Detects all eight button positions |
| Wi-Fi logging | Working |
| Rev B Pod | Never built |

## 2. Firmware

The Rev B firmware compiles with ESP-IDF 6.0.2, with and without Wi-Fi. The PC tests pass. They cover the measurement calculations, Gm, button handling, range switching, calibration and the Wi-Fi link.

The hardware results above came from an earlier build. The font, screen saver, version label and the "Line Adj" name have changed since then, so check the screens when you first load this version. File sizes and checksums for the test builds are in [`validation-builds.json`](validation-builds.json).

### Recording a first hardware test

Record the firmware version, build options, binary SHA-256, display model and board revision together. Keep prototype and Rev B results separate. The two boards need different firmware profiles.

1. With the display alone, check the dashboard, calibration and Settings screens for clipping. Let the screen saver start, then wake the display and check the entire screen redraws.
2. On the disconnected bench, check all eight SwitchSense positions and verify saved calibration survives a restart. Check a Wi-Fi build against the receiver log. Remove network details before sharing it.
3. Leave the live test pending until the [display isolation issue](hardware.md#insulate-the-display) and [installation checks](bring-up.md#4-installation-check-tester-unplugged) are resolved. For a qualified installation, record the tube, range, grid signal, plate current, Gm, analog reading and behavior on P4 release. No live test of this release has been recorded.

Useful photos include the enclosed display beside the meter, and, with power disconnected and stored energy discharged, the full chassis, R16 and the 5Y3 center tap, selector end wafers, plate posts, R13 and POWER wiring, both Pod faces, SwitchSense and the P2/P3/P4 harness. Label the actual build revision and distinguish the adjusted primary from the supply feed. Do not energize exposed hardware for a photo.

## 3. Schematics and board layouts

These are results from KiCad 10.0.8's own checks. ERC checks the schematic. DRC checks the layout.

| Design | ERC messages | DRC messages | Unconnected | Notes |
| --- | ---: | ---: | ---: | --- |
| Rev B Pod | 0 | 0 | 0 | |
| SwitchSense | 0 | 26 | 0 | All 26 are unused copper areas that help toner stick |

Passing these checks means that the layout matches the schematic and keeps the set clearances. It does not show that the circuit works or is safe.

The files were edited slightly for publication: names, notes and title blocks changed, and vendor 3D models were removed. A comparison confirmed that the connections, part values, part positions and copper did not change, with these exceptions:

- **Mounting holes.** The Rev B Pod was made taller (109 x 156 mm, from 109 x 150 mm) and two holes were moved away from high voltage. Part of one copper area was cut back near a hole.
- **Thermal reliefs.** Two copper areas at plate potential now join their SMD pads through thermal reliefs instead of solid copper. The other areas already did.
- **SwitchSense v0.2.1.** The layout now uses 4.5 mm unplated mounting holes in place of 1 mm drill guides. The screw keepout still extends 3.30 mm from each hole center. Copper zones use thermal reliefs and were refilled. The schematic names match the installed button order. The exported netlist has the same pin connections as v0.2.0. The revised files have passed KiCad checks and drill export only.

On Rev B the closest tester-side copper to a 7 mm washer is now 8.2 mm away, up from 6.1 mm, allowing 0.2 mm for screw movement in the hole. The board's KiCad rules require at least 6.4 mm. They also require at least 5.8 mm between the display side and the tester side. The isolated converter's pins are the tightest point, at 6.1 mm. Spacing was measured in the layout only. No board has been tested at high voltage.

Details are in [`validation-hardware.json`](validation-hardware.json) and [`validation-geometry.json`](validation-geometry.json). The geometry file records the comparison made before the outlines and holes were changed.

## 4. Not tested

- Isolation at high voltage, and behavior when a part fails
- Accuracy across a range of tubes, or against a laboratory Gm measurement
- Accuracy at full plate and screen voltage
- Phase shift between the grid and plate-current inputs
- The line-voltage input's accuracy and temperature drift
- Any tester other than one 539A
- The fit of the printed housing on another 539A

The [first power-up checklist](bring-up.md) covers the checks you should make on your own unit.
