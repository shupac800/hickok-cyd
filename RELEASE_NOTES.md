# Release notes

## v0.2.2, January 1, 2027

- Clarified prototype and Rev B status, consolidated safety context and corrected the published spacing claim.
- Changed both Pod silkscreen revision labels to B; diode D3, REVIEW ONLY, dates and copper are unchanged.
- Corrected the Rev B Line Adj calibration screen to J1 pins 1 and 2 and documented the actual line-fit requirements.
- Made Wi-Fi waveform logging profile-aware: Rev B low filament is channel 7 and line secondary is channel 8. Protocol 2 supplies profile and unit metadata; raw samples remain available.
- Retained no-response Gm fits as diagnostics with an unverified-current-path status, excluded from averaging and held results. Resolved responses retain the normal calculation.
- Simplified the README and wiring-guide introduction.
- Firmware version 0.2.2; both Rev B variants compile with ESP-IDF 6.0.2. See [validation](docs/validation.md) for software and board checks.

## v0.2.1, January 1, 2027

Experimental release; see [project status and safety](README.md) and the [technical isolation notes](docs/hardware.md#insulate-the-display).

- SwitchSense now exports four 4.5 mm non-plated mounting holes. Its schematic and PDF match the installed button order. The electrical connections are unchanged. The revised artwork has not been fabricated.
- The SwitchSense BOM and KiCad fields now identify the missing DigiKey parts. The guides cover harness routing, ordering, calibration limits and the checks still needed on hardware.
- The Rev B power checker exports its own netlist. GitHub Actions checks the firmware host tests, Wi-Fi receiver, publication inventory and HTML copies.
- The firmware version is 0.2.1. Both Rev B builds compiled with ESP-IDF 6.0.2. Neither has been flashed or run on a display. See [validation](docs/validation.md) for test coverage.

**Do not build from v0.1.x.** The first two releases have insufficient clearance around metal mounting hardware. Rev A was withdrawn because its drawings differ from the modified prototype. The older entries below describe those releases at the time of publication.

## v0.2.0, January 1, 2027

A touchscreen readout for the Hickok 539A tube tester. This is an experimental release for people willing to debug a new board. **The main board, Rev B, has never been built.**

### Changes since v0.1.2

- **Rev A removed.** The Rev A Pod, plate-current board and line-voltage board are no longer included. The only working unit was changed by hand, so those layouts no longer matched anything that had been built. Please do not build them from older releases.
- **Rev B is now the only Pod.** It has never been built. The guides now cover its wiring, power-up, calibration and firmware.
- **Thermal reliefs:** on the Rev B Pod, every SMD pad that joins a copper area now does so through a thermal relief.
- **Safety:** the hardware guide now says how to insulate the display, and why.
- **Wiring:** the guide now gives the line-voltage connection points for the Pod's power supply.
- **KiCad rules:** design checks now cover all copper near the Pod's tester-side mounting holes.
- **BOM:** corrected one Rev B footprint name.
- **Firmware:** only the version number changed.

### Included

- **Rev B Pod:** schematic, layout, BOM and wiring table.
- **SwitchSense:** push-button sensor schematic, hand-etch layout and BOM, with STL and OpenSCAD files for the printed parts. This is built and working.
- **Firmware source**, with optional Wi-Fi logging.
- **Guides** for building, wiring, first power-up and calibration.

### Known problems

- The Rev B Pod has passed KiCad's checks only. Its plate-current resistor, range switching, self-test and power supply differ from the author's working prototype and have not been tried.
- This exact firmware version compiles but has not been run on a display.
- Accuracy has been checked against the tester's meter on only two tubes, using the prototype.

Gerbers and compiled firmware are not included. See [what has been tested](docs/validation.md) for details.

## v0.1.2, January 1, 2027

Historical release. This revision increased mounting-hole clearance after v0.1.0 and v0.1.1. **Rev A has since been withdrawn.**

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
- Accuracy has been checked against the tester's meter on only two tubes.

Gerbers and compiled firmware are not included. See [what has been tested](docs/validation.md) for details.

## v0.1.1-experimental, December 31, 2026

Wording and drawing captions only.

## v0.1.0-experimental, December 31, 2026

First public release.
