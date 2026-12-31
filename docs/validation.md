# Source release validation

## Checks performed and limits of the evidence

**Release:** v0.1.0-experimental · December 31, 2026<br>
**Hardware access:** None; no serial device opened, no flashing, no live telemetry interrupted.

## Executive summary

Both supported ESP32 profiles compile with ESP-IDF v6.0.2, with Wi-Fi enabled and disabled. Host tests pass. Native circuit connectivity is preserved after revision/Line Adj naming and schematic presentation edits. Rev B remains unbuilt and electrically unqualified. The unresolved through-hole current-board PCB is withheld.

## 1. Firmware checks

| Build | Result | Application bytes | Hardware tested / distributed |
| --- | --- | ---: | --- |
| rev-a | PASS | 296176 | No / no |
| rev-a-wifi | PASS | 913248 | No / no |
| rev-b | PASS | 298832 | No / no |
| rev-b-wifi | PASS | 916064 | No / no |

Image hashes and sizes are recorded in [the build manifest](validation-builds.json) for local evidence; the binaries themselves are not included. Public revision identifiers, Line Adj UI text, font and saver differ from the running prototype. These exact public images have not been device tested.

The 12 host-suite entry point passed, covering waveform integration, grid/filament processing, range decisions, button epochs/captures, effective Gm and calibration persistence/diagnostics. The integrated Gm suite also passed with explicit `POD_REV_B=1` and `POD_INTEGRATED=1`; the final Line Adj calibration UI/message cases were rerun and passed. The standalone `tests/cyd_link_test.py` parser/protocol fixture passed without opening a network or serial connection. Hardware-profile selection is explicit; no supported voltage-only Rev A or superseded integrated build exists.

Host compiler: GCC with C11, `-Wall -Wextra -Werror`. Embedded compiler: Xtensa GCC 15.2.0. ESP-IDF: v6.0.2. Python: 3.13. Native tools: KiCad CLI 10.0.8. Windows compiler execution required an unsandboxed process because the sandbox caused a system-DLL relocation error; short temporary build paths avoided a native Windows path-length limit. These were tool-environment issues, not hardware tests.

## 2. Native design checks

| Design | Final ERC | DRC findings | Unconnected | Schematic/PCB parity |
| --- | ---: | ---: | ---: | ---: |
| Original Rev A historical source | 3 | 0 | 0 | 0 |
| Rev B | 0 | 0 | 0 | 0 |
| Passive Line Adj fallback | 0 | 0 | 0 | 0 |
| SwitchSense installed-layout source | 0 | 26 | 0 | 0 |
| Current-board baseline; PCB WITHHELD | 0 | 23 | 20 | 2 |

The original Rev A retains three existing local/global power-label warnings. SwitchSense retains 26 isolated-copper notices for the hand-etch adhesion fills; no new connectivity/parity finding was introduced. The through-hole current-board source baseline has 23 DRC findings (hole/edge clearance, a dangling track and footprint-library differences), 20 unconnected items and two net conflicts. Its PCB is withheld; the schematic/BOM do not prove the source layout matches the installed assembly.

Exported netlists preserve every pin-net partition, component value and footprint after normalizing the named Line Adj/revision aliases. All four published PCB files preserve the complete parsed nontext structure, including pads/drills, placement, copper, tracks, vias, zones, board outlines and settings, after excluding text/title/model attachments and normalizing aliases. See [hardware results](validation-hardware.json) and [geometry comparison](validation-geometry.json). Native PDF schematics were regenerated from the public files with property popups/metadata omitted.

Rev B presentation review moved two notes and separated U15 power-pin names from its input +/- names using an attributed local native symbol variant and two short native wires. This is a schematic drawing change; netlist comparison proves the electrical connections are unchanged. Rev B junction audit passes with 857 native wires and 182 junctions. The idealized CAL/NORM static power-connectivity audit passes, with mixed-shunt states explicitly forbidden. Neither audit predicts leakage, dynamic switching, insulation or USB fault behavior.

Rev B remains on the source A2 landscape sheet, the smallest standard sheet containing the complete drawing at its present readable scale. Its title-block GPT-6 publication credit and revised notes were inspected in rendered previews. The original Rev A and SwitchSense drawings are historical source references, not newly redrafted drawings; inherited annotation crowding remains in those references. They are not a complete as-built installation recipe.

## 3. Publication audit

The new release uses a file allowlist and independent initial Git history. Every staged file was scanned before commit, including binary bytes, decompressed PDF streams, PDF metadata and attachment tables. The audit checks known credential formats, private keys, credential literals, personal paths, private network addresses and forbidden caches/manufacturing/firmware artifacts. It prints filenames/categories only, never matching secret text. A file hash/size inventory accompanies the release. Human review also checked dependency/source provenance, board hidden project files and BOM/harness content. Pattern scanning cannot prove the absence of every conceivable confidential or unlicensed string.

The licensed DejaVu font replaces the private Consolas glyph atlas; original geometric saver code replaces acquired logo art. Font source/notices and fixed-cell renderer are included. Markdown and HTML content/headings are generated together; formal Gm notation uses MathJax 4 with raw TeX available offline. The initial README layout was inspected in Chrome. Strict UTF-8 checks now pass for all paired documents and the renderer rejects common mojibake/control/replacement artifacts. The user stopped the final browser review with Escape, so the corrected on-screen text and MathJax typesetting were not reverified; source/HTML content, balanced math delimiters, native PDF previews and relative links were checked separately.

No private history, credentials/NVS, session logs, device identities, unchecked photos, third-party manuals/logos, vendor STEP models, Gerbers, fabrication archives, placement/order files or flashable images are included. Private provenance is retained outside the public repository. The original private checkout was checked again and retains only its pre-existing documentation edit.

## 4. What could not be verified

No first article, high-voltage connection, sensor phase/accuracy, creepage/clearance qualification, backfeed/fault test, mechanical fit, real display inspection, current-path coverage or multi-tube validation was performed. Rev A regulator identity/decoupling and final line-sensor wiring require confirmation. A successful build or DRC result does not close the [electrical qualification gates](qualification.md).
