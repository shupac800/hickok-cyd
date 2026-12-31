# Hickok CYD digital companion

## Experimental open hardware for the Hickok 539A

**Author:** David Shuman<br>
**Release:** v0.1.0-experimental · December 31, 2026<br>
**Purpose:** Share a working personal prototype and editable next-revision design. No affiliation with Hickok.

## Executive summary

This project adds a touchscreen companion to a Hickok 539A while keeping the original analog meters and controls active. It displays bias, filament voltage, grid signal, plate and screen voltages, Line Adj voltage, plate current and computed effective transconductance. Optical sensing observes all eight button actuators, including both P4 buttons. Each measurement channel is calibrated separately against an independent reference meter; David uses a Fluke.

The modified Rev A prototype is running, including optional Wi-Fi telemetry. Rev B is an **unbuilt, unvalidated engineering design**. This release provides editable KiCad schematics and layouts, schematic PDFs, firmware, BOMs with uncertainties, and qualification notes. It provides no Gerbers, placement package or flashable firmware binary. A qualified first article and electrical safety review are required before relying on a new build.

## 1. Start here

| Read | Purpose |
| --- | --- |
| [Hookup and wafer takeoff guide](docs/hookup.md) | Candidate wafer landing points, modified Rev A terminal table, Rev B map; Line Adj primary terminals await photo/verification |
| [Hardware and Rev A modifications](docs/hardware.md) | Historical design versus reported as-built state, annotated wiring, pin/channel map, power and isolation boundaries |
| [Firmware build and telemetry](docs/firmware.md) | Exact two-profile builds, dependencies, tests, optional Wi-Fi and service isolation |
| [Calibration and measurement](docs/calibration.md) | Per-channel references, current calibration, conditional effective Gm and comparison procedure |
| [First article qualification](docs/qualification.md) | Required electrical gates, fault checks, known issues and unverified behavior |
| [Release validation](docs/validation.md) | Checks actually performed for this source release and their limits |
| [Licensing and dependencies](docs/licensing.md) | Hardware, firmware, documentation and retained third-party notices |
| [Contributing](CONTRIBUTING.md) | Useful reports and adaptation requirements |

Standalone HTML companions accompany the Markdown documents for local reading.

## 2. Architecture

![Architecture and isolation boundaries](docs/architecture.svg)

The isolated Pod measures tester-side signals and sends ADC data through an isolated SPI interface to the CYD display. The AMC3301 plate-current daughterboard supplies an additional isolation boundary between the shunt and Pod. SwitchSense reports optical actuator positions over the host-side I2C link. Line Adj means the true-RMS transformer-primary voltage **downstream of the LINE ADJUST rheostat**, rather than incoming wall voltage. P7 observes the original incoming-line test context; it does not change the quantity sensed by this channel.

## 3. Compatibility and release contents

| Hardware | Firmware selection | Evidence and limitations |
| --- | --- | --- |
| Original unmodified Rev A | None | Historical schematic/layout reference only; does not include host 3.3 V bodge or current input conversion |
| Rev A as modified | `POD_A_CURRENT=ON` | J4/AIN3 DC-coupled for 2 ohm AMC3301 daughterboard; grid AIN4, filament AIN2; personal prototype used on tester |
| Rev B | `POD_REV_B=ON` | Integrated 0.5 ohm current path on AIN7; switched bias/filament ranges and pedestal self-test; compiled and structurally checked, never physically built |
| SwitchSense Rev D hand-etch | Both profiles | Installed optical board; as-installed bit mapping differs from CAD button names; see hardware note |
| Passive Line Adj board | Compatible isolated secondary path only after qualification | Historical fallback design; not established as the installed sensor; donor transformer alone is not proof of insulation suitability |

The [system BOM index](hardware/system-bom.csv) identifies the bought display, assemblies, optional sensor, harness and unresolved installed items. BOMs: [Rev A as modified](hardware/rev-a-original/BOM-as-modified.csv), [current daughterboard](hardware/plate-current/BOM-source.csv), [Rev B engineering inventory](hardware/rev-b/RevB-parts.csv), and [SwitchSense](hardware/switch-sense/BOM-source.csv). Rev A unknown hand-installed parts are explicitly marked. Rev B values and supplier candidates are design evidence, not a checked shopping list.

Editable native files are under `hardware/`; the through-hole current-board PCB is withheld because its source has unresolved clearance, connectivity and parity findings (schematic and BOM remain); the through-hole current-board PCB is withheld because its source has unresolved clearance, connectivity and parity findings (schematic and BOM remain); PDF drawings are beside the corresponding schematic. KiCad can generate fabrication outputs from those sources, but their presence does not authorize manufacture or establish a safe design. Original local libraries are included where provenance is supported; vendor 3D models and generated manufacturing packages are withheld.

## 4. What has been demonstrated

David reported Rev A plate-current and effective Gm readings on one 6L6GC and one 12AU7 section, working low filament readings, optical detection of all eight actuators, and wireless waveform capture. These are prototype observations, not accuracy certification or general validation. A 6L6GC range B observation was approximately 6120 uS, 55.0 mA and 0.221 V grid RMS, alongside a stock pointer reading near 5550 micromhos. A 12AU7 observation on C was approximately 2645 uS, 9.5 mA and 0.510 V grid RMS, with a stock reading near 2640. Loaded grid amplitude and the bridge's nominal excitation explain some comparison differences; the proposed physical mechanism has not been independently established.

Effective Gm comes from synchronized plate-current and grid waveforms, not a copy of the analog meter and not mean current divided by grid RMS. It remains dependent on operating conditions, waveform weighting, rectifier balance and analog phase. It is not a universal datasheet Gm. See [calibration and interpretation](docs/calibration.md).

## 5. Known limits and adaptation

Rev B has no first article. Rev A's exact host regulator, installed capacitors and final bodge routing are not fully recorded. The SwitchSense J1 connection was reported intermittent. Optical position does not prove contact closure. The function selector is unsensed; plate-cap routing may bypass the shunt. Peaks between samples, analog phase errors and unequal rectifier backgrounds remain limitations. No automatic pass/fail, tube database, remote control or protective shutdown is provided.

Other Hickok models and other testers require their own traced schematic, switch-state map, measurement spans, stimulus frequency, current path and isolation design. Similar controls or socket numbers are insufficient evidence of compatibility. Preserve the original meter behavior and calibration, and prove the add-on's burden and unpowered behavior before adopting the measurement method.

## 6. Terms and project scope

David's original hardware contributions are licensed under [CERN-OHL-W-2.0](https://cern-ohl.web.cern.ch/), firmware under [MIT](https://opensource.org/license/mit), and documentation under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Third-party material keeps its own terms; see [licensing](docs/licensing.md) and `LICENSES/`. No trademark rights or rights to third-party manuals are granted.

This is an unsupported personal project shared for study and contribution, with no guarantee, kit or installation service. Tube testers contain hazardous voltage and stored energy. The [qualification gates](docs/qualification.md) are engineering requirements; a disclaimer does not make the assembly safe or certified.
