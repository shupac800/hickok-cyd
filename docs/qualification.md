# First article electrical qualification

## Required gates before a new installation is treated as usable

**Status:** Rev B unbuilt/unvalidated. Prototype operation does not close these gates for another assembly.<br>
**Scope:** High voltage, line sensing, isolation, current routing, power sequencing and faults.

## Executive summary

An editable layout and a clean design-rule result cannot establish a safe instrument. A person competent in mains and high-voltage measurement must qualify the assembled hardware, enclosure, wiring, power sources and operating states. Keep the original tester functional and its meters active; identify a safe restoration path before changing it.

## 1. Mandatory electrical gates

- [ ] Trace the actual tester, with power disconnected and stored energy discharged. Record selected grid/cathode/plate/filament paths, P4/P7 states, plate-cap bypass, all returns and the loaded line-adjust measurement pair. Never assume chassis, CT, cathode, shunt high-side return and host ground are interchangeable.
- [ ] Establish normal, startup, shutdown, switching, reset, unpowered and single-fault differential/common-mode voltages. Select parts, connectors, leads, guards and protection for the actual working/transient voltages and available energy. Identify applicable insulation and equipment standards with a qualified reviewer.
- [ ] Inspect PCB creepage and clearance separately, including slots, solder, contamination, humidity, altitude assumptions, connector cavities and wiring. A component's dielectric test rating is not a system working-voltage certification. Verify the unpopulated/keyed Rev B connector positions contain no unintended metal.
- [ ] Identify every fitted regulator, isolation converter, transformer and amplifier. Check manufacturer pinouts, package land patterns, power/thermal limits, decoupling, minimum load and approved insulation conditions. Resolve the Rev A host regulator and its input/output capacitors before relying on the bodge.
- [ ] Verify HOST_GND/POD_GND/high-side return separation, protective-earth continuity and touch protection. Do not lift protective earth. Never put an earth-referenced scope or ordinary USB ground on an unverified tester node. Use appropriately rated differential instrumentation for energized characterization.
- [ ] Verify fusing, strain relief, enclosure, clearances, insulation integrity, guarded connectors and service access. Evaluate fault energy in the shunt path, open/short sensor, failed regulator, insulation failure, loose wire, reversed cable and disconnected returns. A display is not a protective shutdown.

## 2. Power and backfeed tests

- [ ] Start on a current-limited low-energy fixture with the tester absent. Verify every rail, polarity, load and ground identity. Check both powered and unpowered isolation boundaries for unintended conduction/loading.
- [ ] For Rev A, prove host 5 V to added 3.3 V regulator behavior during CYD startup, shutdown and disconnected power, including GPIO drive into unpowered isolator/buffer paths. Determine actual capacitor placement and stability from the identified device.
- [ ] For Rev B, test both allowed matched CAL/NORM shunt states, all forbidden mixed states, absent/slow/rising supplies, brownout, source overlap, reverse leakage, cable loss and connector swaps. Keep PC USB disconnected from tester-connected hardware. Qualify any service fixture separately.
- [ ] Confirm removal or failure of the add-on cannot energize touchable host/PC connections or damage the stock tester. Verify the original plate shorting bar can be restored with all sources disconnected and energy discharged.

## 3. Measurement and firmware acceptance

- [ ] Compare every channel against independently calibrated references at multiple points, polarities and representative common-mode voltages. Measure burden/loading with the monitor connected, disconnected and unpowered; establish that stock bias, stimulus and pointer behavior are not materially shifted.
- [ ] Verify current zero, shunt value, polarity, mean, instantaneous crest, pulse bandwidth and plate-cap routing. Check both current and grid analog gain/phase at the actual stimulus frequency and harmonics. Characterize rectifier imbalance before interpreting Gm.
- [ ] Verify timestamp spacing, sample loss, overload/rail rejection, clipping between samples, 50/60 Hz operation, stale-data suppression, physical span guards, invalid waveforms and calibration rejection/persistence on the assembled device.
- [ ] Exercise every optical button individually, both P4 halves, mechanical locking/unlocking, short presses, mixed presses, polling loss and reconnect. Repair intermittent SwitchSense J1 and verify bright-light response and I2C margins. Prove full mechanical return after installing the housing.
- [ ] On Rev B, measure range-switch and self-test settling, pedestal integrity, startup/brownout behavior and status indication. Self-test has blind spots: a stuck filament switch can retain the same pedestal step; bias may be inconclusive near zero; rail cases can be inconclusive. Passing self-test is not a safety or complete analog-path test.
- [ ] Verify all dashboard/calibration/settings screens and the new font/saver on actual hardware, including low/high ranges, diagnostics, rotation, touch, backlight, HOLD/LIVE distinction and optional Wi-Fi without sampling interference.
- [ ] Repeat paired tube measurements over operating ranges, warm-up, temperature and days. Document uncertainty and unresolved differences. Do not fit an arbitrary scalar solely to match the original pointer.

## 4. Open issues

Rev B has no first article. Rev A's exact regulator installation and final line-sensor implementation are incompletely recorded. SwitchSense J1 intermittency was reported. Plate-cap current coverage, selector position, electrical contact closure, analog phase, fault behavior, insulation and broad tube/range accuracy remain unqualified. No result in this source release closes those items. Stop any affected channel when its return, isolation rating or routing cannot be established.
