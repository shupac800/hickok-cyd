# Release notes

## v0.1.2, January 1, 2027

A touchscreen readout for the Hickok 539A tube tester. This is still an experimental release. **Use these board files instead of the ones in v0.1.0 and v0.1.1**, where some mounting holes are too close to high voltage for metal screws.

### Changes since v0.1.1

- **Mounting holes:** the Rev A and Rev B Pods are larger, and their mounting holes are farther from high voltage. Metal M3 hardware up to 7 mm across now keeps at least 6.4 mm from copper connected to the tester. KiCad's design rules check this.
- **Plate-current board:** the layout is now included. Earlier releases had only the schematic and BOM.
- **Guides:** all rewritten in plainer language, with a new [SwitchSense guide](docs/switchsense.md). The old qualification checklist is now the [first power-up checklist](docs/bring-up.md).
- **Meter comparison:** the [calibration guide](docs/calibration.md) now covers why the touchscreen and the analog meter can disagree on tubes such as the 6L6GC.
- **Display:** the [hardware guide](docs/hardware.md#which-display-to-buy) now says which display to buy and which ones will not work.
- **BOMs and diagrams:** corrected and clarified, including the Rev A 3.3 V and 5 V supplies.
- **Firmware:** only the version number and code comments changed.

### Included

- **Rev A Pod**: the version that has been built and used. Schematic, board layout, and a BOM that includes the later changes.
- **Rev B Pod**: a single-board redesign that has never been built. Schematic, layout, BOM and wiring table.
- **Plate-current board**: schematic, single-sided layout and BOM.
- **Line-voltage board**: schematic and layout.
- **SwitchSense**: push-button sensor schematic, layout and BOM, with STL and OpenSCAD files for the printed parts.
- **Firmware source** for Rev A and Rev B, with optional Wi-Fi logging.
- **Guides** for building, wiring, first power-up and calibration.

### Known problems

- The new Rev A Pod, Rev B Pod and plate-current layouts have not been made. The circuit traces on the Rev A Pod and plate-current boards match the boards that were tested.
- An enclosure or bracket made for the earlier Pod sizes will not fit.
- This exact firmware version compiles but has not been run on a display.
- The wiring guide has no photos of the connection points inside the tester.
- Accuracy has been checked against the tester's meter on only two tubes.

Gerbers and compiled firmware are not included. See [what has been tested](docs/validation.md) for details.

## v0.1.1-experimental, December 31, 2026

Wording and drawing captions only.

## v0.1.0-experimental, December 31, 2026

First public release.
