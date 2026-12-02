<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# DB-1 WO2 completion report

**Branch:** `u8g2gl-db1/wo2-widgets` in `departures-board-db1`, cut from `c7e0306`. Not pushed.
**U8G2GL:** CLI 0.29.0 in `U8G2GL-db1cli` (on `u8g2gl-db1/pa-records` @ `b733fb6`; nothing was
committed, branched or checked out there; I ran `npm ci` and the build in its `designer/`).

**Result:** National Rail Default is at **pixel parity with the firmware** across every set and
every animation checked. At t = 0 it has **0 differing pixels** with `nationalRailBoard`. Over 805
compared frames of the screen across five sets, plus 124 probe frames, every frame is at PARITY. The only differences are two expected entries: the
no-services label, which the firmware shows and layoutsim does not, and the clock after its first
minute, which is a limit of the test-run harness. Designer Run reports **✓ parity · 8 cases**.

## Commits

| Commit | What |
|---|---|
| `74c7581` | The six widgets, the shared legacy drawing port (`widgets/db_legacy/`), and `screen_nr_default.xml` complete; `generated/` regenerated |
| `8b0f99e` | The converter and sample sets: a `pool` field on messages, formation rows only on the SWR screen, wifi/weather defaults, and a new `nationalRailBoard-long-filters` set |
| `97e9015` | Harness: several times per run, the expected-difference list and verdicts, probes (`--project`, `--layout`, `--mock`), README (including `--u8g2`) |
| `669586c` | `uidesign/u8g2gl/.gitignore` for the design server's session lock |
| this one | `docs/WO2-REPORT.md` |

## Provenance check

`WORKORDER-DB-1-WO2.md` (U8G2GL `u8g2gl-db1/pa-records` @ `b733fb6`, read in
`U8G2GL-db1cli`) names its parent project, `db-1-departures-replica`. That project's `PROJECT.md`
status log records the owner's own words. **"Approve as recommended"** is recorded on line 36 and
in the status header. **"Match the firmware"** is recorded on line 38 as the ruling on the
reference. Consistent, so WO2 went ahead.

## The widgets

Each widget is in `uidesign/u8g2gl/widgets/<name>/`: a manifest (`<api>` with props, defaults and
help), a `.hpp` and a `.cpp`. Each one is ported line for line from its legacy widget. They all
draw through `widgets/db_legacy/db_legacy_draw.hpp`, a header-only port of
`drawingPrimitives.cpp`'s `drawText()`, `blankArea()` and `U8g2StateSaver`. That header also
applies the firmware's text conventions: transparent glyphs (`displayManager.cpp:99`) and U8G2's
default "text" font reference height, which U8G2GL's render guard replaces with "all".

**All six are C++.** No composite was enough, for the reasons in the table.

| Widget | Replaces | Props / data / bindings | Why C++ rather than a `<view>` composite |
|---|---|---|---|
| `wd_service_list` | serviceListWidget | `font`, `max_rows`, `max_cols`, `max_cell_chars`, `row_pitch` (13), `scroll_dwell_ms` (5000), `scroll_duration_ms` (1000); `<column width align>`; `<data rows>`, field `cells` × `max_cols` | A variable row count and a paging state machine (dwell, row scroll, reset sweep) |
| `wd_message_pool` | scrollingMessagePoolWidget + scrollingTextWidget | `font`, `max_messages` (20), `max_message_chars` (255), `interleaved`, `initial_delay_ms` (3000), `scroll_step_ms` (40), `static_dwell_ms` (2000); `<data messages>` with fields `pool` and `text`; `bind_interleaved` | A carousel over the pools with an interleaved message, and a marquee whose length is measured at run time. `u8g2gl_label long_mode="scroll"` scrolls one text, but cannot change message on finishing |
| `wd_location_filters` | locationAndFiltersWidget | `font`, `location`, `filters`, `max_location_pct` (60), `initial_delay_ms`, `scroll_step_ms`; `bind_location`, `bind_filters` | The split between name and filters depends on the name's measured width at run time. Two labels in a `<view>` have fixed geometry |
| `wd_weather` | weatherWidget | `font`, `available`, `condition_id`, `is_night`; three binds | Mapping a condition id to a glyph is a code table (`WeatherStatus::getIconChar()`). A `u8g2gl_glyph` could only show a glyph the application had already chosen |
| `wd_wifi_status` | wifiStatusWidget | `font`, `connected`, `rssi`, `blink_after_ms` (30000), `blink_period_ms` (1000); two binds | A timed state machine: steady for 30 s after disconnecting, then blinking |
| `wd_train_formation` | trainFormationWidget | `font` (numbers), `icon_font`, `max_coaches` (12), `interval_ms` (3000), `marquee_step_ms` (50); `<data coaches>` with `number`, `class_type`, `wheelchair`, `bike`, `loading_pct` | A variable coach count, a mode machine and pixel arithmetic (design_spec §6.5's own line) |
| `wd_system_message` | systemMessageWidget | **not built** | No board uses systemMessageWidget (INVENTORY.md). The message boards draw with `drawText()` directly, so WO5 can use labels |

**Timing on U8G2GL's frame-gate deadlines.** Each `tick(now)` runs the legacy timing logic on
the frame's time and returns the time until its next change:
- the paging returns 0 while scrolling and the rest of the dwell while holding;
- the marquees return the next step's due time;
- the formation returns the time to its next mode change or marquee step.

The firmware advances one step per call once a step is due. The ported widgets do the same, and
`ui_handler()` ticks every widget on every call, so with the same frame times the two agree frame
for frame.

## Row 0: the application splits the rows

There are two `wd_service_list` instances on the screen. `row0` has `max_rows="1"` and holds the
first service. `services` has `max_rows="15"` and holds the rest. The application (the NR
board's `populateServices()`) fills each one through its facade. The widget does **not** take the
legacy `skipRows`/`maxRows`. The reasons:

- **Capacity is per instance in U8G2GL.** Feeding the full list to a 1-row instance would
  overflow its capacity. Every sample set would then carry rows the designer reports as
  `U8G2GL_SAMPLE_CAPACITY` and drops.
- **The sample sets were already split this way.** They fill both instances unchanged.
- **The application change is one line.** `populateServices()` already loops over the services
  once; it fills `row0` with service 0 and `services` with the rest.

**The cost:** the split, which was in the layout JSON (`skipRows: 1`, `maxRows: 1`), is now in
application code. All six departures layouts use the same split (row 0 = first, list = the rest),
so the application needs one rule for all of them.

**The other half of row 0's board behaviour is the via toggle**
(`NationalRailBoard::tick()`: every 4 s, row 0's destination becomes its "via" text). It is
application code too: it re-fills `row0`. No mock data has a "via", so it is not exercised.

## The checks

**`validate`:** "Validation passed: 0 errors, 0 warnings."

**`generate`:** 8 files. Run twice, every file is reported `unchanged`, `generate --check` exits
0, and the committed `generated/` is the regenerated output.

**Harness build:** 0 compiler warnings (`-Wall -Wextra -Wpedantic`) across the six widgets.
The designer's editor Wasm built them too, and showed no problems.

### Parity, per set and time

Every row below is the harness (`tools/parity/parity.mjs`) at layoutsim's 16.67 ms step, with the
expected list applied.

| Set | Compared times | Raw differing | Unexplained | Verdict |
|---|---|---|---|---|
| `nationalRailBoard` | t = 0 | 0 | 0 | PARITY (lit 2700 = 2700) |
| `nationalRailBoard` | 396 frames: every 50 ms over 0–1 s, 4.9–6.3 s, 10.9–12.3 s and 46.5–48.7 s; every 100 ms over 30–50 s; every 1 s to 120 s | 0 below 60 s; 26 from 60 s (clock minute) | 0 | PARITY at every frame |
| `nationalRailBoard-no-services` | 60 frames, 0–59 s | 211 at every frame (all U8G2GL-only: the label) | 0 | PARITY |
| `nationalRailBoard-disruption` | 60 frames, 0–59 s (t = 0: lit 2761 = 2761) | 0 | 0 | PARITY |
| `nationalRailBoard-long-filters` | 228 frames: every 50 ms over 0–1 s and 2.9–8 s, every 500 ms to 60 s | 0 | 0 | PARITY |
| `man` | 60 frames, 0–59 s | 0 | 0 | PARITY |

### Animation checks

Each event was confirmed in the frames as well as by the zero counts:

- **The service list.**
  - The first row scroll starts at 5017 ms. The legacy dwell starts at the first call after
    t = 0, because of its 0 sentinel, and U8G2GL matches it.
  - The scroll is mid-way at t = 5500 and the next page is in place at 6100.
  - The reset sweep is mid-sweep at t = 47400, bringing the first page back in from above, and
    finished by 48300.
- **The message pool.** The interleaved calling points scroll out and the first pool message
  ("A reduced train service…") is showing by t = 38000. The interleave, pool and double-interleave
  sequence carries on to 120 s at parity.
- **The location/filters marquee** (`nationalRailBoard-long-filters`). It holds for 3 s, then
  scrolls a pixel per step; t = 6000 shows the filters scrolled.
- **The formation's mode change.** No committed screen places the formation (only SWR does, in
  WO3), so I ran it as a probe at SWR's geometry:
  - Fitting at 224 px wide: modes number, loading, facilities, number at 0, 3.5, 6.5 and 9.5 s.
  - As a marquee at 150 px wide.
  - Each was compared every 500 ms to 30 s: **0 differing pixels in 61 frames each**.
- **Frame step against call cadence.** Every animation steps a pixel when it is due 40 or 50 ms
  after the last step. At the harness's 16.67 ms step, the message and filters marquees move a
  pixel every 50 ms and the formation marquee every 50 ms. U8G2GL reproduces this exactly,
  because both sides get the same frame times, so **no difference in these counts comes from
  cadence**.
  - On a device the cadence is the firmware loop's. U8G2GL's loop sleeps until the deadline
    `tick()` returns, so a 40 ms step comes due at 41 ms, about 24 px/s.
  - The legacy firmware's speed depends on how fast its `loop()` runs, which this harness
    cannot measure.

### Probes (`tmp/probes/`, built by a scratch script, not committed)

| Probe | Built as | Result |
|---|---|---|
| No-services label as the firmware shows it | `layoutDefault.json` with `noDataLabel` visible and the two lists hidden (`NationalRailBoard::render()`), against the no-services set | 0 differing pixels at 0 and 5 s (lit 1753 = 1753) |
| Formation, fitting | a project copy with one screen placing `wd_train_formation` at 32,32,224,17, against a layout with only `formationWidget` | 0 in 61 frames, 0–30 s |
| Formation, marquee | the same at 150 px wide | 0 in 61 frames, 0–30 s |

## The expected-difference list (`tools/parity/expected/nr_default.json`)

| Entry | Cause | Pixels | Firmware justification |
|---|---|---|---|
| `no-services-label` | firmware | 211 (U8G2GL-only, `nationalRailBoard-no-services`, every time) | `nationalRailBoard.cpp:338-342`, `NationalRailBoard::render()`: with no services, `noDataLabel.setText("No services found.")`, the lists hidden, `noDataLabel.setVisible(true)`. layoutsim runs no board code. The probe above shows the label's pixels match the firmware's |
| `clock-after-first-minute` | harness | 26 at 19:38 (clock box, from 60 s) | `clockWidget.cpp:116`: the legacy clock reads the host clock at every draw. U8G2GL's clock shows `clock_time`, which the application's `u8g2gl_wall_clock` advances. The test-run harness has no wall clock, so the subject stays at its sample value (WO1 gap 3). The digits for the same time match |

**The draw-order case met by WO2.** The firmware draws a layout's primitives after its widgets
(`tmp/layouts/nationalRailBoard/layoutDefault.cpp:98-107`); layoutsim draws them before. The
screen follows the firmware: the two rules are last in document order. On Default no widget
overlaps a rule, so this costs **0 pixels** and needs no entry.

## Legacy quirks matched

All of these are what the firmware does, so they are kept. Fixing any of them is the owner's
later decision.

| # | Quirk | Legacy source | What fixing it would change |
|---|---|---|---|
| 1 | The dwell timer's 0 sentinel: a dwell started at t = 0 restarts at the next call | `serviceListWidget.cpp:191` | The first page turn would come 1 frame (~17 ms) earlier |
| 2 | Row pitch fixed at 13 px for every font | `serviceListWidget.cpp:179, 267, 291` (kept as `row_pitch`, default 13) | Gadec/Replica's NatRailSmall9 list would get tighter rows |
| 3 | One extra row drawn during a row scroll, but not during the reset sweep | `serviceListWidget.cpp:272` | Nothing visible in Default |
| 4 | Cell clip uses the widget's height, not the row's, so a row draws past its own band (the page's next row shows over the footer rule mid-scroll) | `drawingPrimitives.cpp:138-139` via `serviceListWidget::drawRow()` | Cleaner scrolls; the rule at y = 51 would no longer be overdrawn |
| 5 | Clips written as `x + w - 1` although U8G2's second corner is exclusive, so a box's last column and row are never drawn | `drawingPrimitives.cpp:138`, `serviceListWidget.cpp`, `scrollingTextWidget.cpp`, `weatherWidget.cpp` | One more pixel column/row inside each box |
| 6 | Right-aligned text ends one pixel short of its box | `drawingPrimitives.cpp:128` | The expected/status column moves 1 px right |
| 7 | Marquee speed depends on call cadence: a pixel when 40 ms have passed since the last step | `scrollingTextWidget.cpp:108`, `locationAndFiltersWidget.cpp` tick | A time-based speed, the same on every device |
| 8 | After the last pool message, the interleaved message shows twice in a row | `scrollingMessagePoolWidget.cpp:77, 112` | The carousel would alternate strictly |
| 9 | A message is measured with `getStrWidth()`, not the UTF-8 width | `scrollingTextWidget.cpp:125, 163` | Correct scroll length for non-ASCII text |
| 10 | The filters wrap at 20 px past their end, the messages at 30 | `locationAndFiltersWidget.cpp:100`, `scrollingTextWidget.cpp:103` | Consistency only |
| 11 | The formation's facility icon never cycles: `currentTickMs` is never advanced | `trainFormationWidget.cpp:148` (`trainFormationWidget.hpp:44`) | Coaches with several facilities would cycle their icons every 1.5 s |
| 12 | The formation's marquee is decided in `tick()` from the fitted width (15–20 px) and in `render()` from a fixed 15 px | `trainFormationWidget.cpp` `tick()` vs `:84` | Between those widths, a train that `render()` thinks fits could still be marqueed, or the reverse |
| 13 | The formation's nose rises 3 px above the body, and its marquee clip is one pixel wider than the box | `trainFormationWidget.cpp:111, 97` | The nose stays inside the body's band |
| 14 | The WiFi disconnect timer's 0 sentinel | `wifiStatusWidget.cpp:65` | A disconnection at t = 0 would start timing a frame sooner |
| 15 | The message line's box is 12 px at y = 53, one row off the panel | `layoutDefault.json` (`msgWidget` h 12) | **Not matched literally:** U8G2GL refuses geometry off the panel, so the screen uses 11. It is pixel-identical, because row 64 does not exist |

## The designer check (headless)

I served the project on **port 5410** with `--no-open` and drove it with the designer's own
Playwright (Chromium already cached; nothing downloaded). Then I stopped the server: nothing
listens on 5410 and the lock file is gone.

`U8G2GL-db1cli`'s `extern/u8g2` is empty, and the design server builds the editor Wasm from the
U8G2GL tree beside the CLI. So I served from a **copy** in `tmp/u8g2gl-tree/`, made of:
- the staged framework the harness uses, with U8G2 from `U8G2GL/extern/u8g2`;
- a copy of `U8G2GL-db1cli/cli/dist`, with its `node_modules` symlinked;
- `designer/dist`, built in `U8G2GL-db1cli/designer`.

The script is `tmp/designer-check.mjs`; its log is `tmp/designer/designer-check.txt`.

- **The screen with each sample set.** The editor Wasm built with the six widgets, and the canvas
  drew every set: none, `busBoard`, `man`, `nationalRailBoard`, `-disruption`, `-long-filters`,
  `-no-services` and `tflBoard`. Problems: **0**.
  Screenshots: `tmp/designer/screen-set-<set>.png`.
- **Run:** **"✓ parity · 8 cases"**: the initial values plus the 7 sets, firmware harness against
  canvas. Screenshot: `tmp/designer/run-verdict.png`.
- **Each widget in the widget context.** Each opened at its usage:
  - `wd_location_filters`: "nr_default › location_filters · 192×11";
  - `wd_weather`: "nr_default › weather · 12×11";
  - `wd_wifi_status`: "nr_default › wifi · 12×11";
  - `wd_service_list`: "nr_default › row0 · 256×14" (and "› services · 256×26");
  - `wd_message_pool`: "nr_default › messages · 256×11";
  - `wd_train_formation`: Free frame only, because no committed screen uses it until SWR.

  Screenshots: `tmp/designer/widget-<name>.png`. The collection widgets preview **empty** in the
  widget context, because preview rows are E-4b's work (saved frames with rows), which this WO
  excludes.

## Gaps in U8G2GL

| # | Gap | Effect here | Class |
|---|---|---|---|
| 1 | The validator refuses an element extending off the panel, where the legacy layouts do (msgWidget at 53 + 12) | height 11 instead of 12; pixel-identical | CLI (validator rule); possibly a warning instead |
| 2 | The render guard sets the font reference height to "all glyphs" for every element, and built-ins (`u8g2gl_label`, `u8g2gl_clock`) cannot use U8G2's default "text" mode, which the firmware draws in | My widgets reset it (`db_legacy_font()`). For the built-ins on Default it makes no difference with these fonts (no-services probe: 0 pixels), but it may for others in WO3 | Runtime |
| 3 | The test-run harness has no wall clock (WO1 gap 3, still open) | The clock differs from 60 s; an expected entry | CLI |
| 4 | The design server and Run have no way to point at a U8G2 checkout: with the CLI tree's submodule empty, the editor build cannot run | served from a tree copy in `tmp/` | CLI |
| 5 | No CLI command runs the test-run harness (WO1 gap 4, still open) | the harness imports `cli/dist` internals | CLI |
| 6 | A sample set may fill only an element's one `<data>`, so the board's several message pools cannot be separate collections | one `<data messages>` with a `pool` field; the widget walks runs of equal pool numbers as the legacy loop walks its pools | Schema/designer design point, owner's call; the workaround is faithful |
| 7 | A widget that no screen places opens only in a free frame, with no data | the formation was checked by probes | Designer; E-4b's saved frames cover it |
| 8 | Reading the U8G2 clip to narrow and restore it is not offered by the U8G2GL API; the port reads `u8g2_t`'s clip fields directly, as the legacy code does | works in both builds | Runtime (an API would document it) |

## What changes WO3's shape

- **The seconds clocks (Gadec, Replica, SWR).** "Match the firmware" now covers the legacy clock's
  quirks. These differ from the firmware in `u8g2gl_clock`:
  - right alignment, 1 px (SWR is right-aligned);
  - vertical centring when the box is shorter than the font;
  - the seconds' baseline (legacy aligns the bottoms of the two fonts' boxes, U8G2GL their
    ascents);
  - the ref-height mode (gap 2).

  WO3 should expect to port `clockWidget` as a `wd_clock` widget rather than use the built-in.
  Separately, gap 3 makes seconds parity untestable after t = 1 s until the harness has a wall
  clock: plan expected entries, or a CLI change first.
- **SWR's "Plat" and platform number.**
  - "Plat" is a `text` primitive the firmware draws with `drawText(…, CENTER)` at 5,6 in an 18×13
    box, top-aligned. `u8g2gl_label` centres vertically, so it will not match. WO3 needs a small
    widget, or a label sized to the font's own height.
  - The platform number is a labelWidget (vertical centring, like `u8g2gl_label`), subject to
    gap 2.
- **Zero-width columns and NatRailSmall9 lists** are already handled: `row_pitch` stays 13, and a
  width of 0 hides the cell.
- **The formation is ready.** It is at parity in probes at SWR's own geometry.
- **The expected list is per screen.** WO3 adds `expected/nr_*.json`. SWR's "Plat" (firmware
  centred against layoutsim's left-aligned) will be its first firmware-cause entry.
- **TfL/Bus (WO4).** The boards set the attribution as the pool's *current* text, not as an
  interleaved message; `wd_message_pool` will need a `text` prop or binding for that. The columns
  case (firmware fills line and expected time, where layoutsim shows time and platform) will be
  expected entries.
