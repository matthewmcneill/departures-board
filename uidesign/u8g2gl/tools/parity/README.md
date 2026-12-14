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
   It is given the same frame times as the legacy side. Since U8G2GL 0.31.0 it advances a
   time subject from the set's value by whole elapsed seconds (`clock_time` + floor(*ms* /
   1000)), the same rule as the legacy side's pinned host clock, so the clocks are compared at
   every time. Before that the harness had no wall clock (gap 3) and the clocks needed
   harness-cause entries after 1 s or 60 s, backed by a `clock-digits` probe; DB-1 WO7
   removed both.
3. Checks each compared frame's differing pixels against the screen's **expected-difference
   list**, `expected/<screen>.json` (below), and prints, per time, the raw differing count
   (legacy-only and U8G2GL-only), the count each expected entry accounts for, the
   **unexplained** count, and the verdict: **PARITY** when nothing is unexplained. The exit
   status is 2 when any compared frame is not at parity.
4. Writes `tmp/parity/<screen>__<set>__t<ms>-legacy.png`, `-u8g2gl.png` and `-diff.png` for
   every frame of a run of up to 20 times, and for any frame not at parity (diff: grey both
   lit, red/green unexplained legacy-only/U8G2GL-only, dim blue accounted for by an entry).

## Running it

From the repository root, with **U8G2GL's managed Emscripten**: U8G2GL's
`scripts/with-toolchain.mjs` runs a command in the environment of the toolchain its CLI selects
(its own managed install), so nothing is sourced by hand and no other project's emsdk is used.
`--u8g2gl` is required in every mode and has no default: a U8G2GL tree whose CLI is built
(`npm ci && npm run build` in its `cli/`). Without it the script exits and says what to pass:

```bash
node ../U8G2GL-db2wo6/scripts/with-toolchain.mjs \
    node uidesign/u8g2gl/tools/parity/parity.mjs --u8g2gl ../U8G2GL-db2wo6 \
    --screen nr_default --set nationalRailBoard --t 0,5500,47400
```

**The project needs U8G2GL runtime 0.25.0 and CLI 0.40.0 or later** since DB-2 WO6b: the
service list moves only its row slots and relies on a container carrying its contents (A13), and
the expected entries record the label measuring text as drawn (A14). Give `--u8g2` (or
`$U8G2_SRC`) only when the tree's `extern/u8g2` submodule is empty: U8G2 sources at U8G2GL's
pinned commit, read only.

| Option | Default | Meaning |
|---|---|---|
| `--screen` | `nr_default` | A screen from the table below |
| `--set` | the screen's | A sample set from the table below |
| `--t` | `0` | The compared time, or a comma-separated list of them, in ms. One run steps from 0 to the last |
| `--step` | `16.67` | The frame step from 0 to *t*, in ms |
| `--scale` | `1` | PNG pixels per panel pixel |
| `--u8g2gl` | none: required | The U8G2GL tree (its built CLI and runtime sources) |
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

## Everything at once: `--all`

```bash
node ../U8G2GL-db2wo6/scripts/with-toolchain.mjs \
    node uidesign/u8g2gl/tools/parity/parity.mjs --all --u8g2gl ../U8G2GL-db2wo6
```

runs every screen with each of its own board's sets (the departures screens over 0–59 s,
their page turns and WO2's animation times; the system screens over 0–59 s and every 50 ms
of the first second; a windowed set over its window), then every probe, and prints one line
each and a total. The exit status is 2 if anything is not at parity. `docs/REPLICATION.md`
records a run and its duration.

## Time windows (`windows.json`)

A set may be valid only at some times: `sleeping-bounced` is the sleep clock after its first
bounce at 60 s, and `sleeping` the clock before it. `windows.json` gives such a set's window
(`from`, `to` in ms, inclusive, and `why`). A compared time outside the window is **skipped**:
the harness prints how many and the reason, and never judges or reports it as a mismatch. A
run whose every time is outside the window compares nothing and says so.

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
| `splash` | `screens/screen_splash.xml` | firmware reference: `splashBoard.cpp` | `splash` |
| `loading` | `screens/screen_loading.xml` | firmware reference: `loadingBoard.cpp` | `loading` |
| `message` | `screens/screen_message.xml` | firmware reference: `messageBoard.cpp` | `message-comms-error` |
| `sleeping` | `screens/screen_sleeping.xml` | firmware reference: `sleepingBoard.cpp` | `sleeping` |
| `wizard` | `screens/screen_wizard.xml` | firmware reference: `wizardBoard.cpp` | `wizard` |
| `help` | `screens/screen_help.xml` | firmware reference: `helpBoard.cpp` | `help` |
| `firmware_update` | `screens/screen_firmware_update.xml` | firmware reference: `firmwareUpdateBoard.cpp` | `firmware-update-warning` |

**TfL and Bus rows.** The sets carry the boards' own columns (ordinal when on, line or route,
destination, expected), which differ from layoutsim's (an expected entry). To check the lists'
mechanics against layoutsim, convert a set with layoutsim's columns instead:
`convert-mock.mjs tools/layoutsim/mock_data/tflBoard.json --cells layoutsim --out <probe>/samples`
(the `tfl-mech` and `bus-mech` probes do this).

## The firmware reference (`firmware-ref/`)

The system boards other than Diagnostic have **no layout JSON**: their boards draw in C++,
so layoutsim cannot render them. `firmware-ref/build.mjs` compiles their own code instead:
`modules/displayManager/boards/systemBoard/{splash,loading,message,sleeping,wizard,help,
firmwareUpdate}Board.cpp`, **unmodified**, with the widgets they draw with
(`drawingPrimitives`, `progressBarWidget`, `imageWidget`), `fonts.cpp` and U8g2, into
`tools/layoutsim/build/firmware-ref/ref_engine.js` (git-ignored; rebuilt when an input is
newer). `firmware-ref/src/ref_main.cpp` drives a board as the firmware does
(`DisplayManager::begin()`'s display settings, `BoardFactory`'s construction, the
`getSystemBoard()` initialisation, `onActivate()`, then `tick()` and a full `render()` a
frame). The stubs in `firmware-ref/stubs/` stand in for what the boards reach outside
drawing:

| Stub | Returns | Why |
|---|---|---|
| `Arduino.h` | `millis()`: the frame time in ms. `random(n)`: `2n/3` (13 and 6 for the bounce). `String` and the Arduino macros as layoutsim's | The boards time animations from `millis()`; a fixed `random()` makes the sleep clock's bounce reproducible |
| `appContext.hpp` | `getTimeManager()`: the reference clock. `getWifiManager().getSSID()`, `getBuildTime()`: the set's state. `getDisplayManager()`: aborts | The only calls the boards make; the display manager is reached only to power the panel off, which the reference never configures |
| `timeManager.hpp` | the set's epoch + the frame time, in UTC | The set's `clock_time` is the local time the firmware would show |
| `WiFi.h` | `IPAddress`; `WiFi` connected at -50 dBm | The wizard stores an `IPAddress` |
| `logger.hpp` | no-op macros | Logging draws nothing |
| `otaUpdater.hpp` | `FwUpdateState` only (copied from `lib/otaUpdater`) | The updater needs TLS and LittleFS, which draw nothing |

`DisplayManager::setPowerSave()` is defined in `ref_main.cpp` (it aborts), because the real
`displayManager.hpp`, which the sleeping board includes, declares it. Each system set's
board inputs are in `../samples/system/states.json`, written with the set by
`../samples/system-sets.mjs`.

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
| `splash`, `splash-notice`, `loading`, `message-comms-error`, `message-auth-error`, `sleeping`, `sleeping-bounced`, `wizard`, `wizard-no-ip`, `help`, `firmware-update-warning`, `firmware-update-downloading`, `firmware-update-failed`, `firmware-update-success` | none: the firmware reference, with `../samples/system/states.json` |

The departures sets are made by `../samples/convert-mock.mjs`, the system sets by
`../samples/system-sets.mjs`. A set fits the screens its rows name; the system sets, which
have no rows, name theirs in `"screens"` (gap 13, fixed in U8G2GL 0.31.0). The designer lists
a screen's own sets first, and Run checks each screen with its initial values and with each of
its own sets (51 cases at DB-1 WO7; by the same rule 52 since DB-2 WO6b added `firmware-update-success`). `--all` checks each screen with its own board's sets. Rows a set holds for an element the
screen does not have yet are left out of the run and counted in the output.

## Expected differences

The owner's ruling is **match the firmware**: where layoutsim and the firmware disagree,
the firmware (its source in `modules/displayManager/`) is the reference. Each screen's
`expected/<screen>.json` lists every difference from layoutsim that the harness accepts:

| Field | Meaning |
|---|---|
| `id`, `what` | The difference |
| `cause` | `firmware`: layoutsim differs from the firmware, and U8G2GL matches the firmware. `harness`: a limit of U8G2GL's test-run harness, not a rendering difference (none remain since the clock entries went in WO7) |
| `firmware` | The firmware source line that justifies it |
| `sets`, `times` | Where it applies: `"*"`, a list of set names, or `[from, to]` ms |
| `region`, `kind` | The `[x, y, w, h]` it may cover, and whether its pixels are `legacy-only`, `u8g2gl-only` or `either` |
| `probe` | The committed probe that shows the region is otherwise identical (below) |

A differing pixel is accounted for only by an entry that applies to the set and time, whose
region holds it and whose kind matches, **and whose probe is at parity**. Everything else is
unexplained. Each probe's verdict is cached in `tmp/parity/probes/<name>/result.json`, keyed
by the probe's definition, every file in the project and the `--u8g2gl` tree, and re-run when
anything changed; an entry whose probe fails (or cannot run) is reported `REFUSED` and its
pixels count as unexplained.

The U8G2GL tree's part of the key is its commit (`git rev-parse HEAD`) with its uncommitted
changes (`git diff HEAD`) and untracked files under `src/`, `include/`, `cli/src/` and `wasm/`;
a tree that is not a git checkout of its own has those directories' files hashed instead. So a
runtime change, committed or not, re-runs the probes rather than reusing a verdict made with
another runtime. `parity-cache.test.mjs` checks it on a scratch tree in
`tmp/parity/cache-test/` (git and no Emscripten needed):

```bash
node --test uidesign/u8g2gl/tools/parity/parity-cache.test.mjs
```

## Probes (`probes/<name>.json`)

A probe is a committed harness case that backs a broad expected entry by removing the
difference the entry describes and showing everything else is at parity. A definition gives:

| Field | Meaning |
|---|---|
| `project.edits` | String replacements in a copy of the project (a screen, a widget) |
| `project.files` | Extra files (a probe screen) |
| `project.convert` | Sets converted with `convert-mock.mjs` (for example `--cells layoutsim`) |
| `project.setEdits` | Values or rows merged into a set; `"@rows:<screen>:<element>"` copies an element's rows |
| `runs` | Each: `screen`, `set`, `times` (`"0-59000/1000,500"`), and an optional `layout` or `mock`: a path, or `{ from, widgets, keepWidgets, geometry, keepPrimitives, prependMessages }` to edit a copy |
| `expected` | The probe's own short expected list (it may not name probes) |

`--probe <name>` runs one and `--probes` runs all; each must be at parity.

## What the reference cannot show

layoutsim renders a layout's widgets with mock data; it does not run the board code. So
it never shows what a board decides: the no-services label (the NR, TfL and Bus boards
show it when there are no services, layoutsim keeps it hidden), the row-0 via toggle, the
platform the NR board writes, or the fallback system screens. It also draws a layout's
primitives **before** its widgets, where the generated firmware layout draws them after,
and it draws a `text` primitive at its x and y without the alignment the firmware applies.
A difference that comes from one of these is listed as the reference's, not U8G2GL's.
