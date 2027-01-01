# Hardware guide

## Boards, input ranges, power and ordering

This guide explains what each board does and what you need to know to build it. Schematic PDFs sit beside the KiCad files, so you can read along without installing KiCad.

Two terms appear throughout:

- **Pod**: the main measurement board.
- **Pod ground** (`POD_GND`): the Pod's measurement reference. It connects to the tester's bias supply and is *not* chassis ground or display ground.

## 1. The boards

| Board | KiCad files | Size | Status |
| --- | --- | --- | --- |
| Pod, Rev A | [`rev-a-original/`](../hardware/rev-a-original/), [schematic PDF](../hardware/rev-a-original/Hickok-Pod.pdf) | 100 x 112 mm, 2 layers | Built and working as a 100 x 100 mm board, with the changes in section 3. This larger outline has not been made |
| Plate-current board | [`plate-current/`](../hardware/plate-current/), [schematic PDF](../hardware/plate-current/Hickok-PlateCurrent-TH.pdf) | 80 x 69 mm, 1 layer | Circuit built and working. The layout here has a larger outline and no spare copper in the isolation gap, and has not been etched since |
| Line-voltage board | [`line-aux/`](../hardware/line-aux/), [schematic PDF](../hardware/line-aux/Hickok-LineSense.pdf) | 82 x 40 mm, 2 layers | Layout passes KiCad's checks. Accuracy has not been measured |
| SwitchSense | [`switch-sense/`](../hardware/switch-sense/), [schematic PDF](../hardware/switch-sense/SwitchSense-D-HandEtch.pdf) | 181 x 30 mm, 1 layer | Built and working. See the [SwitchSense guide](switchsense.md) |
| Pod, Rev B | [`rev-b/`](../hardware/rev-b/), [schematic PDF](../hardware/rev-b/Hickok-Pod-RevB.pdf) | 109 x 156 mm, 2 layers | Never built |

The Rev A KiCad files show the circuit as first designed. They do not include the section 3 changes.

### Which display to buy

Buy the **Hosyond 3.5-inch ESP32-32E display, model E32R35T**: 480 x 320 pixels with resistive touch. This is the display used in the working build. LCDWiki publishes its [schematic](https://www.lcdwiki.com/res/E32R35T/3.5inch_ESP32-32E_E32R35T_Schematic.pdf).

- **Other displays sold as a "CYD" will not work without changing the firmware.** The most common one, the 2.8-inch ESP32-2432S028R, has a 320 x 240 screen and different wiring.
- **The 4.0-inch E32R40T** uses the same pin assignments and should work, but this firmware has not been confirmed on it.

To check that you have the right board, look for these small 4-pin sockets:

| Socket | Carries | Used here for |
| --- | --- | --- |
| P2 | 5 V, ground, serial port | Power |
| P3 | SPI | Pod |
| P4 | 3.3 V, ground, I2C | SwitchSense, and 3.3 V for the Pod |

The sockets have a 1.25 mm pitch and accept Molex PicoBlade-style plugs. The vendor does not name the connector family, so try one cable before buying more. Pre-made cables differ in wire color and pin order, so check each wire with a meter.

Leave the battery socket (`BAT`) empty. This project powers the display from 5 V.

### Mounting

The Pod, plate-current and line-voltage boards have four 3.2 mm holes for M3 screws. You can use metal screws, washers and standoffs up to 7 mm across. With a 7 mm washer in place, at least 6.4 mm remains between the metal and any copper connected to the tester's circuits. The KiCad design rules enforce this spacing.

- **Do not use larger hardware.** A wide washer or bracket uses up the spacing.
- **The two holes on the Pod's display side** have display ground copper under the washer. Solder mask covers it, but assume that metal hardware there may connect to display ground.
- **Allow for the board edges and the underside.** The hole spacing does not cover them: some high-voltage copper is less than 6.4 mm from an edge. Keep a metal enclosure at least 6.4 mm from the board edges and from every solder joint and trimmed lead. Standoffs 10 mm tall leave room for this if you trim leads to 3 mm or less.

SwitchSense carries 3.3 V only and mounts differently. See its [guide](switchsense.md).

## 2. Rev A inputs

Each Pod input uses the same circuit: a resistor string, clamp diodes and an op amp that places the signal within the ADC's 0-3 V range. Terminal 1 of each connector is the positive input and terminal 2 is the negative input. The two bias inputs are single-ended and measure terminal 1 against Pod ground.

| Connector | ADC input | Measures | Usable range |
| --- | --- | --- | --- |
| J1 `BIAS_HI` | AIN0 | Bias, high range | -0.8 to +73 V DC |
| J2 `BIAS_LO` | AIN1 | Bias, low range | -0.8 to +13.9 V DC |
| J3 `FIL_HI` | AIN2 | Filament | 141 V RMS |
| J4 `FIL_LO` | AIN3 | Plate current, after the section 3 changes | +/-125 mA instantaneous |
| J5 `GRID_SIG` | AIN4 | Grid test signal | 5.9 V peak, 4.2 V RMS |
| J6 `PLATE` | AIN5 | Plate to cathode | +/-300 V |
| J7 `SCREEN` | AIN6 | Screen to cathode | +/-300 V |
| J8 `Line Adj` | AIN7 | Output of the line-voltage board | 3.0 V peak, 2.1 V RMS |
| J9 | none | Pod ground, both terminals | |

Do not exceed 300 V peak between any two input terminals, or between any terminal and Pod ground. Bias is wired as a positive voltage; the touchscreen shows it as negative grid bias. Bias uses both J1 and J2, and the firmware switches between them.

"Line Adj" is the voltage across the power transformer primary, *after* the LINE ADJUST control. It is not the wall voltage. The firmware and its logs call this input `LINE_AUX`.

## 3. Rev A changes needed for plate current

Rev A was designed with a second filament input at J4. J4 now carries plate current instead, and the firmware expects that. Fit the parts in the last column during assembly.

![Rev A plate-current connections and 3.3 V supply](rev_a_as_built.svg)

| Parts on the Pod | Rev A schematic | Fit instead |
| --- | --- | --- |
| R401, R402, R404, R405 (1206) | 1 Mohm | 75 kohm, 0.1% (Susumu RG3216P-7502-B-T5) |
| C404, C405 (1206) | 100 nF | 0 ohm link (Yageo RC1206JR-070RL) |

Leave the other J4 parts (R407 to R409, C401 to C403) at their original values. Never connect the filament supply to J4 after making this change.

### Plate-current board

A 2 ohm resistor goes in series with the tube's plate supply at the tester's PLATE CURRENT posts. The AMC3301 amplifies the voltage across it by 8.2 and passes it over its own isolation barrier. With the Pod's gain of 2/3, the ADC sees 1.500 V at zero current plus 10.93 mV per mA.

| Plate-current board | Connects to |
| --- | --- |
| J1-1 | PLATE CURRENT post on the supply side |
| J1-2 | PLATE CURRENT post on the tube side |
| J2-1 `OUTN` | Pod J4-2 |
| J2-2 `OUTP` | Pod J4-1 |
| J2-3 `+3V3_ISO` | Pod isolated 3.3 V, at the tab of U8 |
| J2-4 `POD_GND` | Pod J9 |

**The J1 side of this board sits at plate voltage, roughly 150 to 260 V peak.** Enclose it.

**Making the board.** The layout is 80 x 69 mm with copper on the bottom only (`B.Cu`), so you can etch it at home or order it.

- Solder the AMC3301 to the copper side. All other parts go in from the bare side.
- R4 and R5 are required links that carry traces over one another. Use 0 ohm resistors or bare wire.
- To etch it by toner transfer, print `B.Cu` the way KiCad shows it from the component side, *not* mirrored. Placing the toner face down does the mirroring.
- Leave the isolation gap empty. It is the strip about 8 mm wide under the AMC3301, from the top edge of the board to the bottom. Do not add copper there to save etchant or help the toner stick, and clean off any flux.

The small hatched patches of copper on each side of the gap are unused and not connected to anything. You can delete them.

If you draw your own layout, follow the AMC3301 datasheet for capacitor placement, keep the 1 nF capacitors closest to the pins, and take the amplifier's sense connections directly from the ends of the 2 ohm resistor.

Changing the 2 ohm value changes the scale. The Rev A firmware assumes 2 ohms.

## 4. Powering the Rev A Pod

The display side of the Pod needs both 5 V and 3.3 V. An isolated converter (PS1) uses the 5 V to make the measurement side's own supply.

| Pod J10 pin | Signal | Display connection |
| --- | --- | --- |
| 1 | 3.3 V | P4 pin 1. See below |
| 2 | SCLK | P3 pin 3 (IO18) |
| 3 | MISO | P3 pin 2 (IO19) |
| 4 | MOSI | P3 pin 1 (IO23) |
| 5 | CS | P3 pin 4 (IO21) |
| 6 | Display ground | P2 pin 2 |
| 7 | 5 V | P2 pin 1, or the supply that powers the display |

These pin numbers come from the [display's schematic](https://www.lcdwiki.com/res/E32R35T/3.5inch_ESP32-32E_E32R35T_Schematic.pdf). Confirm them with a meter before connecting anything.

**The 3.3 V supply.** Take it from the display's own 3.3 V rail, which is on P4 pin 1, shared with the SwitchSense cable. The board was designed this way so that the Pod's logic is powered exactly when the ESP32 is driving it.

A separate 3.3 V regulator fed from the 5 V line also works, and is the arrangement that has been tested in a tester. That build uses an AMS1117-3.3, the same part as U8 on the Pod (LCSC C6186). Fit the input and output capacitors its datasheet requires. Feed the display and the regulator from the same 5 V supply, so that the ESP32 never drives an unpowered Pod.

Leave the display's microSD slot empty. It shares the same SPI pins.

Inside the tester, power the display from a Mean Well IRM-10-5, an isolated module that converts line voltage to 5 V at up to 2 A. Rev B uses the same part. Its input pins are at line voltage, so put a 500 mA slow-blow fuse in the hot lead and enclose the module and its wiring.

## 5. Line-voltage board

This board has a small current transformer (ZMPT101B or ZMPT101K) with four 15 kohm resistors in series with its primary and a 200 ohm resistor across its secondary. It gives about 0.40 V RMS at 120 V in.

- **J1 is at line voltage**, as is the solder side of that half of the board. Mount it on standoffs at least 10 mm tall and cover both faces.
- J2-2 (`SENSE_P`) goes to Pod J8-1, and J2-1 (`SENSE_N`) goes to Pod J8-2. Do not connect either one to Pod ground or chassis.
- Leave R6 empty. It is a spare position for adjusting the 200 ohm load.
- Use 1% or better metal-film resistors for R1 to R4, rated 0.25 W and 250 V or more.
- The board has no fuse. The four resistors limit the current to about 2 mA.

You can buy the bare transformer or remove one from a common ZMPT101B sensor module such as [this five-pack](https://www.amazon.com/dp/B0G1S9V4D8). Use only the transformer, not the module's amplifier. Its insulation rating depends on who made it, and parts from unnamed sellers may not meet the datasheet. Confirm that the pins match before soldering.

**You need this signal for Gm.** If the line reading on J8 is missing or bad, the firmware will not show a Gm value.

## 6. Rev B

Rev B combines the Pod, plate-current circuit, line sensor and a line-powered 5 V supply on one board. The files are complete and pass KiCad's electrical and layout checks, but **no Rev B board has ever been made**. Expect to find mistakes. Main differences from Rev A:

- **One 16-position tester connector** (J1) replaces the nine terminal blocks. The [harness table](../hardware/rev-b/RevB-harness.csv) lists every pin.
- **Plate current uses 0.5 ohm** (two 1 ohm resistors in parallel) and covers +/-500 mA instantaneous.
- **Bias and filament ranges switch electronically** under firmware control, so each has one input.
- **Self-test.** At startup the firmware shifts the reference level and checks that each input follows. It can miss some faults, such as a stuck filament range switch.
- **Line voltage is on the board.** J2 feeds an IRM-10-5 supply through a 500 mA fuse.

| ADC input | Measures | Usable range |
| --- | --- | --- |
| AIN0 | Line Adj | About 165 V RMS on the primary |
| AIN1 | Bias, high / low range | -1.8 to 61 V / -1.8 to 10.8 V DC |
| AIN2 | Internal reference check | |
| AIN3 | Filament, high / low range | 141 V / 21 V RMS |
| AIN4 | Grid signal | 4.8 V peak, 3.4 V RMS |
| AIN5, AIN6 | Plate, screen | -75 to +300 V |
| AIN7 | Plate current | +/-500 mA |

These ranges are calculated from the schematic values.

**Power jumpers J4 and J5.** Move both together, with all power off. Mixed positions are not allowed.

| Both jumpers at | Power source |
| --- | --- |
| 1-2, `NORM` | The board's own supply runs the Pod and display. For use in the tester. Do not connect USB |
| 2-3, `CAL` | A USB wall charger on the display runs everything. For bench work, with tester connectors J1 and J2 unplugged |

Other points to know before building:

- J1 needs a modified header. Positions 3, 4, 13 and 14 must have no pins, to keep spacing between high-voltage circuits. The standard TE part comes with all 16.
- J1 pins 15 and 16 carry plate voltage. Never plug or unplug J1 with power on.
- The [open items list](../hardware/rev-b/RevB-review.csv) covers what still needs checking.

## 7. Ordering boards and parts

No Gerbers are included. To make them:

1. Install KiCad 10 and open the board's `.kicad_pro` file.
2. Open the PCB editor and run **Inspect > Design Rules Checker**. The Rev A Pod, Rev B and line-voltage boards should report no errors. SwitchSense reports 26 "isolated copper" notices, which are expected.
3. Choose **File > Fabrication Outputs > Gerbers**, plot all copper, mask, silkscreen and edge layers, then generate the drill files from the same dialog.
4. Zip the output and upload it to your board house. Use 1.6 mm thickness.

SwitchSense is drawn for home etching and needs different handling. See the [SwitchSense guide](switchsense.md#3-make-the-sensor-board).

### Bills of materials

| File | Covers |
| --- | --- |
| [System BOM](../hardware/system-bom.csv) | Every assembly in the project |
| [Rev A Pod](../hardware/rev-a-original/BOM-as-modified.csv) | Includes the section 3 changes |
| [Plate-current board](../hardware/plate-current/BOM-source.csv) | |
| [SwitchSense](../hardware/switch-sense/BOM-source.csv) | Includes the cable and screws |
| [Rev B Pod](../hardware/rev-b/RevB-parts.csv) | |

The line-voltage board has no separate BOM. Its parts are in section 5 and on the schematic, plus two 2-way, 5.08 mm screw terminals.

BOM part numbers were not checked against current stock. Where a line has an LCSC number, confirm that it matches the manufacturer's part number before ordering. Do not swap the 0.1% resistors for 1% parts; the plate, screen and filament inputs rely on close matching to reject voltage common to both leads.

### Soldering order for the Rev A Pod

Fit the surface-mount parts first, starting with the ICs. The 0.1% resistors carry no value marking, so keep them in their labeled strips until each is placed. Fit the terminal blocks, header and PS1 last. Then go to the [first power-up checklist](bring-up.md).
