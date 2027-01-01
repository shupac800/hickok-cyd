# First power-up

## Checks to make before connecting to the tester, and just after

Work through these steps in order. If a step fails, find out why before moving on. Several of the checks look for faults that could put tester voltage on something you touch.

## 1. Rules that always apply

- **Never connect a PC's USB port while the display is wired to the tester.** The PC would earth the display side of the Pod. Only the Pod's isolation would then stand between the tester's high voltage and your computer, and the Pod's small DC-DC converter has no rated working voltage. Use Wi-Fi logging instead.
- Never connect or disconnect anything with the tester plugged in.
- Do not clip an ordinary oscilloscope ground to the Pod or the tester. The scope's ground is earthed and will short the circuit. Use a differential probe rated for the voltage.
- Do not remove the tester's safety earth. A Variac does not isolate.
- The display is only a readout. It will not turn anything off in a fault.

## 2. Boards with no power

- [ ] Inspect solder joints, IC orientation and connector pin 1 on each board.
- [ ] Check for shorts from each supply rail to its own ground.
- [ ] On the Pod, confirm there is no connection between Pod ground (J1-5) and display ground (TP2).
- [ ] Confirm there is no connection between J1-15 or J1-16 and either of those grounds.
- [ ] Expect about 0.5 ohm between J1-15 and J1-16, and about 60 kohm between J1-1 and J1-2. Confirm that neither pair, nor J2, connects to either ground.
- [ ] Confirm that J1 positions 3, 4, 13 and 14 have no pins.
- [ ] Check every wire in the display cables, including the [reversed SwitchSense cable](switchsense.md#4-cable).

## 3. Bench test, away from the tester

[Load the firmware](firmware.md) on the display alone, then disconnect PC USB. Leave J1 and J2 unplugged. With all power off, connect the display cables and set *both* [power jumpers](hardware.md#4-power) to `CAL`. Power the display from a USB wall charger.

- [ ] Against display ground (TP2), check for 5 V at TP1 and 3.3 V at U10 pin 3.
- [ ] Against Pod ground (J1-5), check for about 5 V at PS1 pin 7, 3.3 V at U8 pin 3, and the 3.000 V reference at U9 pin 2.
- [ ] The dashboard should appear, and the dashes in the boxes should change to readings or messages.
- [ ] Check SwitchSense with a piece of card, as described in the [SwitchSense guide](switchsense.md#5-install-and-test).
- [ ] Feed each input a safe, known voltage from an isolated supply, and check that the right box responds with about the right value.
- [ ] Turn power off and on several times. Check that the Pod always starts.
- [ ] [Calibrate](calibration.md) every input that you can at low voltage.

Then check the `NORM` position. Disconnect the USB charger first, and move both jumpers together. Use a fused, enclosed setup the first time you apply line power to J2. In each position, look for any voltage fed back into the unused source.

## 4. Installation check, tester unplugged

- [ ] Every wire is labeled, continuity checked and fixed in place.
- [ ] Nothing at line or plate voltage can be touched, including both faces of the Pod, its connectors and the PLATE CURRENT posts.
- [ ] Both power jumpers are at `NORM`.
- [ ] The insulating bezel and back cover are secure. The USB and microSD openings, screws, board edges and cable contacts are inaccessible. PC USB is disconnected.
- [ ] The boards, wires and housing do not touch the chassis, hot parts or moving switch parts.
- [ ] All push buttons travel fully and spring back.
- [ ] The USB socket is empty and covered.
- [ ] Only the glass of the display can be touched. Its back, sockets and metal connector shells are [insulated](hardware.md#insulate-the-display).

## 5. First power-up in the tester

Start with no tube in the tester. Use the 539A's own meters as a cross-check.

- [ ] Line Adj follows the LINE ADJUST knob. Pressing P7 does not change what the display is measuring.
- [ ] Filament reads close to the selected voltage. With no tube fitted, the OFF and BLST positions may show a few volts of pickup on the display.
- [ ] Bias follows the BIAS control in both ranges.
- [ ] Fit a known good tube and let it warm up for about 10 minutes. Press P4 and compare Gm with the tester's meter. Expect some difference; the [calibration guide](calibration.md#5-comparing-with-the-testers-meter) explains why.
- [ ] Compare the tester's own meter with and without the Pod. Unplug the tester and let it discharge, disconnect J1 and J2, take the two plate-current leads off the PLATE CURRENT posts, and **refit the shorting bar** before repeating the reading. Without the bar or the Pod, the plate circuit is open and the loose end is at full plate voltage. The meter should read the same both ways.
- [ ] After the first session, unplug the tester, let it discharge, and look for heat damage or loose wires.

## 6. Things nobody has checked yet

These apply to the published designs in general. Test them yourself if they matter to you.

- The isolation has not been tested at high voltage, and no board has been reviewed against a safety standard.
- The effect of a component failure or a wire coming loose has not been tested.
- Phase shift between the current and grid inputs has not been measured. It would cause an error in Gm.
- Accuracy across many tubes, ranges and temperatures has not been measured.
- The Rev B Pod has not been tested in any way beyond KiCad's checks and compiling its firmware.
