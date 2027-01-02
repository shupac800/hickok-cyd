# Calibration

## Calibrating the inputs, and how Gm is calculated

Calibration corrects each input against your own multimeter. You type in what the meter reads, and the display stores the correction. Without calibration, the voltage inputs show an estimate based on the resistor values. **Line Adj shows `Not calibrated` until its fit is saved.** Gm requires calibrated grid signal and plate current, plus a valid line waveform; it does not require a saved Line Adj fit.

Use a true-RMS meter that you trust. Do not calibrate against the tester's own meters.

The 539A assumes a nominal 115–120 V supply. In a 220–240 V region the tester needs a suitable step-down supply. Rev B's 80–130 V calibration limits apply to the adjusted primary voltage. A step-down transformer alone does not guarantee isolation. Line calibration involves hazardous voltage and requires an assessed fixture; it is not a step needed to unlock Gm.

## 1. Before you start

- Do all calibration except Line Adj on the bench, with the tester disconnected.
- Use an isolated, current-limited supply. Apply it across one input at a time, and measure at the Pod's J1 pins. Set both [power jumpers](hardware.md#4-power) to `CAL`.
- Let everything warm up for about 10 minutes.
- An asterisk beside a name means that input has a saved calibration.
- Calibration belongs to one particular Pod. Redo it if you change the Pod or any input part.

## 2. Saving a point

1. Tap **Calibration** and choose the input.
2. Apply a steady voltage and read it with your meter.
3. Type the reading and tap **SAVE POINT**. Hold the voltage steady until the screen confirms.
4. Repeat at the other points in the table below.
5. Apply a different voltage, not one of your calibration points, and check that the display agrees with your meter.

Each input keeps its latest 16 points. To erase them, tap **CLEAR CAL** twice. If a point is refused, the screen gives the reason, which is usually an unsteady source, or a voltage too low or too close to an earlier one.

## 3. Calibration points

| Input on screen | J1 pins | Suggested points |
| --- | --- | --- |
| Bias_Hi | 6 to 5 | 0 V and +8 V DC or higher |
| Bias_Lo | 6 to 5 | 0 V and +8 V DC |
| Fil_Hi, Fil_Lo | 7 and 8 | 5 to 6.3 V RMS, 50 or 60 Hz sine. One point each is enough |
| Grid_Sig | 9 and 11 | 1 V RMS, 50 or 60 Hz sine. One point is enough |
| Plate | 10 and 11 | +8 V and +25 V DC, or higher if you can do it safely |
| Screen | 12 and 11 | Same as plate |
| Plate mA | 15 and 16 | 0 mA and one point up to 410 mA, such as 50 mA |
| Line Adj | 1 and 2 | 115 V, then 125 V RMS. See below |

Bias and filament each have two ranges on the same pins. Calibrate each range separately.

Enter bias as a positive number, even though the dashboard shows it as negative.

**Low points and high voltages.** Calibrating the plate input at 25 V assumes that the input is equally accurate at 250 V. That should hold for this circuit, but it has not been checked. Compare it against a meter at normal plate voltage once the unit is installed.

**Plate current.** Pass the current through J1-15 and J1-16 with your meter in series. At zero, leave the supply connected. Then reverse the current and check that the `Nominal` value on the calibration screen goes negative by about the same amount. Corrections of more than 5% are refused, because they point to a wrong part or a wiring mistake.

**Line Adj.** Rev B senses the adjusted transformer primary through **J1 pins 1 and 2**; J2 is the separate power input. Both involve hazardous line voltage. The suggested 115 V and 125 V reference points bracket 120 V, but the Rev B firmware does not enforce bracketing. It accepts references from 80 to 130 V and requires a nominal span of at least 4 V, a reference span of at least 5 V, fitted gain from 0.8 to 1.2 and offset within ±25 V. Fixture and installation safety are covered in the [hardware notes](hardware.md#insulate-the-display).

## 4. How Gm is calculated

The 539A puts a small line-frequency signal on the grid. The Pod samples that signal and the plate current together for 200 ms, taking 400 samples of each. The firmware extracts the line-frequency part of both waveforms and divides one by the other. This removes the steady plate current and most of the rectifier ripple.

If the grid signal has sine and cosine parts $g_s,g_c$ in volts, and the plate current has $i_s,i_c$ in mA, then:

$$
G_m=1000\,\frac{i_s g_s+i_c g_c}{g_s^2+g_c^2}\quad[\mu\mathrm{S}]
$$

The factor of 1000 converts mA/V to microsiemens, which equal micromhos.

This is Gm under the 539A's test conditions, where the plate supply is pulsating DC. It will not exactly match a datasheet value measured on steady DC. Dividing the *average* plate current by the grid voltage does not give Gm.

The log also records an out-of-phase part, `quadrature_us`. It should be small. A large value suggests a wiring fault or a phase shift between the two inputs:

$$
G_{\mathrm{quad}}=1000\,\frac{i_c g_s-i_s g_c}{g_s^2+g_c^2}\quad[\mu\mathrm{S}]
$$

Two things can cause errors that the firmware cannot detect: a difference in phase shift between the two inputs, and unequal halves of the tester's plate rectifier.

## 5. Comparing with the tester's meter

**The touchscreen and the 539A's own analog meter can disagree on Gm, even when both are working properly.** On the 6L6GC below, the touchscreen read about 10% to 14% higher. On a 12AU7 triode the two agreed. The difference comes from how each one treats the grid signal.

### What each instrument assumes

Gm is the change in plate current divided by the change in grid voltage.

- **The analog meter** responds only to the change in plate current. Its scale is marked on the assumption that the grid signal is at its nominal value: 0.25 V RMS on ranges A and B, and 0.50 V RMS on range C. The meter cannot tell if the real signal is smaller.
- **The touchscreen** measures the grid signal at the same moment as the plate current, and divides by what it finds.

If the grid signal drops during the test, plate current changes less. The analog meter then reads low, and the touchscreen corrects for the drop.

### Measured results

These readings come from the author's earlier prototype.

| Tube and range | Touchscreen Gm | Plate current | Grid signal during test | Signal lost when the tube conducts | Touchscreen Gm rescaled to nominal signal | Analog meter |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 6L6GC, B | 6120 | 55.0 mA | 0.221 V | 14% | 5410 | 5550 |
| 6L6GC, C | 6260 | 52.3 mA | 0.422 V | 16% | 5280 | 5500 |
| 12AU7 one section, C | 2645 | 9.5 mA | 0.510 V | under 0.1% | 2700 | 2640 |

Gm is in micromhos. The rescaled column predicts what the analog meter should show:

$$
G_{\mathrm{meter}}\approx G_{\mathrm{touchscreen}}\times\frac{V_{\mathrm{measured}}}{V_{\mathrm{nominal}}}
$$

For the 6L6GC on range B, that is 6120 x 0.221 / 0.25 = 5410. The predictions land within about 4% of the analog meter for all three rows, so the grid signal accounts for most of the difference.

### Why the 6L6GC loses grid signal

The likely cause is **screen current**. It does not flow through the control grid, which is biased negative and draws almost no current. The screen current shares part of its *return path* with the grid circuit.

On Hickok's drawing 760W, the screen supply and the bias supply are the same 5Y3 rectifier circuit. Screen current goes from that supply to the screen, through the tube to the cathode, and then back to the 5Y3 winding's center tap. On the way back it passes through two things:

1. The tap on the resistor string (R9 to R12) that supplies the grid signal
2. Part of the BIAS control, R16

Both are also in series between cathode and grid. When the grid signal swings positive, screen current rises, and so does the voltage dropped across those resistances. That drop makes the grid more negative relative to the cathode, which cancels part of the signal. It is the same negative feedback that an unbypassed cathode resistor causes, except that here only the screen current produces it.

Plate current comes from a separate rectifier, the type 83, and returns through the Gm bridge without passing through the bias control. A triode has no screen, so the 12AU7 loses nothing.

A rough calculation gives a figure of the right size. The fraction of signal lost is:

$$
\frac{g_{s}R}{1+g_{s}R}
$$

Here $g_s$ is the change in screen current per volt of grid signal, and $R$ is the shared resistance. If the 6L6GC's screen current is about 7% of its plate current, $g_s$ is about 430 micromhos. At the 3 V bias used in this test, $R$ works out at roughly 200 to 400 ohms, depending on the setting of R18. The predicted loss is therefore about 8% to 15%, compared with 14% and 16% measured.

**This explanation has not been proven.** It is worked out from the schematic and these readings. The screen current was not measured, and only one 6L6GC and one 12AU7 were tested. If it is right, other tubes that draw screen current should also lose signal, and the loss should grow as the BIAS control is turned up.

### Which reading to use

- **Checking a tube against the roll chart:** use the analog meter. The chart's figures were written for that meter, on this kind of circuit.
- **Estimating actual Gm under the test conditions, or comparing tubes:** use the touchscreen, because it allows for differences in grid signal.
- **Do not adjust the touchscreen's calibration to match the analog meter.** A correction that suits a 6L6GC would make a 12AU7 read wrong.

### If the two still disagree

Work out the rescaled figure first. If it is still more than about 5% from the analog meter, check these:

1. Set the analog meter's zero before the test.
2. Set LINE ADJUST with P4 held down, so that the tube is loading the tester. Then set the bias, and check the line again.
3. Wait two or three seconds after the last adjustment. Let the tube and tester warm up for about 10 minutes.
4. Check the calibration of the grid signal and plate-current inputs.
