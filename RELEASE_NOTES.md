# Release notes

## v0.1.0-experimental, December 31, 2026

First public release of a touchscreen readout for the Hickok 539A tube tester.

### Included

- **Rev A Pod**: the version that has been built and used. Schematic, board layout, and a BOM that includes the later changes.
- **Rev B Pod**: a single-board redesign that has never been built. Schematic, layout, BOM and wiring table.
- **Plate-current board**: schematic, single-sided layout and BOM.
- **Line-voltage board**: schematic and layout.
- **SwitchSense**: push-button sensor schematic, layout and BOM, with STL and OpenSCAD files for the printed parts.
- **Firmware source** for Rev A and Rev B, with optional Wi-Fi logging.
- **Guides** for building, wiring, first power-up and calibration.

### Known problems

- The Rev A Pod, Rev B Pod and plate-current boards were enlarged to move their mounting holes away from high voltage. Any enclosure or bracket made for the earlier sizes will not fit.
- The plate-current layout has had spare copper removed from its isolation gap.
- None of these changed layouts has been made.
- This exact firmware version compiles but has not been run on a display.
- The wiring guide has no photos of the connection points inside the tester.
- Accuracy has been checked against the tester's meter on only two tubes.

Gerbers and compiled firmware are not included. See [what has been tested](docs/validation.md) for details.
