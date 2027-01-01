# Licenses

## Which license applies to which files

You may use, change, build and sell from this project, provided you follow the license for each kind of file. The full texts are in the [`LICENSES`](../LICENSES/) folder. This page is a guide, and the license texts control.

| Files | License | Copyright |
| --- | --- | --- |
| Hardware designs, BOMs, OpenSCAD and STL files in `hardware/` | CERN-OHL-W-2.0 | 2026 David Shuman |
| Firmware, tests and Python tools | MIT | 2026 David Shuman |
| Documentation and diagrams | CC BY 4.0 | 2026 David Shuman |
| KiCad symbol and footprint libraries (`.kicad_sym`, `.pretty`), and KiCad library parts inside the design files | CC BY-SA 4.0 with KiCad's design exception | KiCad library contributors; changes and additions 2026 David Shuman |
| `third_party/DejaVuSansMono-Bold.ttf`, and `firmware/main/font_data.h` made from it | DejaVu and Bitstream font license, in [`third_party/LICENSE_DEJAVU`](../third_party/LICENSE_DEJAVU) | See that file |

KiCad's [design exception](https://www.kicad.org/libraries/license/) means that using its library parts does not force your own circuit design to be CC BY-SA.

For the hardware license, the source location is <https://github.com/shupac800/hickok-cyd>.

## Changes made for publication

- The public files use the names "Rev B" and "Line Adj". Two schematic notes were moved, and the pin names on U15 were redrawn for clarity.
- Vendor 3D models were removed because they cannot be redistributed.
- The display font was replaced with DejaVu Sans Mono Bold, and the screen saver artwork was replaced with a simple original design.

GPT-6, an AI model, assisted with these edits. No circuit connections or board routing were changed.

Claude Opus 5.6, another AI model, removed spare copper from the plate-current layout's isolation gap, enlarged three boards to move their mounting holes away from high voltage, updated the Rev A Pod files to match the working unit, and rewrote the documentation.

## Software this project depends on

None of these are included in the repository.

| Software | Used for | License |
| --- | --- | --- |
| ESP-IDF 6.0.2 | Compiling the firmware | Apache-2.0, plus separate licenses for some components and the Wi-Fi libraries |
| pyserial 3.5 | Wi-Fi setup | BSD-3-Clause |
| NumPy | Wi-Fi logging | BSD-3-Clause |
| Pillow 11.2.1 | Regenerating the font | HPND |
| Python-Markdown 3.10.2 | Making the HTML documentation | BSD-3-Clause |
| PyMuPDF 1.27.2 | Checking files before release | AGPL-3.0 or commercial |
| MathJax 4 | Showing equations in the HTML documentation, loaded from the web | Apache-2.0 |

If you distribute a compiled firmware file, it will contain ESP-IDF components. You must then follow their licenses as well as this project's MIT license.

## Not included

- Gerbers and pick-and-place files. You can make these from the KiCad files.
- Compiled firmware.
- Hickok manuals and schematics, which belong to others.

"Hickok" is used only to identify the tester this project fits. No trademark rights are granted.
