# Hardware guide

## Boards, input ranges, power and ordering

This guide explains what each board does and what you need to know to build it. Schematic PDFs sit beside the KiCad files, so you can read along without installing KiCad.

Two terms appear throughout:

- **Pod**: the main measurement board.
- **Pod ground** (`POD_GND`): the Pod's measurement reference. It connects to the tester's bias supply and is *not* chassis ground or display ground.

## 1. The boards

| Board | KiCad files | Size | Status |
| --- | --- | --- | --- |
| Pod, Rev B | [`rev-b/`](../hardware/rev-b/), [schematic PDF](../hardware/rev-b/Hickok-Pod-RevB.pdf) | 109 x 156 mm, 2 layers | **Never built.** Passes KiCad's electrical and layout checks |
| SwitchSense | [`switch-sense/`](../hardware/switch-sense/), [schematic PDF](../hardware/switch-sense/SwitchSense-D-HandEtch.pdf) | 181 x 30 mm, 1 copper layer | Original hand-etched board working. The [revised drill files](switchsense.md#3-make-the-sensor-board) are unbuilt |

**Expect to debug the Pod.** The author's working unit is an earlier prototype made of separate boards with hand-wired changes. Rev B uses the same connection points in the tester and calculates Gm the same way, but these parts of it are new and have not been tried:

- The 0.5 ohm plate-current resistor (the prototype uses 2 ohms)
- Electronic range switching for bias and filament
- The startup self-test
- The power supply and power jumpers on the board

The prototype's files are not included, because the boards as drawn no longer matched the working unit.

### Which display to buy

Buy the **Hosyond 3.5-inch ESP32-32E display, model E32R35T**: 480 x 320 pixels with resistive touch. This is the display used in the working build. LCDWiki publishes its [schematic](https://www.lcdwiki.com/res/E32R35T/3.5inch_ESP32-32E_E32R35T_Schematic.pdf).

- **Other displays sold as a "CYD" will not work without changing the firmware.** The most common one, the 2.8-inch ESP32-2432S028R, has a 320 x 240 screen and different wiring.
- **The 4.0-inch E32R40T** uses the same pin assignments and should work, but this firmware has not been confirmed on it.

To check that you have the right board, look for these small 4-pin sockets:

| Socket | Carries | Used here for |
| --- | --- | --- |
| P2 | 5 V, ground, serial port | Power |
| P3 | SPI | Pod |
| P4 | 3.3 V, ground, I2C | SwitchSense |

The sockets have a 1.25 mm pitch and accept Molex PicoBlade-style plugs. The vendor does not name the connector family, so try one cable before buying more. Pre-made cables differ in wire color and pin order, so check each wire with a meter.

Leave the battery socket (`BAT`) empty. This project powers the display from 5 V.

### Mounting

The Pod has four 3.2 mm holes for M3 screws. You can use metal screws, washers and standoffs up to 7 mm across. With a 7 mm washer in place, at least 6.4 mm remains between the metal and any copper connected to the tester's circuits. The KiCad design rules enforce this spacing.

- **Do not use larger hardware.** A wide washer or bracket uses up the spacing.
- **The hole nearest the display connector (H2)** is on the display side. Assume that metal hardware there may connect to display ground.
- **Allow for the board edges and the underside.** The hole spacing does not cover them: some high-voltage copper is less than 6.4 mm from an edge. Keep a metal enclosure at least 6.4 mm from the board edges and from every solder joint and trimmed lead. Standoffs 10 mm tall leave room for this if you trim leads to 3 mm or less.

SwitchSense carries 3.3 V only and mounts differently. See its [guide](switchsense.md).

## 2. Inputs

Each Pod input has a resistor divider, clamp diodes and an op amp that places the signal within the ADC's 0-3 V range. All tester signals arrive on one 16-position connector, J1. The [wiring guide](hookup.md) lists its pins.

| ADC input | Measures | Usable range |
| --- | --- | --- |
| AIN0 | Line Adj | About 165 V RMS on the primary |
| AIN1 | Bias, high / low range | -1.8 to 61 V / -1.8 to 10.8 V DC |
| AIN2 | Internal reference check | |
| AIN3 | Filament, high / low range | 141 V / 21 V RMS |
| AIN4 | Grid signal | 4.8 V peak, 3.4 V RMS |
| AIN5, AIN6 | Plate, screen | -75 to +300 V |
| AIN7 | Plate current | +/-500 mA instantaneous |

These ranges are calculated from the schematic values. Bias is wired as a positive voltage; the touchscreen shows it as negative grid bias. The firmware switches the bias and filament ranges by itself.

"Line Adj" is the voltage across the power transformer primary, *after* the LINE ADJUST control. It is not the wall voltage. The firmware and its logs call this input `LINE_AUX`.

**Self-test.** At startup the firmware shifts the reference level and checks that each input follows. It can miss some faults, such as a stuck filament range switch.

## 3. Plate current and line voltage

**Plate current.** Two 1 ohm resistors in parallel (R16, R17) go in series with the tube's plate supply, at the tester's PLATE CURRENT posts. An AMC3301 amplifies the voltage across them and passes it over its own isolation barrier. The ADC sees 1.500 V at zero current plus 2.73 mV per mA.

- **J1 pins 15 and 16, and all copper connected to them, sit at plate voltage, roughly 150 to 260 V peak.** Never plug or unplug J1 with power on.
- Changing the resistor value changes the scale. The firmware assumes 0.5 ohm.

**Line voltage.** A small current transformer (T1, a ZMPT101K) with four 15 kohm resistors in series with its primary senses the line voltage. J1 pins 1 and 2 carry line voltage to it. **You need this signal for Gm.** If the line reading is missing or bad, the firmware will not show a Gm value.

T1 is all that separates line voltage from the Pod at this point. [LCSC C3034722](https://www.lcsc.com/product-detail/Current-Transformers_ZHE-MING-LANG-XI-ZMPT101K_C3034722.html) lists a ZMPT101K with a 2 mA primary and 2 mA secondary. Treat it as a sourcing lead. Verify winding pairs, the 10 x 12.7 mm pin pattern and insulation ratings against the actual manufacturer's drawing before ordering. A withstand test voltage alone cannot establish a working voltage.

## 4. Power

J2 feeds line voltage through a 500 mA fuse to an IRM-10-5, an isolated module on the board that makes 5 V for the Pod and the display. The [wiring guide](hookup.md#5-line-power-for-the-pod) says where to connect J2. A small isolated converter (PS1) then makes the measurement side's own supply.

**Line voltage is present around J2, F1, PS2 and T1, on both faces of the board.** Cover both faces.

**Power jumpers J4 and J5.** Move both together, with all power off. Mixed positions are not allowed.

| Both jumpers at | Power source |
| --- | --- |
| 1-2, `NORM` | The board's own supply runs the Pod and display. For use in the tester. Do not connect USB |
| 2-3, `CAL` | A USB wall charger on the display runs everything. For bench work, with tester connectors J1 and J2 unplugged |

### Display cable

| Pod J10 pin | Signal | Display connection |
| --- | --- | --- |
| 1 | Display ground | P2 pin 2 |
| 2 | 5 V | P2 pin 1 |
| 3, 4 | None | Leave empty |
| 5 | CS | P3 pin 4 (IO21) |
| 6 | SCLK | P3 pin 3 (IO18) |
| 7 | MISO | P3 pin 2 (IO19) |
| 8 | MOSI | P3 pin 1 (IO23) |

The display pin numbers come from the [display's schematic](https://www.lcdwiki.com/res/E32R35T/3.5inch_ESP32-32E_E32R35T_Schematic.pdf). Confirm them with a meter before connecting anything. The plugs for P2, P3 and P4 are the same size and nothing stops you from swapping them, so label each one.

The [harness table](../hardware/rev-b/RevB-harness.csv) calls for a Molex 51021-0800 at J10 and two 51021-0400 housings at P2 and P3. P4 takes a separate [reversed cable](switchsense.md#4-cable).

Leave the display's microSD slot empty. It shares the same SPI pins.

### Insulate the display

**Mount the display so that nobody can touch its back, its sockets or the metal of its USB and microSD connectors while the tester is on.** Only the glass should be exposed.

The display-side barrier includes both the SPI isolator U6 and the converter PS1. PS1's specified 3000 V DC, one-minute withstand test is not a continuous working isolation rating; no such working rating is specified. U6's device rating does not qualify the parallel power path or the complete assembly. If PS1 failed, the display's ground and connected metal could rise to tester voltage.

- Use an insulating bezel and back cover. Do not use a metal case connected to the display's ground.
- Cover the USB socket once the display is installed. Never connect a PC to it while the Pod is wired to the tester.
- Treat a metal screw in H2 as connected to display ground, and keep it out of reach.

**System isolation and touch safety are not established.** An enclosure is a precaution, and the display glass has no verified protective insulation rating. Live hookup requires competent electrical safety assessment of the barrier, enclosure, wiring, SwitchSense cable and accessible surfaces.

For the next board revision, specify reinforced isolation at the actual worst-case working voltage. Start with a design target of at least 300 V RMS continuous and 8 mm creepage. Check fault and surge voltages, clearance, operating environment and applicable equipment requirements separately. Verify the 5 V supply under load, startup, temperature rise and pinout. Redraw the footprint and adjust the board rules to match the qualified part. No drop-in substitute has been verified. See [TI's guide to isolation ratings and spacing](https://www.ti.com/lit/an/sdaa268/sdaa268.pdf).

## 5. Before you build the Pod

- **J1 needs a modified header.** Positions 3, 4, 13 and 14 must have no pins, to keep spacing between high-voltage circuits. The standard TE part comes with all 16.
- **Some parts are small.** The board has 0402 resistors and ICs with pins 0.5 mm and 0.65 mm apart. Use a stencil and hot air, or have it assembled.
- **SMD pads join the ground areas through thermal reliefs**, so a fine iron can heat them. The plate-current resistors and diodes also have wide traces and need more heat.
- **Check the [open items list](../hardware/rev-b/RevB-review.csv).** It covers what still needs checking on a first board.

Fit the surface-mount parts first, starting with the ICs. The 0.1% resistors carry no value marking, so keep them in their labeled strips until each is placed. Fit the connectors, transformer, fuse clips and power modules last. Then go to the [first power-up checklist](bring-up.md).

## 6. Ordering boards and parts

The provisional allowance is USD 150–300 and 30–60 hours for one hand-assembled system: USD 20–40 for the display, 30–60 for boards and printing, and 100–200 for parts, wiring and covers. No complete Rev B build has been priced or timed. Shipping, tools, calibration equipment and debugging are additional.

The [front and back board review PDF](../hardware/rev-b/Hickok-Pod-RevB-board.pdf) is a visual reference, not a fabrication output.

No Gerbers are included. To make them:

1. Install KiCad 10 and open the board's `.kicad_pro` file.
2. Open the PCB editor and run **Inspect > Design Rules Checker**. The Pod should report no errors. SwitchSense reports 26 "isolated copper" notices, which are expected.
3. Choose **File > Fabrication Outputs > Gerbers**, plot all copper, mask, silkscreen and edge layers, then generate the drill files from the same dialog.
4. Zip the output and upload it to your board house. Use 1.6 mm thickness.

SwitchSense is drawn for home etching and needs different handling. See the [SwitchSense guide](switchsense.md#3-make-the-sensor-board).

### Bills of materials

| File | Covers |
| --- | --- |
| [System BOM](../hardware/system-bom.csv) | Every assembly in the project |
| [Pod](../hardware/rev-b/RevB-parts.csv) | |
| [SwitchSense](../hardware/switch-sense/BOM-source.csv) | Includes the cable and screws |

BOM part numbers were not checked against current stock. Where a line has an LCSC number, confirm that it matches the manufacturer's part number before ordering. Do not swap the 0.1% resistors for 1% parts; the plate, screen and filament inputs rely on close matching to reject voltage common to both leads.
