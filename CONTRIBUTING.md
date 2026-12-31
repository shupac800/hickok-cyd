# Contributing

## Evidence that helps improve an experimental instrument

## Executive summary

Reports should identify hardware, firmware profile, test conditions and reproducible behavior. Redact credentials, network addresses, serial-device identifiers, private logs and personal information before sharing.

## 1. Reports and proposed changes

Use the issue template for a defect or proposed adaptation. Include the public commit/tag, modified Rev A or Rev B, actual sensor/shunt, calibration state, selected tester function, button context, expected and observed result, and a minimal sanitized reproduction. Attach waveform excerpts only after checking every byte and metadata. Do not upload third-party manuals or images without rights.

For electrical changes, include the traced connection and voltage/isolation/burden evidence, a readable native schematic, netlist comparison and qualification scope. For firmware changes, run host tests and both supported profiles; explain any stored-data or telemetry change. No issue or merge constitutes approval to energize a new design.

## 2. Adapting another tester

Trace that instrument's actual circuitry and switching. Establish stimulus frequency/waveform, return topology, current path, full range, common-mode/fault voltages, insulation, sensor burden and a qualified calibration arrangement. A similar model number, socket pinout or front panel does not establish compatibility. Keep factory meters/controls active and record independent reference measurements before proposing a supported profile.
