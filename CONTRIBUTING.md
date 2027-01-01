# Contributing

## Reporting problems and proposing changes

Build reports are especially useful, whether or not your build worked. Only one unit exists so far.

## Reporting a problem

Open an issue and include:

- Which Pod you have (Rev A or Rev B) and any parts you changed
- The firmware version shown at the lower right of the Settings screen
- Which inputs are calibrated
- The tube, tester settings and button pressed
- What you expected and what happened
- A photo or log, if you have one

Before posting, remove Wi-Fi names, passwords and network addresses from logs. Do not upload scans of Hickok manuals.

## Proposing a change

**Hardware:** include the edited KiCad files and a note on why the change is needed. For anything connected to the tester, state the highest voltage it will see and the ratings of the parts you chose.

**Firmware:** run the [PC tests](docs/firmware.md#5-running-the-tests) and compile both the Rev A and Rev B versions. Mention any change to saved calibration or to the Wi-Fi data format.

**Documentation:** edit the `.md` files only. Then run `python tools/render_docs.py` to update the HTML copies. It needs the `Markdown` package.

## Adapting this to another tester

Other Hickok models may look alike but use different circuits. Before changing the design, work out the following from the schematic and from measurements:

- The highest voltage at each connection point, including peaks
- The size and frequency of the grid test signal
- Where plate current can be measured, and whether all tubes use that path
- Which point can serve as Pod ground

A pull request for another model should include that information.
