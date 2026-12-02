<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# The parity harness

`parity.mjs` compares one U8G2GL screen with the legacy layout it replicates, for one
sample set at one or more times:

1. **Legacy:** layoutsim's Wasm engine (`tools/layoutsim/web/dist/layout_engine.js`,
   built first if missing), driven as `tools/layoutsim/test_wasm.js` drives it:
   `initEngine()`, `applyMockData(mock)`, `applyLayout(layout)`, then `renderFrame(ms)`
   on a fixed step from 0 to *t* (`--step`, default 16.67 ms, the cadence of layoutsim's
   page), because the legacy widgets advance only when they are called. The host clock is
   pinned to the set's `clock_time` + *ms*, in UTC.
2. **U8G2GL:** the **test-run harness** the designer's Run uses (`wasm/harness.cpp` in
   U8G2GL): the project's generated firmware code, unmodified, with its compiled `<bdf>`
   fonts and its widgets' C++, linked at -O3 and run headless in Node, with the sample set
   applied through the generated setters and collection facades, as an application
   applies data. It is used rather than the editor Wasm because it is the device's half,
   it compiles C++ widgets and the project's fonts in (the editor Wasm has fonts injected
   by the browser page), and it renders frames at chosen times. The CLI has no command for
   it, so the script imports the built CLI's own modules (`cli/dist/node/design/...`).
   It is given the same frame times as the legacy side.
3. Checks each compared frame's differing pixels against the screen's **expected-difference
   list**, `expected/<screen>.json` (below), and prints, per time, the raw differing count
   (legacy-only and U8G2GL-only), the count each expected entry accounts for, the
   **unexplained** count, and the verdict: **PARITY** when nothing is unexplained. The exit
   status is 2 when any compared frame is not at parity.
4. Writes `tmp/parity/<screen>__<set>__t<ms>-legacy.png`, `-u8g2gl.png` and `-diff.png` for
   every frame of a run of up to 20 times, and for any frame not at parity (diff: grey both
   lit, red/green unexplained legacy-only/U8G2GL-only, dim blue accounted for by an entry).

## Running it

From the repository root, with Emscripten **5.0.3** on PATH (the version the U8G2GL CLI
requires; layoutsim's own `tools/layoutsim/emsdk` is that version):

```bash
source tools/layoutsim/emsdk/emsdk_env.sh
export U8G2GL_ROOT=/path/to/U8G2GL      # a U8G2GL tree whose cli/ is built (npm ci && npm run build)
export U8G2_SRC=/path/to/u8g2           # only if $U8G2GL_ROOT/extern/u8g2 is not checked out
node uidesign/u8g2gl/tools/parity/parity.mjs --screen nr_default --set nationalRailBoard --t 0,5500,47400
```

**On this machine** the U8G2GL tree is the detached worktree `../U8G2GL-db1cli`, whose
`extern/u8g2` submodule is **empty**, so the U8G2 sources must be given explicitly, from
the main U8G2GL checkout (the same pinned commit, read only):

```bash
node uidesign/u8g2gl/tools/parity/parity.mjs --u8g2gl ../U8G2GL-db1cli --u8g2 ../U8G2GL/extern/u8g2 --t 0
```

| Option | Default | Meaning |
|---|---|---|
| `--screen` | `nr_default` | A screen from the table below |
| `--set` | the screen's | A sample set from the table below |
| `--t` | `0` | The compared time, or a comma-separated list of them, in ms. One run steps from 0 to the last |
| `--step` | `16.67` | The frame step from 0 to *t*, in ms |
| `--scale` | `1` | PNG pixels per panel pixel |
| `--u8g2gl` | `$U8G2GL_ROOT`, else `../U8G2GL-db1cli` | The U8G2GL tree |
| `--u8g2` | `$U8G2_SRC` | U8G2 sources at U8G2GL's pinned commit, when its submodule is empty; copied with the runtime sources into `tmp/parity/framework/` |
| `--project` | this project | A probe: another project directory (a copy with a probe screen) |
| `--layout` | the screen's | A probe: the legacy layout JSON to render; any `--screen` name is then allowed |
| `--mock` | the set's | A probe: the mock JSON layoutsim renders |

**Probes** compare a widget that no committed screen places yet (the train formation is
drawn only by SWR), or a board-code case layoutsim cannot reach (the no-services label):
a project copy in `tmp/` with one probe screen, against a legacy layout JSON in `tmp/` that
places the same widget, or makes visible what the board would. `docs/WO2-REPORT.md` lists
the probes WO2 ran and how they were built.

**Prerequisites of the legacy side.** Building layoutsim needs the firmware's PlatformIO
library copies of U8g2 2.36.18 and ArduinoJson 7.4.3 in `.pio/libdeps/esp32dev/`
(`pio pkg install -e esp32dev` fetches them) and `modules/displayManager/fonts/fonts.cpp`,
which the script generates with `scripts/build_fonts.py` when it is missing.

**Build output** goes to `tmp/parity/` (git-ignored): the U8G2GL build cache in `cache/`,
the staged framework in `framework/`, and the PNGs.

## Screens

| Screen | U8G2GL file | Legacy layout | Default set |
|---|---|---|---|
| `nr_default` | `screens/screen_nr_default.xml` | `modules/displayManager/boards/nationalRailBoard/layouts/layoutDefault.json` | `nationalRailBoard` |
| `nr_gadec` | `screens/screen_nr_gadec.xml` | `modules/displayManager/boards/nationalRailBoard/layouts/layoutGadec.json` | `nationalRailBoard` |
| `nr_replica` | `screens/screen_nr_replica.xml` | `modules/displayManager/boards/nationalRailBoard/layouts/layoutReplica.json` | `nationalRailBoard` |
| `nr_swr` | `screens/screen_nr_swr.xml` | `modules/displayManager/boards/nationalRailBoard/layouts/layoutSWR.json` | `nationalRailBoard` |
| `tfl_default` | `screens/screen_tfl_default.xml` | `modules/displayManager/boards/tflBoard/layouts/layoutDefault.json` | `tflBoard` |
| `bus_default` | `screens/screen_bus_default.xml` | `modules/displayManager/boards/busBoard/layouts/layoutDefault.json` | `busBoard` |
| `diagnostic` | `screens/screen_diagnostic.xml` | `modules/displayManager/boards/systemBoard/layouts/layoutDiagnostic.json` | none |

The four National Rail screens exist from WO3, TfL and Bus from WO4; Diagnostic comes in WO5.

**TfL and Bus rows.** The sets carry the boards' own columns (ordinal when on, line or route,
destination, expected), which differ from layoutsim's (an expected entry). To check the lists'
mechanics against layoutsim, convert a set with layoutsim's columns instead:
`convert-mock.mjs tools/layoutsim/mock_data/tflBoard.json --cells layoutsim --out <probe>/samples`. The other system screens (Splash, Loading, Message,
Sleeping, Wizard, Help, Firmware update) have **no layout JSON**: their boards draw in C++,
so layoutsim cannot render them, and WO5 compares them against firmware screenshots.

## Sample sets and their mock files

| Set (`samples/<set>.json`) | Mock file layoutsim renders |
|---|---|
| `nationalRailBoard` | `tools/layoutsim/mock_data/nationalRailBoard.json` |
| `man` | `tools/layoutsim/mock_data/man.json` |
| `tflBoard` | `tools/layoutsim/mock_data/tflBoard.json` |
| `busBoard` | `tools/layoutsim/mock_data/busBoard.json` |
| `nationalRailBoard-no-services` | `uidesign/u8g2gl/tools/samples/mock/nationalRailBoard-no-services.json` |
| `nationalRailBoard-disruption` | `uidesign/u8g2gl/tools/samples/mock/nationalRailBoard-disruption.json` |
| `nationalRailBoard-long-filters` | `uidesign/u8g2gl/tools/samples/mock/nationalRailBoard-long-filters.json` |
| `tflBoard-no-services` | `uidesign/u8g2gl/tools/samples/mock/tflBoard-no-services.json` |
| `busBoard-no-services` | `uidesign/u8g2gl/tools/samples/mock/busBoard-no-services.json` |

The sets are made by `../samples/convert-mock.mjs`. Rows a set holds for an element the
screen does not have yet are left out of the run and counted in the output.

## Expected differences

The owner's ruling is **match the firmware**: where layoutsim and the firmware disagree,
the firmware (its source in `modules/displayManager/`) is the reference. Each screen's
`expected/<screen>.json` lists every difference from layoutsim that the harness accepts:

| Field | Meaning |
|---|---|
| `id`, `what` | The difference |
| `cause` | `firmware`: layoutsim differs from the firmware, and U8G2GL matches the firmware. `harness`: a limit of U8G2GL's test-run harness, not a rendering difference |
| `firmware` | The firmware source line that justifies it |
| `sets`, `times` | Where it applies: `"*"`, a list of set names, or `[from, to]` ms |
| `region`, `kind` | The `[x, y, w, h]` it may cover, and whether its pixels are `legacy-only`, `u8g2gl-only` or `either` |

A differing pixel is accounted for only by an entry that applies to the set and time, whose
region holds it and whose kind matches. Everything else is unexplained.

## What the reference cannot show

layoutsim renders a layout's widgets with mock data; it does not run the board code. So
it never shows what a board decides: the no-services label (the NR, TfL and Bus boards
show it when there are no services, layoutsim keeps it hidden), the row-0 via toggle, the
platform the NR board writes, or the fallback system screens. It also draws a layout's
primitives **before** its widgets, where the generated firmware layout draws them after,
and it draws a `text` primitive at its x and y without the alignment the firmware applies.
A difference that comes from one of these is listed as the reference's, not U8G2GL's.
