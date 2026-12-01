<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# DB-1 WO1 completion report

**Branch:** `u8g2gl-db1/wo1-project` in `departures-board-db1`, from `myfork/main` @ `0d212df`.
Not pushed. **U8G2GL used:** CLI 0.29.0 built in the detached worktree `U8G2GL-db1cli` @
`566a126` (`npm ci && npm run build` in `cli/`; the designer was not needed). Nothing was
committed or branched there.

## Commits

| Commit | What |
|---|---|
| `ca72e9d` | The project: `u8g2gl.xml`, `globals.xml` (subjects and the 12 fonts), `fonts/` (copies of the BDFs, with a refresh note), `screens/screen_nr_default.xml`, `generated/` |
| `9c6cdb4` | `samples/` (six sets) and `tools/samples/convert-mock.mjs` with the two derived mock files |
| `2a7c2a7` | `tools/parity/parity.mjs` and its `README.md` (the screen and set tables) |
| `63581e1` | `docs/INVENTORY.md` |
| this one | `docs/WO1-REPORT.md` |

## Provenance check

`WORKORDERS-DB-1.md` (U8G2GL branch `u8g2gl-e4b/wo1-saved-frames`, commit `ccf6649`, read in
`U8G2GL-e4`, read-only) names its parent project, `db-1-departures-replica`. That
project's `PROJECT.md` status log, in the same commit, records the owner's own words,
**"Approve as recommended"**, on 2026-12-01, as does `PLAN-E-4b.md`'s status log (D1a, D2a,
D3a). Consistent, so WO1 went ahead.

## The checks

**`u8g2gl validate uidesign/u8g2gl`**

```
Geometry checked against target 'ssd1322' (U8G2_SSD1322_NHD_256X64_F_4W_HW_SPI, 256x64); ...
Validation passed: 0 errors, 0 warnings.
```

**`u8g2gl generate uidesign/u8g2gl`**: 8 firmware files, 0 errors, 0 warnings; a re-run
reports every file `unchanged`, and `generate --check` exits 0. Budget: 12 compiled BDF
fonts 4979 bytes of flash; 25 string subjects 3140 bytes of RAM; framebuffer 2048 bytes;
2 objects (`clock`, `no_data`) and 2 draw-call lines on `nr_default`.

**Fonts:** each compiled `<bdf>` array is **byte-identical** to the legacy `fonts.cpp`
array for the same font, apart from the trailing NUL U8G2GL keeps and the legacy script
drops (checked for all 12).

**The harness**, `screen_nr_default` against `nationalRailBoard` at t = 0:

```
screen nr_default | set nationalRailBoard | t=0 ms | 1 frame(s) at 16.67 ms | clock 2026-04-03T19:37:00.000Z
U8G2GL harness: built, Emscripten 5.0.3 (path)
left out of the sets (not in the project yet): 16, e.g. man: rows["screens/screen_nr_default.xml"].row0; ...
lit pixels: legacy 2700, U8G2GL 626
differing pixels: 2074 (legacy only 2074, U8G2GL only 0)
```

**Differing pixels: 2074**, all of them legacy-only: everything the skeleton draws (the two
rules and the clock, 626 pixels) matches layoutsim pixel for pixel, and the difference is
exactly the WO2 widgets not yet present: the location and filters, the weather and wifi
icons, row 0, the paged services and the message pool. Also run: t = 750, 1250 and 6500
(clock colon blink) give 2074, 2074 and 2058, still with **0 U8G2GL-only pixels**;
t = 61000 gives 7 U8G2GL-only pixels (the clock's minute, gap 3 below); the
`nationalRailBoard-no-services` set at t = 0 gives 1127, 211 of them U8G2GL-only: the
"No services found." label, which layoutsim never shows (gap 5).

## `<bdf>` read the fonts? No: copied

`<bdf src>` reads only files inside the project. `../../modules/displayManager/fonts/source/…`
is skipped by the loader (`readAssets()`, `cli/src/node/load-project.ts`) and `generate`
refuses each font. The 12 BDFs are copied into `uidesign/u8g2gl/fonts/`; the originals
stay the source of truth, and `fonts/README.md` gives the refresh and staleness-check
commands. Each `range` is the font's whole glyph set, which is what the legacy build
compiles.

## How the harness renders each side

- **Legacy:** layoutsim built in place (`build_wasm.py`, Emscripten 5.0.3 from the main
  checkout's `tools/layoutsim/emsdk`, sourced read-only). Its build needs U8g2 2.36.18 and
  ArduinoJson 7.4.3 under `.pio/libdeps/esp32dev/`, which this worktree did not have.
  Rather than download them, I **copied them from a sibling checkout's PlatformIO cache**
  (`departures-board-v3/.pio/libdeps/esp32dev/`, exactly the versions `platformio.ini`
  pins) into this worktree's git-ignored `.pio/`. `fonts.cpp` was generated with
  `scripts/build_fonts.py`; it also rewrites the `.bdf` files from their `.txt` dumps, and
  I checked first that the rewrite is byte-identical, so the tree stays clean.
- **U8G2GL:** the **test-run harness** (`wasm/harness.cpp`), not the editor Wasm: it is the
  firmware half (the generated code unmodified, the `<bdf>` fonts compiled in, the C++
  widgets compiled), it applies a set through the generated setters and collection facades
  as an application would, and it renders frames at chosen times, headless. The CLI has no
  command for it, so `parity.mjs` imports the built CLI's modules
  (`prepareBuild`, `readSampleStage`, `buildTestRunHarness`, `loadHarness`). `U8G2GL-db1cli`'s
  `extern/u8g2` submodule is empty, so the harness stages the runtime sources plus U8G2
  from `U8G2GL/extern/u8g2` (the pinned commit `d66b49af`, 2.36.18, read-only) into
  `tmp/parity/framework/`. Both sides get the same frame times (16.67 ms steps, layoutsim's
  page cadence) and the same clock (the set's `clock_time`, UTC).

## Gaps

| # | Gap | Blocks | What I did | Kind |
|---|---|---|---|---|
| 1 | `<bdf src>` cannot name a file outside the project | the fonts' single source of truth | copied the 12 BDFs into `fonts/` with a refresh note | Schema/CLI policy (owner): an allowed asset root, or a documented copy step |
| 2 | `validate` passes a `<bdf src>` outside the project (0 errors) that `generate` then refuses (12 errors) | — | none needed after the copy | CLI change: validate should report what generate refuses |
| 3 | The test-run harness has no wall clock: a `time` subject stays at its set's value, so a clock never advances during a run | the clock on every screen after the first minute; **every seconds clock (Gadec, Replica, SWR) after 1 s**, i.e. WO3's animation checks of those clocks | none; noted for WO3 | CLI change: the harness could drive `u8g2gl_wall_clock` from the run's own time |
| 4 | No CLI command runs the test-run harness or renders a screen at a time outside the designer | the parity harness | imported the CLI's internal `dist/` modules, which may move between versions | CLI change: a `u8g2gl run`/`render` command with `--set` and `--times` |
| 5 | The reference (layoutsim) does not run board code | no-services label, row 0's via toggle, the SWR platform the board writes, the system screens | listed as the reference's differences in `tools/parity/README.md` and `INVENTORY.md`; WO5 needs firmware screenshots | not U8G2GL: parity for these needs a different reference |
| 6 | layoutsim and the firmware disagree: primitives before or after widgets; SWR's "Plat" centred (firmware) or at 5,6 (layoutsim); Diagnostic's corner boxes filled (firmware) or framed (layoutsim); TfL/Bus columns filled as ordinal/time/destination/platform (layoutsim) or ordinal/line/destination/expected (board) | NR SWR, Diagnostic, TfL, Bus parity | documented; the D3a bar "the same pixels as layoutsim" will reproduce layoutsim's version unless the owner says otherwise | decision for the PA/owner per case |
| 7 | Row 0 versus the paged rows is split by the widgets' skip/max over one shared list | `wd_service_list` on every departures screen | the sample sets give `row0` the first service and `services` the rest (what each legacy widget shows) | C++ in a widget (`skip_rows`/`max_rows` props) or application code: WO2's call |
| 8 | Behaviour that is board code (via toggle, interleaved message choice, the platform "A" fallback, the no-data text, error and help screens, the sleeping clock's jump, the firmware-update state machine) | various | subjects for each in `globals.xml`; the no-data label is bound with `bind_flag_if_eq` in the skeleton | application code, as `INVENTORY.md` "Where the board logic goes" says |
| 9 | The clock's date line ("%d %b %Y") on Sleeping | Sleeping | a `sleep_date_text` string subject | application code (or a clock `format`, an owner schema decision) |

No step needed a schema change, and nothing blocked WO1.

## What would change the later WOs' shape

- **Clock parity (WO3).** Beyond gap 3, the legacy clock and `u8g2gl_clock` differ in
  three places that will show on the seconds layouts: right alignment (legacy −1 px, SWR is
  right-aligned), vertical centring when the box is shorter than the font, and where the
  seconds sit (legacy aligns the bottoms of the two fonts, U8G2GL their ascents). The
  label's right alignment is also 1 px different. These are U8G2GL built-ins, so matching
  them is a U8G2GL change or a kept difference, not DB-1 work.
- **Legacy timing is call-rate dependent.** The scrolling text, filters marquee and
  formation marquee advance one pixel per call once their deadline passes, so their real
  speed depends on the caller's loop (at layoutsim's 16.67 ms step the text scrolls a pixel
  every 50 ms, not 40). WO2/WO3's animation checks should fix the step and say so.
- **Legacy quirks to decide on, not copy blindly:** the formation's facility icon never
  cycles (`currentTickMs` is never set); its marquee test (`tick`) and drawing (`render`)
  use different coach widths; Gadec's clock alignment is uninitialised; Message's fourth
  line is below the panel; layoutsim truncates mock strings to 127 bytes (the first
  service's calling points included) where the firmware's buffer is 512.
- **Sample sets** hold rows for `row0`, `services`, `messages` and `formation` on each
  board's screens that exist. WO2's elements should use those names (or the converter
  changes). Rows go only to screens present when the converter runs: re-run it after WO3
  and WO4 add screens. Until WO2, the designer reports those rows as unknown elements.
- **Element names in the skeleton** (`clock`, `header_sep`, `no_data`, `footer_sep`) and the
  WO2 places marked as comments in `screen_nr_default.xml`.
- `generated/` is committed, as U8G2GL projects commit theirs; each WO regenerates it.
