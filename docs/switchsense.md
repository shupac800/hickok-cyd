# SwitchSense and printed parts

## Building the push-button sensor

SwitchSense tells the display which of the tester's push buttons is down. It has no electrical connection to the tester. Each button on the 539A moves a flat metal tab, called a *flag* here, that rises through a steel bar behind the panel. A printed housing sits on the back of that bar. When you press a button, its flag rises into the housing and blocks an infrared beam.

The design has been built and tested in a 539A, where it detects all eight button positions. The P4 button has two halves, one momentary and one that locks, and each has its own beam.

## 1. Files

All mechanical files are in [`hardware/switch-sense/housing/`](../hardware/switch-sense/housing/).

| File | What it is | Print it? |
| --- | --- | --- |
| `housing.stl` | Sensor housing, 150 x 10 x 10.6 mm | Yes, one |
| `screw_spacers_snap4.stl` | Four spacers joined by thin tabs, 2 mm tall | Yes, one set |
| `housing.scad`, `screw_spacers_snap4.scad` | OpenSCAD source for the above | Only to change them |
| `bar.scad` | Model of the tester's own steel bar, for checking the fit | Optional |
| `bar_dims.scad` | Shared dimensions used by the other files | No |

The dimensions come from one tester. Measure your bar before printing the full housing. The model assumes a bar 166 mm long and 10 mm wide, with buttons 19.05 mm (3/4 inch) apart and flags 1.52 mm thick by 4.1 mm wide. If yours differs, edit `bar_dims.scad` and export a new STL.

To print a short test piece covering only the P1 and P2 buttons, run this in the housing folder:

```text
openscad -D coupon_flags=2 -o housing_test.stl housing.scad
```

## 2. Print the housing

- **Orientation:** upside down, with the flat face that will hold the circuit board on the print bed. `housing.stl` loads the other way up, with its locating pegs down, so flip it in your slicer.
- **Material:** PETG is a good choice because the inside of the tester gets warm. Use an opaque filament. Light leaking between channels will cause false readings.
- **Supports:** none. The three small tunnels through the housing contain thin posts that hold up their roofs. Knock the posts out after printing.
- **Nozzle:** use a fine one if you have it. The beam openings are only 2.3 mm across.

The four screw holes are pilots for #6-19 x 3/8 inch thread-forming screws. The printed spacers go **under the screw heads**, on top of the circuit board. They stop the screws from reaching the steel bar.

Check the length under each head. With a 1.6 mm board and 2 mm spacer, a nominal 9.525 mm screw enters the housing by 5.925 mm. The pilot is only 6.5 mm deep. Check the printed depth and actual screw length before tightening. Reject screws that bottom out.

## 3. Make the sensor board

The board has copper on one side only and was designed for home toner transfer. KiCad shows it as `F.Cu`, seen from the copper side.

- **Etching at home:** print the `F.Cu` layer mirrored, because the toner goes face down. The narrowest trace and gap are both 0.6 mm.
- **Drilling:** 0.9 mm for the 32 LED and phototransistor leads, 4.5 mm for the four screw holes.
- **Sending it to a board house:** use the v0.2.1 or later board file as drawn. Plot the front copper, front mask, front silkscreen and board outline. Generate separate plated and non-plated drill files. Check for 32 component holes at 0.9 mm and four unplated mounting holes at 4.5 mm. Earlier layouts used 1 mm drill guides.

KiCad's design check reports 26 "isolated copper" notices. These are patches of unused copper that help the toner stick, and they are harmless.

### Ordering parts

The [SwitchSense BOM](../hardware/switch-sense/BOM-source.csv) includes the cable. DigiKey lists the [wide-body PCF8574DW](https://www.digikey.com/en/products/detail/texas-instruments/PCF8574DW/1573133), [47 kohm resistors](https://www.digikey.com/en/products/detail/yageo/RC1206FR-0747KL/731878) and [zero-ohm links](https://www.digikey.com/en/products/detail/yageo/RC1206JR-070RL/732131). Check stock and minimum quantities. The [TI datasheet](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) shows the DW pinout. Avoid the PCF8574A, which uses a different address range.

For screw dimensions, see [Fastener SuperStore 112442](https://www.fastenersuperstore.com/products/112442/thread-forming-screws). This is a bulk reference sold by the carton. Source four locally and check head clearance and fit in a test print first.

### Fitting the parts

The LEDs and phototransistors go in from the bare side. Everything else, including the cable connector, solders to the copper side.

With the lens facing you and the leads pointing down, **the left lead goes to the square pad**:

| Part | Left lead (square pad) | Right lead |
| --- | --- | --- |
| LTE-302 infrared LED | Cathode | Anode |
| LTR-301 phototransistor | Emitter | Collector |

The two parts look alike, so sort them before you start. R21 to R28 are 0 ohm links that carry traces over one another and must be fitted. Leave R31 and R32 empty, because the display already has pull-up resistors on those lines.

## 4. Cable

The board connects to the display's 4-pin I2C socket (P4) with a Molex 0151340405 cable. **This cable reverses the pin order from one end to the other, and the board is designed for that.** A straight-through cable would put 3.3 V on ground. The board has no protection against this.

| Display P4 pin | Signal | SwitchSense J1 pin |
| --- | --- | --- |
| 1 | 3.3 V | 4 |
| 2 | SDA (IO32) | 3 |
| 3 | SCL (IO25) | 2 |
| 4 | Ground | 1 |

Before powering up, check each of the four connections end to end with a meter. Secure the cable near the board so that it cannot pull on the connector.

## 5. Install and test

1. Test the board on the bench first. With all beams clear, the top line of the display should read `SwitchSense OK 0x00`.
2. Block each beam in turn with a piece of card. The matching button box at the bottom of the screen should light. Repeat under a bright lamp.
3. Unplug the tester and let it discharge. Fit the housing over the flags on the back of the bar. The pegs should drop into the bar's small pockets and the housing should sit flat. The pegs are 2.0 mm tall and the pockets were not measured precisely, so trim the pegs if the housing rocks.
4. Fix the housing with glue on its pads, or with 0.1 inch zip ties through the three tunnels and around the bar.
5. Press and release every button. Each one must still travel fully and spring back.

### Which bit is which button

You need this only if you are writing your own software. The board uses a PCF8574 at I2C address 0x20. A clear beam reads 0 and a blocked beam reads 1.

| Button | P1 | P2 | P3 | P4 momentary | P4 locking | P5 | P6 | P7 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Bit | 3 | 4 | 2 | 5 | 1 | 6 | 0 | 7 |

In the installed position, P1 is nearest the PCF8574. The schematic lists the channels in bit order. Its label "P4 free" means momentary. Schematic copies before v0.2.1 have the button names reversed.

SwitchSense shows that a button has *moved*. It cannot tell whether the switch contacts behind it have closed.
