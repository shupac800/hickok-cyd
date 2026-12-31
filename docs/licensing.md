# Licensing and dependency inventory

## Scope of original contributions and retained third-party terms

**Release:** v0.1.0-experimental · December 31, 2026

## Executive summary

The licenses apply only to original contributions covered by the copyright notices below. Third-party library data, fonts, toolchains and runtime components retain their actual terms. No Hickok trademark rights, affiliation, manual redistribution rights or rights to acquired logos/images are granted.

## 1. File scope

| Files | License and attribution |
| --- | --- |
| Original hardware designs, BOMs and mechanical CAD/STLs in `hardware/` | Copyright 2026 David Shuman; CERN-OHL-W-2.0, except retained third-party library content |
| Original firmware C/H, CMake and Python tools/tests | Copyright 2026 David Shuman; MIT, except generated DejaVu font data |
| Documentation, SVG diagrams and generated HTML/PDF presentation | Copyright 2026 David Shuman; CC BY 4.0; component/library content retains its own terms |
| Local `.kicad_sym` / `.pretty` library collections and stock-derived embedded symbols/footprints | KiCad library contributors, CC BY-SA 4.0 with the KiCad design exception; original adaptations/custom library additions: Copyright 2026 David Shuman, under that collection license |
| `third_party/DejaVuSansMono-Bold.ttf`, generated `firmware/main/font_data.h` | DejaVu/Bitstream font terms; see `third_party/LICENSE_DEJAVU`; no Consolas font data is distributed |

The exact texts are in `LICENSES/`. For original hardware, the source location is [this public repository](https://github.com/shupac800/hickok-cyd). Modification notices: the public release changes revision identifiers, Line Adj annotations, two schematic note positions and an electrically equivalent U15 pin-name drawing, removes unredistributed 3D attachments, and substitutes licensed font/original geometric saver assets. These publication edits were assisted by GPT-6 (AI). Circuit pin connectivity and PCB placement/routing remain unchanged; see validation.

## 2. Dependencies

The firmware compiles against ESP-IDF v6.0.2 (Xtensa GCC 15.2.0), using its ESP32 drivers, FreeRTOS, NVS, display SPI/GPIO support and optional Wi-Fi/LwIP stack. ESP-IDF original code uses Apache-2.0; included third-party components and binary radio libraries have their own notices and licenses in the official dependency tree. They are not vendored or relicensed here. No firmware binary is distributed, so this release is not a redistribution of the linked runtime or radio binary. Anyone distributing a linked image must audit and satisfy every included component's actual license and notices, rather than applying this repository's MIT notice to the whole image.

The optional telemetry host tool uses pyserial 3.5 (BSD-3-Clause). Font rendering uses Pillow 11.2.1 (HPND and bundled-code notices). HTML generation uses Python-Markdown 3.10.2 (BSD-3-Clause). The optional publication audit uses PyMuPDF 1.27.2 (AGPL-3.0 or a separate commercial license); it is not a firmware dependency and is not vendored. Those packages are tools/dependencies, not copied package distributions. Generated documentation uses inline CSS and ordinary local SVG. Documents containing formal mathematics load MathJax 4 from its CDN; their prose and raw TeX remain readable offline.

KiCad 10.0.8 was used to round-trip and check native design files. Its stock symbol/footprint data is attributed to the KiCad library community, and the library license and complete CC BY-SA 4.0 text are supplied. Standalone local collections keep those terms; the [official design exception](https://www.kicad.org/libraries/license/) permits an independent license for the resulting circuit design. No vendor STEP model is redistributed. OpenSCAD sources and included mechanical meshes originate in this project's original prototype CAD; no slicer jobs or acquired mechanical models are included.

## 3. Withheld material

The public tree excludes the private repository/history and provenance map, credentials/NVS, private endpoints and logs, device identities, serial numbers, prototype photos without checked publication provenance, third-party manuals and logos, original logo screensaver art, Consolas-derived font rasterization, vendor 3D files, archived variants, fabrication archives, placement/order packages and flashable images. The unresolved current-board PCB layout is also withheld. A complete source-to-public provenance map is kept privately outside this repository.

Official license sources: [CERN Open Hardware Licence](https://cern-ohl.web.cern.ch/), [MIT](https://opensource.org/license/mit), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and [KiCad libraries](https://www.kicad.org/libraries/license/). Full standard license texts were obtained from SPDX's license-list-data distribution, with the KiCad exception from its official library repository. Trademarks and third-party works remain with their respective holders.
