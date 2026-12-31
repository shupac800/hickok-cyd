# Pod hookup and wafer takeoff guide

## De-energized identification, modified Rev A lead schedule and Rev B mapping

**Basis:** Project wiring notes and the 539A factory drawing 760W, alteration A, April 19, 1949.<br>
**Status:** Electrical landmarks for verification; physical lugs and the Line Adj primary terminal pair remain to be confirmed on the actual tester.<br>
**Scope:** Modified Rev A with the 2 ohm current daughterboard. Original FIL_LO voltage instructions are superseded.

## Executive summary

Identify each takeoff by its circuit function, visible conductor trace and de-energized continuity in a documented selector setup. A schematic position is not a verified solder-lug position. This guide preserves the original wafer landing-point schedule while correcting J4 for the current daughterboard and separating the Rev B connector map. It is not an installation-ready or live-hookup procedure.

The Line Adj signal is transformer-primary true-RMS voltage downstream of the LINE ADJUST rheostat. Physical identification of the exact primary terminal pair remains pending a photograph and de-energized trace/continuity verification. **That section is incomplete.** No primary lug numbers or panel-meter shortcut are inferred. The rest of this draft can be reviewed without that photo.

## 1. Prepare and identify with power removed

Unplug the tester, disconnect all external sources and Pod/CYD/PC USB harnesses, and verify stored energy has discharged with suitably rated instrumentation before handling or continuity testing. Leave the test sockets empty. Photograph and identify the underside controls and relevant wires; do not attach a conductor to a guessed lug. Preserve protective earth and keep HOST_GND, POD_GND/CT, cathode and shunt high-side return distinct.

For the initial trace, use the documented adjustable-bias reference state: ADJUST BIAS/NORMAL, CATH ACT NORMAL, SHORTS/TEST at TEST, stock PLATE CURRENT and SELF BIAS bars fitted, and P4 released. Compare P4-released/pressed paths only while de-energized. In-circuit windings, contacts and shorting bars can make unrelated candidate lugs read similarly low. Use continuity together with the visible conductor trace and selector routing; a low resistance by itself does not identify the correct takeoff.

The existing notes use an empty **6L6 reference setup JR-5347-2 at 6.3 V**. Confirm that setup against the documentation for the actual tester before using it. The corresponding octal continuity check points are heater 2/7, grid 5, plate 3, screen 4 and cathode 8. Use the keyed underside socket view or a numbered breakout. These pins are verification landmarks for that setup, not universal permanent taps. Repeat in another documented socket routing to distinguish an element feed from a fixed socket-pin lug.

Consult the factory 539A documentation for component and selector identification; [an external manual transcription/reference](https://www.notice-facile.com/en/manual/2718240/hickok%2B539a) is linked without redistributing its drawings. Obtain and verify the applicable factory drawing/edition independently. No manual crops, annotated scans, private correspondence or serial-specific photographs are included here.

## 2. Modified Rev A terminal schedule

Follow the actual PCB pin-1 mark. The original Rev A channel connectors use pin 1 IN+ and pin 2 IN−; both J9 positions share POD_GND. This table gives **electrical targets to verify**, not a claim that an angular wafer position has been established on every chassis.

| Pod terminal | Current use | Electrical landmark / candidate landing point to verify |
| --- | --- | --- |
| J1-1 | BIAS_HI IN+ | R16 BIAS potentiometer wiper; identify its moving-contact lug by trace and opposite changes of resistance to the two ends |
| J1-2 | Single-ended bias return position | Leave empty; this cell references J9 |
| J2-1 | BIAS_LO IN+ | Same verified R16 wiper through an insulated branch; establish permitted bias range and overrange behavior before connection |
| J2-2 | Single-ended bias return position | Leave empty; this cell references J9 |
| J3-1 | FIL_HI IN+ | FIL No. 1 rear end-wafer feed traced from the transformer-return end of R3, opposite R4 |
| J3-2 | FIL_HI IN− | FIL No. 2 rear end-wafer feed traced from the separate FILAMENT voltage selector common |
| Modified J4-1 | Plate-current differential IN+ | Daughterboard OUTP; source schematic maps daughterboard J2-2 to Pod J4-1; verify installed polarity and pin numbering |
| Modified J4-2 | Plate-current differential IN− | Daughterboard OUTN; source schematic maps daughterboard J2-1 to Pod J4-2; verify installed polarity and pin numbering |
| J5-1 | GRID_SIG IN+ | GRID No. 3 rear end-wafer feed on the GRID CAP net; trace the GRID CAP/R30/L1-side conductor and prove routing to the selected grid |
| J5-2 | GRID_SIG IN− | CATHODE No. 6 rear-section feed at the upper R27 node as drawn; verify the tube-side cathode feed |
| J6-1 | PLATE voltage IN+ | PLATE No. 4 rear end-wafer feed from the selector side of the PLATE CURRENT path; prove routing to the selected plate |
| J6-2 | PLATE voltage IN− | Same verified cathode takeoff as J5-2 |
| J7-1 | SCREEN voltage IN+ | SCREEN No. 5 rear end-wafer feed at the selector-side R32/L3 node; prove routing to the selected screen |
| J7-2 | SCREEN voltage IN− | Same verified cathode takeoff as J5-2 |
| J8-1 | Line Adj differential IN+ | Only the passive line board's isolated secondary SENSE_P, J2-2, if that implementation is fitted and qualified |
| J8-2 | Line Adj differential IN− | Same passive board's isolated secondary SENSE_N, J2-1; never its primary or a mains conductor |
| J9-1 | POD_GND / measurement reference | 5Y3 high-voltage winding center-tap bus; candidate R16 end opposite the end connected to R17; verify the complete trace |
| J9-2 | Duplicate POD_GND position | Leave empty when one correctly verified CT lead is used |

J4 is **not a spare low-filament input** on the supported build. Never branch the heater feed to a restuffed J4. FIL_HI/AIN2 handles every filament reading. The 75 kohm restuff and DC-coupling links are described in [hardware modifications](hardware.md). The daughterboard low-side supply comes from the Pod's isolated 3.3 V rail and POD_GND; it is separate from the added host-side regulator. The source current-board connector schedule maps J2-3 to Pod U8 output and J2-4 to J9, subject to verification of the actual assembly. Its high-side shunt leads belong in the independently proved plate-current series path, not on J4.

Use one insulated R16 wiper branch for the two bias inputs and one insulated, verified selected-cathode branch for the three differential returns. Keep the heater pair together. Keep CT/J9 separate from the cathode branch, host ground and chassis. Remove every bench-only return jumper before considering a chassis installation. Do not infer installed wire colors or connector orientation from this table.

## 3. Wafer identification and continuity evidence

![Original functional takeoff map; no physical lug positions implied](hookup_takeoffs.svg)

| Target | Locate by the circuit trace | De-energized reference check |
| --- | --- | --- |
| CT / Pod reference | R16 end opposite its R17-connected end, traced to the 5Y3 160–0–160 V winding center tap | Establish the same electrical net throughout; distinguish the adjacent 2.5–0–2.5 V filament winding and its center connection |
| Bias | R16 wiper, not either end terminal | Turning BIAS changes resistance to its ends in opposite directions; absolute in-circuit resistance can be affected by other paths |
| Filament pair | No. 1 rear end-wafer feed from R3 and No. 2 rear end-wafer feed from the filament voltage selector common | In the verified empty 6L6 setup, prove direct routing to octal 2/7; winding resistance can make both feeds appear connected |
| Grid | GRID No. 3 rear end wafer, traced from GRID CAP net and the GRID CAP side of R30/L1 | Prove selected grid routing to octal 5; do not treat a schematic “upper-left” terminal as the actual angular lug location |
| Plate voltage | PLATE No. 4 rear end-wafer feed traced from the selector side of the plate-current path | Prove selected plate routing to octal 3; both front posts have shown unexpectedly low continuity in prototype notes, so trace the conductors as well |
| Screen | SCREEN No. 5 rear end-wafer feed traced from the selector side of R32/L3 | Prove selected screen routing to octal 4 |
| Cathode | CATHODE No. 6 rear section, upper R27 node as drawn, on the verified selected-cathode path | Prove selected cathode routing to octal 8; SELF BIAS posts are tracing landmarks, not interchangeable ground points |

“Rear end wafer” in the source notes means the end wafer farthest from the knob, represented as the rightmost rear-row wafer on the factory drawing. Confirm the actual assembly and viewing direction before assigning any physical terminal. If more than one candidate reads low, trace the wire and repeat in another documented selector routing. A point that always follows one fixed socket pin may be on the socket side rather than the intended element-feed side.

Keep the stock plate bar fitted during identification of the voltage harness. Qualifying current insertion is a separate operation performed with all sources removed and stored energy discharged: establish which post is supply-side, which is selector-side, the actual series path under relevant switch states, the restoration procedure and any plate-cap bypass. Do not lift a live shorting bar or assume a low displayed current proves the path is safe or connected.

## 4. Rev B mapping is different

Rev B uses a selective 16-position J1 and an integrated 0.5 ohm current path. It is unbuilt and unvalidated. The Rev A two-terminal connector labels above do not identify Rev B cavities. Verify the [Rev B harness register](../hardware/rev-b/RevB-harness.csv), the native drawing and actual mating-face numbering before making any harness.

| Rev B J1 cavity | Intended signal | Electrical target |
| --- | --- | --- |
| 1 / 2 | LINE_A / LINE_B | The separately verified adjusted-primary pair; exact physical terminals still pending |
| 3 / 4 | Key / empty | No metal posts or contacts; confirm actual keyed assembly |
| 5 | CT / POD_GND | Verified 5Y3 high-voltage winding center-tap reference |
| 6 | BIAS | Verified R16 wiper |
| 7 / 8 | FIL_A / FIL_B | Verified selected filament feeds |
| 9 | GRID | Verified selected grid feed |
| 10 | PLATE voltage sense | Selector-side plate feed; separate lead from cavity 16 up to the tester post; no PCB/plug strap |
| 11 | CATHODE | Verified selected cathode feed; no CT/chassis jumper |
| 12 | SCREEN | Verified selected screen feed |
| 13 / 14 | Empty | No metal posts, contacts, stubs, crimps or wires |
| 15 / 16 | PLATE_IN / HGND | Proved supply-side and selector-side plate-current posts; hazardous high-side return, never host or CT ground |

The Rev B J2 AC power input is a separate power branch; it must not be confused with J1's adjusted-primary sensing pair. Rev B J10 is the host power/SPI harness, not a tester takeoff connector. Its CAL/NORM power scheme, connector insulation and all fault states require [first article qualification](qualification.md).

## 5. Line Adj primary hookup — incomplete pending photo

The only established target is the transformer primary **downstream of the line-adjust rheostat**, independent of whether P7 is pressed. Identify both conductors by the actual circuit trace and de-energized verification. The replacement panel meter's terminals are not a shortcut to this identification. Do not infer a rheostat wiper, a particular lamp lug, incoming line or a physical terminal number from an incomplete photograph or the drawing's layout.

The outstanding photo must show enough underside context to identify the transformer-primary conductors, line-adjust network and relevant switch/lamp routing. Mark candidate nodes only after comparing it with the actual wiring, then confirm continuity with power removed and energy discharged. A photo cannot establish insulation ratings, absence of voltage or electrical continuity by itself. **No verified physical primary terminal pair is supplied in this release.**

For the passive Line Adj board, J1 is its hazardous primary-side input; its isolated J2 secondary alone feeds Pod J8. The donor-transformer source and limitations are in [hardware](hardware.md#3-line-adj-sensor-and-transformer-source). A powered ZMPT101B/LM358 module connected to CYD IO39 is a separate implementation; do not combine that path with this passive-board schedule or assume it is the actual fitted line sensor. Final installed line-sensor wiring is still an as-built confirmation item.

## 6. Harness acceptance gates

Label both ends of every lead with connector, cavity and electrical node before trimming. Record the verified actual lug and continuity result. With the harness disconnected from the Pod and tester, ring out each conductor and check for unintended bridges. On the chassis, compare any low readings to the original circuit before drawing conclusions. Qualify insulation, wire/connector voltage and temperature ratings, guards, strain relief, hot-part clearance, moving-switch clearance, fusing and restoration to stock behavior.

Before any energized attachment, establish normal and fault differential/common-mode peaks for every input and its return; mean DC or RMS alone does not establish peak headroom. Verify sensor loading, powered and unpowered behavior, isolation and backfeed in the actual complete assembly. Use appropriately rated differential instrumentation for energized characterization; no ordinary earth-grounded scope or PC USB connection belongs on an unverified tester-connected system. Treat other selector routes, SELF BIAS, SHORTS and rectifier tests as separate conditions. See [qualification](qualification.md) and [calibration](calibration.md). This guide's remaining work is physical identification and electrical qualification, not a speculative live hookup.
