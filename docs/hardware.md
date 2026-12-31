# Hardware and the modified Rev A prototype

## Design evidence, as-built annotations and Rev B review

**Release:** v0.1.0-experimental<br>
**Status:** Original Rev A drawing retained as history; reported modifications distinguished from verified native design.

## Executive summary

The original Rev A schematic is not the complete wiring of the running modified Rev A prototype. Two important changes are the host-side 3.3 V dead-bug regulator powered from host 5 V, and conversion of the former FIL_LO J4/AIN3 cell to a DC-coupled current input. The annotated drawing below records those changes without inventing the unidentified regulator's pinout or installed capacitors.

Read the [hookup and wafer takeoff guide](hookup.md) alongside this hardware record. It retains the selector landing-point and de-energized continuity schedule, corrects J4 for the daughterboard, and marks the Line Adj primary terminal pair incomplete pending photo/verification.

## 1. Annotated as-built wiring

![Reported Rev A modifications; uncertain details marked](rev_a_as_built.svg)

The host regulator sits on the **CYD side** of the Pod isolation barrier. It is distinct from original Pod regulator U8 on the isolated measurement side. Prototype modification reports describe a 3.3 V supply derived from host 5 V. The exact regulator MPN, physical pins, host-rail connection points, output-load connections, startup sequence and installed capacitor values are unconfirmed. Its datasheet reportedly calls for 1 uF on input and output; that is a requirement to check against the identified device, not evidence that capacitors are fitted. Verify the host return and USB/backfeed behavior before using this as a wiring recipe. Never join HOST_GND and POD_GND across the barrier.

| Original Rev A | Reported modification | Remaining confirmation |
| --- | --- | --- |
| Host isolator supply expected from CYD 3.3 V | Added dead-bug 3.3 V regulator from host 5 V | MPN, pinout, mounting, actual input/output connections, decoupling, startup and backfeed |
| J4 FIL_LO / AIN3 AC voltage cell | 2 ohm AMC3301 differential current output, DC coupled | Installed output polarity, continuity, current-path coverage and final population |
| FIL_LO A0/A1/B0/B1: 1 Mohm | Four 75 kohm 0.1% Susumu RG3216P-7502-B-T5 | Corresponding refs R401/R402/R404/R405; verify on physical board |
| FIL_LO A2/B2: coupling capacitors | Two 0 ohm links, candidate RC1206JR-070RL | Former capacitor refs C404/C405; verify installed links |
| FIL_LO local 0603 feedback/pedestal/filter parts | Retained: RL/RP 200 kohm, RF 100 kohm, CP/CF 100 pF | Verify no additional undocumented changes |

The [as-modified BOM](../hardware/rev-a-original/BOM-as-modified.csv) is the original design inventory plus those explicit changes and unknown host-side additions. The [through-hole current-board BOM](../hardware/plate-current/BOM-source.csv) is separate. Parts in a design BOM are not proof of their installed identity. The optional shunt candidates in older notes are not interchangeable without fresh calibration and qualification.

## 2. Rev A channels and current path

| Input | ADC | Use |
| --- | --- | --- |
| J1 BIAS_HI | AIN0 | Bias high range |
| J2 BIAS_LO | AIN1 | Bias low range |
| J3 FIL_HI | AIN2 | Every filament measurement |
| Modified J4, formerly FIL_LO | AIN3 | DC-coupled plate current from 2 ohm AMC3301 board |
| J5 GRID_SIG | AIN4 | Grid excitation fundamental and waveform |
| J6 PLATE | AIN5 | Plate voltage |
| J7 SCREEN | AIN6 | Screen voltage |
| J8 Line Adj (`LINE_AUX` in firmware) | AIN7 | Isolated Line Adj sensing path; verify actual fitted sensor |

The daughterboard shunt is in the verified plate-current series path; its high side can sit at hazardous plate potential. The AMC3301 isolated low side is powered from the Pod isolated rail and returns to POD_GND. OUTP/OUTN feed the positive/negative J4 differential inputs; final connector pin/polarity must be checked on the actual assembly. The nominal 2 ohm shunt, 8.2 amplifier gain and 2/3 Pod gain give 10.9333 mV/mA at the ADC around 1.500 V. The +/-125 mA limit applies to instantaneous current, not just the displayed mean. The plate-cap path may bypass the front-post shunt. Verify every relevant tube routing with the tester unplugged and discharged.

The through-hole current-board PCB layout is withheld: the source baseline has 23 DRC findings, 20 unconnected items and two schematic/PCB net conflicts. Its schematic and BOM are provided for review; those findings must be resolved against the actual assembly before reproducing the board. This publication does not infer that the source layout is the exact installed artwork.

## 3. Line Adj sensor and transformer source

“Line Adj” means transformer-primary true-RMS voltage after the line-adjust rheostat. It is distinct from incoming mains, and from the original meter's P7-selected incoming-line context. Public schematic/PCB electrical labels use `LINE_ADJ`; legacy firmware channel/telemetry/calibration identifiers retain `LINE_AUX` for compatibility. The dashboard label is “Line Adj.”

The documented preferred transformer donor source is the [EC Buying 5Pcs ZMPT101B active-output voltage-transformer module, ASIN B0G1S9V4D8](https://www.amazon.com/dp/B0G1S9V4D8). Prototype sourcing notes identify it as the ZMPT101B/LM358 donor module. This recommendation concerns **harvesting the transformer** for the passive Line Adj board, not assuming the complete inexpensive powered module is mains-safe. Current availability, price, authenticity and insulation qualification are unverified. Verify the donor's actual transformer and pinout before use.

The passive source design uses ZMPT101K-compatible pads and a ZMPT101B candidate; earlier notes give a 12.7 by 10 mm pin grid. Confirm the actual donor, body clearance, winding isolation, ratio, burden, working/transient voltage and thermal limits against manufacturer information. The original design's 200 ohm burden differs from cited manufacturer characterization conditions and requires empirical calibration. A powered LM358 module used on a direct CYD IO39 test path is a separate implementation: it must not be confused with the passive transformer's secondary feeding Pod J8. Available records do not establish the final installed line-sensor wiring; that is an as-built confirmation item.

## 4. Rev B integrated design

Rev B integrates line sensing, isolated power, a 0.5 ohm AMC3301 current input, SPI-controlled range selection, pedestal self-test and status indication. It has **never been built or bench validated**. [Editable source](../hardware/rev-b/Hickok-Pod-RevB.kicad_pro), [engineering BOM](../hardware/rev-b/RevB-parts.csv), [channel map](../hardware/rev-b/RevB-channels.csv), [harness review](../hardware/rev-b/RevB-harness.csv) and [open review items](../hardware/rev-b/RevB-review.csv) describe the design evidence. Its MPNs and footprints are candidates pending qualification; this is not an assembly-order release.

| Rev B ADC | Signal |
| --- | --- |
| AIN0 | Line Adj |
| AIN1 | Bias, two switched ranges |
| AIN2 | Pedestal monitor/self-test |
| AIN3 | Filament, two switched ranges |
| AIN4 | Grid |
| AIN5 / AIN6 | Plate / screen voltage |
| AIN7 | Plate current, 0.5 ohm shunt |

Rev B's current sensitivity is 2.73333 mV/mA; nominal instantaneous span is +/-500 mA. Its calibration namespace is `pod_cal_revb_l0`, intentionally independent of Rev A. A three-byte SPI transaction latches SELFTEST at bit 0, filament RANGE_SEL at bit 1, BIAS_SEL at bit 2 and status LED at bit 7. Matched power-source shunts and the CAL/NORM harness require physical review, including incorrect shunt states, cable swaps, USB backfeed, startup and fault behavior. Static connectivity checks cannot qualify those conditions.

## 5. SwitchSense and housing

The published native board is the Rev D **header-equipped hand-etch** variant reported built and installed. Superseded alternatives and unbuilt layouts are omitted. The eight optical pairs feed a PCF8574 at 0x20. The installed order P1, P2, P3, P4NL, P4L, P5, P6, P7 maps to bits **3, 4, 2, 5, 1, 6, 0, 7**. Beam clear reads zero; a blocked beam reads one. CAD names run in the opposite physical direction; use the installed map when interpreting firmware.

J1 uses a reversing four-wire cable; the board has no reverse-cable protection. Verify connector numbering against the actual CYD and board with power off. The CYD I2C interface uses GPIO32 SDA and GPIO25 SCL, 3.3 V and host ground. The reported hand-etch build omits R31/R32 and uses CYD pull-ups. A later intermittent J1 connection remains a known issue; validate all optical clear/blocked states, bright-light response and bus rise times after repair. Optical state alone does not prove the tester's electrical contacts closed.

OpenSCAD housing, bar-reference dimensions, snap spacer source and corresponding housing/spacer STLs are included under `hardware/switch-sense/housing/`. They are prototype mechanical artifacts, not validated insulation, flame or fit specifications. The bar source is a fit reference, not an instruction to replace the original bar. Recheck travel, adhesion, clearance, cable strain relief and full return of every button after installation.
