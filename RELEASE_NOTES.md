# v0.1.0-experimental

## Initial public source release

## Executive summary

This source release shares David Shuman's Hickok 539A CYD companion and an unbuilt Rev B design. It retains the factory meters and controls, with modified Rev A firmware for the 2 ohm AMC3301 current daughterboard and a separate experimental Rev B profile.

## 1. Included

- Two explicit firmware profiles, optional read-only Wi-Fi telemetry, host tests and build instructions.
- Rev A modification record, annotated wiring, as-modified BOM, current-board schematic/BOM and historical original Pod design.
- Rev B editable native schematic/PCB, schematic PDF, engineering BOM, harness/channel map and first-article qualification checklist.
- Installed SwitchSense hand-etch design, housing CAD/STLs, per-channel calibration guide and independently computed effective Gm description.
- Line Adj naming, public Amazon transformer-donor link, scoped licenses, retained third-party notices, synchronized Markdown/HTML and source audit inventory.

## 2. Experimental limits

Rev B has never been built or physically validated. Exact public firmware images have not been flashed or hardware tested. Rev A host regulator/capacitor details and final line-sensor wiring need confirmation. The through-hole current-board PCB is withheld because the source has unresolved DRC, connectivity and parity findings; its schematic/BOM remain for review. SwitchSense has a reported intermittent connector. No claim of certification, universal Gm accuracy, safe installation or production readiness is made.

No Gerbers, assembly placement/order package, flashable binary, private history, credentials, session logs, unlicensed manuals, acquired logos or vendor 3D models are distributed. The source can generate future fabrication outputs after a qualified first article and electrical review. See the [README](README.md), [validation](docs/validation.md) and [qualification checklist](docs/qualification.md).
