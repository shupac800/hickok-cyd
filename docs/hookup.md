# Wiring to the tester

## Finding the connection points in a Hickok 539A

This guide covers the leads between the 539A and the Pod. The connection points are the ones used in the author's working prototype, but the Rev B Pod and its connector have never been built. Component numbers such as R16 come from Hickok's 539A schematic, drawing 760W. You will need a copy; [this scanned manual](https://www.notice-facile.com/en/manual/2718240/hickok%2B539a) is one source.

The guide tells you which *circuit point* each lead goes to. It does not show solder lugs, because no photos of them have been published. You find each lug by following the wire and confirming with a continuity test. Everything in this guide is done **with the tester unplugged**.

## 1. Before you start

1. Unplug the tester. Disconnect the Pod, display and any USB cable.
2. Check with a meter that the filter and bias capacitors have discharged.
3. Remove all tubes from the test sockets.
4. Photograph the underside, and label the switches in the photos as you identify them.
5. Set BIAS to adjustable, CATH ACT to NORMAL and SHORTS to TUBE TEST. Fit the shorting bars on the PLATE CURRENT and SELF BIAS posts, and leave P4 released.
6. Set the selectors for a 6L6: `JR-5347-2`, filament 6.3 V. Check this against your roll chart.

With that setup, each selector should connect to these pins of the octal socket. Socket pins are numbered as seen from *below*.

| Element | Octal pin |
| --- | --- |
| Filament | 2 and 7 |
| Plate | 3 |
| Screen | 4 |
| Grid | 5 |
| Cathode | 8 |

### How to confirm a connection point

A low resistance reading is not proof by itself. Transformer windings, switch contacts and shorting bars all make unrelated points look connected. For each point:

1. Follow the wire by eye from the part named in the table to the selector.
2. Check continuity to the socket pin listed above.
3. Change that selector to a different pin and check again. The right lug follows the selector to the new pin. A lug that always connects to the same socket pin is on the wrong side of the switch.

## 2. Connector J1

![Tester connection points and Pod J1 pins](hookup_takeoffs.svg)

On each selector, you want the **end wafer farthest from the knob**, where the signal enters the switch.

| J1 pin | Signal | Tester connection | How to find it |
| --- | --- | --- | --- |
| 1, 2 | `LINE_A`, `LINE_B` | Power transformer primary | See [section 4](#4-line-voltage-sensing) |
| 3, 4 | None | No pins or contacts | Position 3 holds a plastic key |
| 5 | `POD_GND` | Pod ground: the center tap of the 5Y3 rectifier's 160-0-160 V winding | The end of BIAS control R16 that does *not* connect to R17. Do not confuse it with the center tap of the nearby 2.5-0-2.5 V filament winding |
| 6 | `BIAS` | Wiper of BIAS control R16 | Turn the knob. Resistance to one end rises as resistance to the other falls |
| 7 | `FIL_A` | Filament selector No. 1 | Wire from the end of R3 that does not connect to R4 |
| 8 | `FIL_B` | Filament selector No. 2 | Wire from the common contact of the FILAMENT voltage switch |
| 9 | `GRID` | Grid selector No. 3 | On the same wire as the GRID CAP jack and one end of R30 and L1 |
| 10 | `PLATE` | Plate selector No. 4 | Wire from the tube-side PLATE CURRENT post. Run its own wire; do not join it to pin 16 at the connector |
| 11 | `CATHODE` | Cathode selector No. 6 | On the same connection as the upper end of R27 (1 Mohm) |
| 12 | `SCREEN` | Screen selector No. 5 | Wire from the junction of R32 and L3 |
| 13, 14 | None | No pins or contacts | |
| 15, 16 | `PLATE_IN`, `HGND` | PLATE CURRENT posts | See [section 3](#3-plate-current-connection) |

The [harness table](../hardware/rev-b/RevB-harness.csv) has the full list, including the display cable.

Keep these grounds apart. They are at different voltages, and joining them can damage the tester or the Pod:

- Pod ground (J1-5)
- The cathode lead (J1-11)
- `HGND` (J1-16), which is at plate voltage despite the "GND" in its name
- The tester's chassis and safety earth
- The display's ground

## 3. Plate-current connection

The Pod's 0.5 ohm resistor replaces the shorting bar on the PLATE CURRENT posts, so all plate current flows through the Pod.

1. With the bar removed, and the tester still unplugged and discharged, check that the two posts are *not* connected to each other. Test with P4 released and with P4 pressed.
2. If they still read as connected, there is a parallel path and the current reading will be wrong. Trace the wires before going further.
3. Connect J1-15 to the supply-side post and J1-16 to the tube-side post. The tube-side post is the one wired to plate selector No. 4.
4. After connecting, check that the tester's own Gm reading on a known tube has not changed.

Never remove the bar or loosen these wires with the tester plugged in. An open plate circuit leaves full plate voltage on the loose end. To put the tester back to stock, remove both leads and refit the bar.

On tubes with a plate cap, the PLATE CAP jack appears to connect ahead of these posts, so plate current bypasses the resistor and does not register.

## 4. Line-voltage sensing

J1 pins 1 and 2 connect across the primary of the power transformer:

- Pin 1 goes to the primary terminal fed by the POWER switch.
- Pin 2 goes to the *opposite* primary terminal, at the fuse lamp. This is after both the LINE ADJUST control (R13) and the fuse lamp. Do not use the LINE ADJUST wiper.

**These wires carry line voltage.** Trace both on your tester before connecting anything. Do not take a shortcut by tapping the front-panel line meter, because P7 switches what it reads.

After wiring, the reading should follow the LINE ADJUST knob and should *not* change source when you press P7.

## 5. Line power for the Pod

The supply on the Pod powers both the Pod and the display. It takes line voltage from inside the tester through J2.

| J2 pin | Wire | Tester connection |
| --- | --- | --- |
| 1 | Neutral | The lug on the LINE ADJUST control (R13) where the line cord's neutral attaches |
| 2 | Hot | The *switched* lug of the POWER switch, so the supply turns off with the tester |

- The board has a 500 mA slow-blow fuse (F1) in the hot side. It protects the board but not the wire leading to it, so keep that wire short, well insulated and firmly fixed.
- Take neutral from the line cord's side of R13, not from the wiper or the transformer side. The supply should see full line voltage wherever LINE ADJUST is set.
- Run these as a separate pair. Do not share them with J1 pins 1 and 2.
- **With the tester unplugged**, trace both wires back to the plug by continuity. An old two-prong cord, or one that has been replaced, may have hot and neutral swapped. The fuse and the switch must both be in the hot side.

## 6. Making the harness

- Use wire and connectors rated for at least 600 V. Use mains-rated wire for J2 and for J1 pins 1 and 2.
- Label both ends of every wire with its Pod pin and tester connection point.
- Keep wires away from tubes, power resistors and moving switch parts. Fix them so they cannot pull on the solder lugs.
- Keep the two filament leads together. Keep the line-voltage wires away from everything else.
- Keep all J1 and J2 wiring inside the tester. Route only the insulated display and SwitchSense cables through a smooth, bushed opening with strain relief. Keep them separate from mains and plate wiring. Check that closing the case cannot pinch them or pull on P2, P3 or P4.
- With the harness disconnected at both ends, check each wire for continuity and check for shorts between wires.
- Remove any jumpers you added during bench testing.

Then work through the [first power-up checklist](bring-up.md) before you plug in the tester.
