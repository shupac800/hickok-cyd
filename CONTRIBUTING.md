# Contributing

## Reporting problems and proposing changes

Build reports are especially useful, whether or not your build worked. Nobody has built a Rev B Pod yet.

One person maintains this project in spare time. Replies may be slow, and not every build can be debugged remotely.

## Reporting a safety problem

Stop using the tester and disconnect power if safe. Do not power it up again to collect evidence. See [safety and security reports](SECURITY.md) for the public hazard report and the private software vulnerability channel.

## Reporting a problem

Open an issue and include:

- Which release your board files came from, and any parts you changed
- The firmware version shown at the lower right of the Settings screen
- Which inputs are calibrated
- The tube, tester settings and button pressed
- What you expected and what happened
- J4 and J5 positions, USB connection and any supply readings already taken during the [bench test](docs/bring-up.md#3-bench-test-away-from-the-tester)
- A photo or log, if you have one

Before posting, remove Wi-Fi names, passwords and network addresses from logs. Do not upload scans of Hickok manuals.

## Proposing a change

**Hardware:** include the edited KiCad files and a note on why the change is needed. For anything connected to the tester, state the highest voltage it will see and the ratings of the parts you chose. KiCad files cannot be reviewed as text, so also attach:

- Before and after pictures of each board layer or schematic area you changed
- The KiCad ERC and DRC results, with any new message explained
- Whether you have built and tested the change

**Firmware:** run the [PC tests](docs/firmware.md#5-running-the-tests) and compile the firmware with and without Wi-Fi. Mention any change to saved calibration or to the Wi-Fi data format.

For Rev B, run `python hardware/rev-b/tools/check_power.py` and `python hardware/rev-b/tools/check_sch_junctions.py` from the repository root. The power check uses KiCad 10's `kicad-cli` on your PATH to export the saved schematic.

## Checking a pull request

Install the tools with `python -m pip install -r requirements-tools.txt`. Edit documentation in Markdown, then regenerate its HTML companions. Stage your intended changes before running the publication audit, which reads the Git index.

```text
python tools/render_docs.py
git add <changed files and their HTML companions>
python tools/audit_publication.py --write-inventory
git add docs/publication-inventory.json
```

Review the staged changes before committing. CI runs the PC tests, audits the published files and checks that the inventory and HTML match the sources.

## Adapting this to another tester

Other Hickok models may look alike but use different circuits. Before changing the design, work out the following from the schematic and from measurements:

- The highest voltage at each connection point, including peaks
- The size and frequency of the grid test signal
- Where plate current can be measured, and whether all tubes use that path
- Which point can serve as Pod ground

A pull request for another model should include that information.
