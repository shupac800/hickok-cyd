# Contributing

## Reporting problems and proposing changes

Build reports are especially useful, whether or not your build worked. Nobody has built a Rev B Pod yet.

One person maintains this project in spare time. Replies may be slow, and not every build can be debugged remotely.

## Reporting a safety problem

If something gave a shock, overheated, smoked or damaged a tester, unplug it and stop using it. Then open an issue with "Safety" at the start of the title, even if you are not sure of the cause. Say what was connected, what you touched or saw, and which board and release you used. Do not power it up again to collect more evidence.

## Reporting a problem

Open an issue and include:

- Which release your board files came from, and any parts you changed
- The firmware version shown at the lower right of the Settings screen
- Which inputs are calibrated
- The tube, tester settings and button pressed
- What you expected and what happened
- For a board that does not work, the supply voltages from the [bench test](docs/bring-up.md#3-bench-test-away-from-the-tester)
- A photo or log, if you have one

Before posting, remove Wi-Fi names, passwords and network addresses from logs. Do not upload scans of Hickok manuals.

## Proposing a change

**Hardware:** include the edited KiCad files and a note on why the change is needed. For anything connected to the tester, state the highest voltage it will see and the ratings of the parts you chose. KiCad files cannot be reviewed as text, so also attach:

- Before and after pictures of each board layer or schematic area you changed
- The KiCad ERC and DRC results, with any new message explained
- Whether you have built and tested the change

**Firmware:** run the [PC tests](docs/firmware.md#5-running-the-tests) and compile the firmware with and without Wi-Fi. Mention any change to saved calibration or to the Wi-Fi data format.

**Documentation:** edit the `.md` files only. Then run `python tools/render_docs.py` to update the HTML copies. It needs the `Markdown` package.

## Adapting this to another tester

Other Hickok models may look alike but use different circuits. Before changing the design, work out the following from the schematic and from measurements:

- The highest voltage at each connection point, including peaks
- The size and frequency of the grid test signal
- Where plate current can be measured, and whether all tubes use that path
- Which point can serve as Pod ground

A pull request for another model should include that information.
