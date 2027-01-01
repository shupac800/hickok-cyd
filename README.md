# Hickok 539A digital display

## A touchscreen readout for the Hickok 539A tube tester

This project adds a 3.5-inch touchscreen to a Hickok 539A. The screen shows bias, filament, grid signal, plate, screen and line voltages, plate current, and transconductance (Gm) as numbers, all at once. The tester's own meters, switches and calibration stay in place and keep working.

The repository holds the KiCad schematics and board layouts, bills of materials, ESP32 firmware, and 3D-printable parts. It is a one-person project with no connection to the Hickok company. A prototype runs in the author's 539A. The main board published here is a redesign of it that **nobody has built yet**.

> **High voltage.** The 539A puts line voltage and several hundred volts DC on exposed terminals, and capacitors stay charged after you unplug it. Connecting this project means soldering inside that chassis. Do not attempt it unless you already work safely on tube equipment. Nothing here has been safety certified.

> **Do not build from v0.1.x.** The first two releases have inadequate clearance for metal mounting hardware. The Rev A files in all three releases differ from the working prototype. The [current release](https://github.com/shupac800/hickok-cyd/releases/tag/v0.2.1) is experimental.

## Project status

**This is a design for people willing to debug a new board.** The prototype proved the idea, the connection points and the Gm measurement. It is a set of separate boards with hand-wired changes, so its files are not included.

The main board here, called the **Pod, Rev B**, puts that circuitry on one board. It also adds automatic range switching and its own power supply, and uses a different plate-current resistor. It passes KiCad's checks, but expect to find mistakes. The SwitchSense board and its printed housing are built and working.

**Planning a first build?** Allow roughly USD 150–300 and 30–60 hours for one hand-assembled system. That assumes USD 20–40 for the display, 30–60 for boards and printing, and 100–200 for parts, wiring and covers. These are planning allowances. Nobody has priced and timed a complete Rev B build. Allow extra for shipping, tools, calibration equipment and debugging.

**Before ordering**, read [how to insulate the display](docs/hardware.md#insulate-the-display). The converter in the isolation barrier has no specified continuous working voltage. You must supply your own insulating enclosure and mounts.

## How it works

![Block diagram: the tester feeds the isolated Pod, which sends readings to the display](docs/architecture.svg)

- **Pod.** Scales the tester's signals down to 0-3 V, digitizes them with a 12-bit MCP3208, and sends them across an isolation barrier over SPI.
- **Plate current.** An AMC3301 isolated amplifier on the Pod measures the drop across a 0.5 ohm resistor in the plate circuit.
- **Line voltage.** A small transformer on the Pod senses the line voltage after the tester's LINE ADJUST control.
- **SwitchSense.** Eight infrared beams in a 3D-printed housing detect which of the tester's push buttons is down, so the display knows when to take a Gm reading.
- **Display.** An ESP32 board with a built-in touchscreen, of the type hobbyists call a CYD ("cheap yellow display"). It does all the calculation. Wi-Fi logging to a PC is optional.

## What you need

| Item | Files | Notes |
| --- | --- | --- |
| Pod board, Rev B | [`hardware/rev-b/`](hardware/rev-b/) | 109 x 156 mm, two layers, mostly surface-mount. [BOM](hardware/rev-b/RevB-parts.csv) |
| SwitchSense board | [`hardware/switch-sense/`](hardware/switch-sense/) | 181 x 30 mm, one copper layer, can be etched at home |
| Printed parts | [`hardware/switch-sense/housing/`](hardware/switch-sense/housing/) | STL files plus OpenSCAD source |
| Display | Hosyond 3.5-inch ESP32-32E, model E32R35T | 480 x 320, resistive touch. **Most other "CYD" displays will not work**; see [which display to buy](docs/hardware.md#which-display-to-buy) |
| Firmware | [`firmware/`](firmware/) | ESP-IDF 6.0.2. You compile it; no ready-made binary is supplied |

The [system BOM](hardware/system-bom.csv) lists the same assemblies in spreadsheet form.

## Suggested order of work

1. Read the [hardware guide](docs/hardware.md), including the [notes on building the Pod](docs/hardware.md#5-before-you-build-the-pod).
2. Order boards. Open each `.kicad_pcb` file in KiCad 10 and plot Gerbers; [instructions are here](docs/hardware.md#6-ordering-boards-and-parts). No Gerbers are included.
3. Print the housing and assemble SwitchSense, following the [SwitchSense guide](docs/switchsense.md).
4. [Compile and load the firmware](docs/firmware.md) with only the display connected to your PC.
5. Test the boards on the bench, away from the tester, using the [first power-up checklist](docs/bring-up.md).
6. [Calibrate](docs/calibration.md) each input against a multimeter you trust.
7. With the tester unplugged and discharged, find the connection points and wire the harness. See the [wiring guide](docs/hookup.md).

Hickok made many testers, and this design is specific to the 539A. Other models differ in voltages, signal levels and switching even when the front panel looks similar. You would need to trace that model's schematic and check every input range.

The 539A and this design assume a line voltage of about 120 V. In a 220-240 V country, run the tester from a step-down transformer, as it already requires. The firmware accepts Line Adj calibration only between 80 and 130 V.

## Results so far

These readings were taken with the prototype, not with a Rev B Pod. The tester's own meter is shown for comparison.

| Tube | 539A range | Touchscreen Gm | Plate current | Grid signal | 539A's own meter |
| --- | --- | ---: | ---: | ---: | ---: |
| 6L6GC | B | 6120 micromhos | 55.0 mA | 0.221 V RMS | about 5550 |
| 12AU7, one section | C | 2645 micromhos | 9.5 mA | 0.510 V RMS | about 2640 |

**The two meters disagree on the 6L6GC, and that is expected.** The scale on the 539A's own meter assumes a fixed grid signal, nominally 0.25 V on range B. With the 6L6GC conducting, the actual signal dropped to 0.221 V. The touchscreen divides by the signal it measures, so it reads higher than the 539A's meter. The drop is probably caused by the tube's screen current; the [calibration guide](docs/calibration.md#5-comparing-with-the-testers-meter) explains how. Only these two tubes have been compared, so treat the accuracy as unproven. Use the tester's own meter when you compare against the roll chart.

## Known problems

- **The Rev B Pod has never been built.** The readings above do not show that it works.
- **The Pod's isolated converter has no rated working voltage.** The display must be mounted so that only its glass can be touched. See [insulate the display](docs/hardware.md#insulate-the-display).
- **Connection points must be found on your own chassis.** The wiring guide names each point by circuit location. It has no photos of the actual solder lugs.
- **Tubes with a plate cap may show no plate current.** On the 539A the plate-cap lead appears to bypass the point where current is measured.
- **This firmware release has not been run on a display.** It compiles and passes its tests on a PC, and an earlier build works in a 539A.
- **No pass/fail judgment.** The touchscreen shows measurements. It has no tube database, cannot control the tester, and will not shut anything off.

## Documentation

| Guide | Contents |
| --- | --- |
| [Hardware](docs/hardware.md) | What each board does, input ranges, power, ordering |
| [SwitchSense and printed parts](docs/switchsense.md) | Printing the housing, building the sensor board, cable |
| [Wiring to the tester](docs/hookup.md) | Where each lead connects, and how to confirm it |
| [Firmware](docs/firmware.md) | Compiling, loading, using the screens, Wi-Fi logging |
| [First power-up](docs/bring-up.md) | Bench checks to make before connecting to the tester |
| [Calibration](docs/calibration.md) | Calibrating each input, and how Gm is calculated |
| [What has been tested](docs/validation.md) | Which parts have been checked, and how |
| [Licenses](docs/licensing.md) | License for each kind of file |
| [Contributing](CONTRIBUTING.md) | Reporting problems and proposing changes |

Each guide also has an HTML copy for reading offline.

## Questions and support

**Can I buy a kit?** This repository supplies design files. Builders arrange fabrication, assembly and enclosures.

**Will it work on a 539B or 539C?** Only the 539A is supported. See [adapting to another tester](CONTRIBUTING.md#adapting-this-to-another-tester).

**Where can I ask questions?** Use [Discussions](https://github.com/shupac800/hickok-cyd/discussions) for questions and build photos, and [Issues](https://github.com/shupac800/hickok-cyd/issues) for reproducible problems. One person maintains the project in spare time and cannot promise a response time or supervise live high-voltage work. For hazards or vulnerabilities, see [safety and security reports](SECURITY.md).

## License

Hardware designs are under [CERN-OHL-W-2.0](LICENSES/CERN-OHL-W-2.0.txt), firmware under [MIT](LICENSES/MIT.txt), and documentation under [CC BY 4.0](LICENSES/CC-BY-4.0.txt). Some fonts and KiCad library parts have their own licenses; see [licensing](docs/licensing.md).
