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
- [ ] On the Pod, confirm there is no connection between Pod ground (J9) and display ground (Rev A J10-6).
- [ ] On the plate-current board, confirm there is no connection between any J1 terminal and any J2 terminal.
- [ ] On the line-voltage board, expect about 60 kohm across J1, a low resistance across J2, and no connection between them.
- [ ] Check every wire in the display cables, including the [reversed SwitchSense cable](switchsense.md#4-cable).

## 3. Bench test, away from the tester

Leave the tester inputs disconnected. Power the display and Pod from a current-limited 5 V supply, or from USB.

- [ ] Rev A: check for 5 V at J10-7 and 3.3 V at the tab of U10, both against J10-6. On boards without U10, check for 3.3 V at J10-1.
- [ ] Measure these against Pod ground: isolated 5 V, 3.3 V, and the 3.000 V reference (U9 output).
- [ ] Load the [firmware](firmware.md). The dashboard should appear, and the dashes in the boxes should change to readings or messages once the Pod is connected.
- [ ] Check SwitchSense with a piece of card, as described in the [SwitchSense guide](switchsense.md#5-install-and-test).
- [ ] Feed each input a safe, known voltage from an isolated supply, and check that the right box responds with about the right value.
- [ ] Turn power off and on several times. Check that the Pod always starts.
- [ ] [Calibrate](calibration.md) every input that you can at low voltage.

For Rev B, also check both [power jumper positions](hardware.md#6-rev-b) one at a time, with J2 disconnected for `CAL`. Look for any voltage fed back into the unused source. The first time you apply line power to J2, use a fused, enclosed setup.

## 4. Installation check, tester unplugged

- [ ] Every wire is labeled, continuity checked and fixed in place.
- [ ] Nothing at line or plate voltage can be touched, including the plate-current board, the line-voltage board and the PLATE CURRENT posts.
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
- [ ] Unplug the Pod harness and repeat the reading. The tester's own meter should read the same with and without the Pod connected.
- [ ] After the first session, unplug the tester, let it discharge, and look for heat damage or loose wires.

## 6. Things nobody has checked yet

These apply to the published designs in general. Test them yourself if they matter to you.

- The isolation has not been tested at high voltage, and no board has been reviewed against a safety standard.
- The effect of a component failure or a wire coming loose has not been tested.
- Phase shift between the current and grid inputs has not been measured. It would cause an error in Gm.
- Accuracy across many tubes, ranges and temperatures has not been measured.
- Rev B has not been tested in any way beyond KiCad's checks and compiling its firmware.
