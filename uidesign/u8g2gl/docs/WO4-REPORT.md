<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# DB-1 WO4 completion report, and stage 2's gap report

**Branch:** `u8g2gl-db1/wo4-tfl-bus` in `departures-board-db1`, cut from `0903945`. Not pushed.
**U8G2GL:** CLI 0.29.0 in `U8G2GL-db1cli`. Nothing was committed, branched or checked out there,
and `U8G2GL-e4` was not touched.

**Result:** TfL and Bus are at **firmware parity**. The harness compared 352 frames
(2 screens × 2 sets × 88 times), and every one has **0 unexplained pixels**. Stage 1 is
unchanged: 1,540 frames, all at parity. The designer's Run reports **"✓ parity · 60 cases"**
(6 screens × 10).

## Commits

| Commit | What |
|---|---|
| `7e706c6` | `wd_message_pool` gains a `text` prop: the first message, shown before the pools |
| `b3be768` | the two screens. Also: the converter writes the boards' own columns (plus a `--cells layoutsim` option for probes); new `tflBoard-no-services` and `busBoard-no-services` sets and mocks; the harness table; `expected/tfl_default.json` and `bus_default.json`; `generated/` regenerated; README |
| this one | `docs/WO4-REPORT.md` |

## Provenance check

`WORKORDER-DB-1-WO4.md` (U8G2GL `u8g2gl-db1/pa-records` @ `c26634d`) names its parent project,
`db-1-departures-replica`. That project's `PROJECT.md` status log records the owner's own words:
- "Approve as recommended" (line 36);
- "Match the firmware" (line 38);
- "Yes, start stage 2" (line 41).

These are consistent with the work order, so WO4 went ahead.

## The widgets

No new widget was needed. The six WO2 widgets, plus `wd_clock` and `wd_text` from WO3, cover
both screens. One prop was added:

| Change | Why a prop, not a widget |
|---|---|
| `wd_message_pool`: `text` (setter `set_initial_text`), default empty | The TfL and Bus boards' `onActivate()` calls `msgWidget.setText(attribution)` (`tflBoard.cpp:88`, `busBoard.cpp:92`). It is the same widget, given one more message before its carousel. It is empty by default, so the National Rail screens draw exactly as before (re-run below). |

**Legacy default fonts.** These apply where the TfL/Bus JSON names no font:
- the lists use Underground10 (`serviceListWidget`'s default);
- the clock uses UndergroundClock8;
- the message line uses NatRailSmall9 (`scrollingTextWidget`'s default).

Each screen names these fonts explicitly.

## The screens

`screen_tfl_default.xml` and `screen_bus_default.xml` follow the JSON's widget order, which is
the firmware's draw order; neither JSON has primitives. Each screen has:
- the header (`wd_location_filters` in Underground10, weather, wifi, and a blinking HH_MM
  `wd_clock`);
- row 0 and the paged list, with 4 columns each (`max_cols="4"`): TfL 16/60/124/56 and Bus
  16/25/159/56;
- the message line with the attribution as its `text`: "Powered by TfL Open Data" and "Powered by
  bustimes.org", the data sources' `getAttributionString()`;
- the no-data label (`wd_text`, centred vertically).

As in stage 1, the application splits row 0 from the paged list.

## The data

The converter now fills both screens from `tflBoard.json` and `busBoard.json`.
- **The boards' own columns.** `TfLBoard::updateData()` fills four cells: the ordinal when
  `showServiceOrdinals` is on, then the line name, the destination and the expected time
  (`tflBoard.cpp:197-202`). `BusBoard` fills the route number in place of the line
  (`busBoard.cpp:192-199`). The ordinal setting is off by default (`configManager.hpp:72`).
- **What the mocks lack.** They carry no TfL line name, and carry the bus route only in the
  header's title, so:
  - the converter writes `""` for the TfL line;
  - it writes the title's first word ("341") as the bus route;
  - the expected time is the mock's first column ("1 min"), the countdown the boards show last.
- **New sets.** `tflBoard-no-services` and `busBoard-no-services` are built from the same data,
  with their mocks in `tools/samples/mock/`.
- **Probe option.** `--cells layoutsim` writes layoutsim's own five cells instead, for the
  probes.

## The checks

- **`validate`:** "Validation passed: 0 errors, 0 warnings."
- **`generate`:** 13 files (two new screen units). A second run reports all 13 `unchanged`, and
  `generate --check` exits 0.
- **Compile:** the harness reports **0 warnings** (`-Wall -Wextra -Wpedantic`).

### Parity

Each run compared 88 times:
- every 1 s over 0–59 s;
- every 100 ms over 4.9–6.3 s and 10.9–12.3 s (the lists' page turns);
- 500 and 999 ms.

The log is `tmp/parity/wo4-sweep.txt`.

| Screen | Set | Raw at t = 0 | Largest raw | Accounted at t = 0 | Unexplained |
|---|---|---|---|---|---|
| TfL | tflBoard | 1137 | 1163 | board-columns 510, attribution-first 627 | **0** |
| TfL | tflBoard-no-services | 891 | 916 | no-services-label 264, attribution-first 627 | **0** |
| Bus | busBoard | 866 | 866 | board-columns 482, attribution-first 384 | **0** |
| Bus | busBoard-no-services | 655 | 655 | no-services-label 271, attribution-first 384 | **0** |

**The raw counts are large, but each is a firmware behaviour layoutsim lacks.** These are the
two columns' contents and the attribution's place in the carousel. The probes below show the
widgets themselves at 0 differing pixels.

### Probes (`tmp/probes/`, scratch, not committed)

| Probe | Built as | Result |
|---|---|---|
| **Mechanics** (`tflbus-mech`) | screens without the attribution, and sets with layoutsim's five cells (`--cells layoutsim`), against the unmodified mocks | **0 differing pixels** in all 88 frames, on both screens. This covers the lists, TfL's paging (3 paged rows, 2 per page), the carousel, the header, the icons and the clock |
| **Attribution** (`tflbus-attr`) | the real screens, with the attribution prepended to the mock's messages so layoutsim shows it first too | 0 differing pixels for the whole first cycle: every 250 ms to 29 s (TfL) and 15 s (Bus). After that only the message line differs: layoutsim shows the attribution again as a pool message, and the firmware never does |
| **No-services label** | the layout JSON with `noDataLabel` visible and the lists hidden, against the no-services sets | 0 differing pixels at 0, 0.5, 5 and 20 s, on both screens |

### Stage 1 re-run (after the `wd_message_pool` change)

All four National Rail screens, each with all five sets, 77 times each (`tmp/parity/wo4-stage1-rerun.txt`).
Every frame is at parity and every count is identical to WO3:
- raw 0 at t = 0, except SWR's 2 "Plat" pixels;
- 211 on the no-services set (145 on SWR).

## The expected-difference lists

These are `tools/parity/expected/tfl_default.json` and `bus_default.json`.

| Entry | Cause | Pixels at t = 0 (TfL / Bus) | Justification |
|---|---|---|---|
| `board-columns` | firmware | 510 / 482 | `tflBoard.cpp:197-202` and `busBoard.cpp:192-199`: rows are [ordinal or "", line or route, destination, expected]; layoutsim fills [ordinal, time, destination, platform]. The mechanics probe shows the lists are otherwise identical |
| `attribution-first` | firmware | 627 / 384 | `tflBoard.cpp:88` and `busBoard.cpp:92`: `onActivate()` sets the attribution as the current text. Every later message then starts later, and the attribution is not shown again. The attribution probe shows the line otherwise identical |
| `no-services-label` | firmware | 264 / 271 (no-services sets) | `tflBoard.cpp:259-263` and `busBoard.cpp:256-260`: the board shows the label and hides the lists; layoutsim runs no board code |
| `clock-after-first-minute` | harness | from 60 s | `clockWidget.cpp:116`; the test-run harness has no wall clock (stage 1 gap 3) |

**The TfL/Bus columns case from the owner's ruling is met:** U8G2GL shows the columns the board
fills.

## Legacy quirks matched (new in WO4; quirks 1–26 still apply)

| # | Quirk | Legacy source | What fixing it would change |
|---|---|---|---|
| 27 | The attribution is shown once, as the first text; once the pools have run it is never shown again, because it is the widget's current text and not a pool message | `tflBoard.cpp:88`, `busBoard.cpp:92`; `scrollingMessagePoolWidget::loadNextMessage()` | It would recur, in the interleaved slot or as a pool message |
| 28 | TfL's and Bus's clock alignment is never initialised (no `align` in the JSON) | `clockWidget.hpp:47` | Defined behaviour. Left matches the layoutsim build, as it does on Gadec |
| 29 | The no-data label's box is 256 wide at x 10, running off the panel | `tflBoard`/`busBoard` `layoutDefault.json` | Nothing visible. U8G2GL refuses it, so the screens use 246, which draws the same pixels (stage 1 gap 1) |
| 30 | TfL formats one minute as "1 mins" (`"%d mins"`), and "Due" for 0 | `tflDataSource.cpp:255-256` | Not exercised: the mock gives "1 min" directly. This is data the application formats, not the widget |
| 31 | A one-row TfL/Bus row 0 at 13 px high in Underground10, and a two-row list at 26, both pitched at 13 | `serviceListWidget.cpp:179` | Covered by quirk 2 |

## The designer check (headless)

Port **5410**, `--no-open`, served from the `tmp/u8g2gl-tree/` copy as in WO2 and WO3. It was
driven by the designer's own Playwright, then stopped: nothing listens on 5410. The script is
`tmp/designer-check.mjs` and the log is `tmp/designer/wo4-designer-check.txt`.

- **Each screen with each set:** 6 screens × 10 (no set + 9 sets) = **60 canvases drawn**, with
  **0 Problems**. Screenshots: `tmp/designer/wo4-<screen>-set-<set>.png`.
- **Run:** **"✓ parity · 60 cases"**. Screenshot: `tmp/designer/wo4-run-verdict.png`.
- **Widget context:**
  - `wd_message_pool` lists six usages, including TfL and Bus;
  - `wd_service_list` lists twelve.

  Screenshots: `tmp/designer/wo4-widget-<name>.png`.

## Stage 2 gap report: new since stage 1

Stage 1's twelve gaps (WO3-REPORT.md) still stand. TfL and Bus surfaced one more:

| # | Gap | Screens | Class | Severity | Workaround in DB-1 |
|---|---|---|---|---|---|
| 13 | Sample sets are project-wide; a set cannot be limited to the screens it is for. Every set is offered, and Run checks every set on every screen. A TfL set on a National Rail screen sets TfL's station and clock, with empty lists, and the Run case count is screens × sets (60 here) | every screen once there are several boards | designer (or schema, if a set should name its screens: owner) | low | none needed. The converter writes rows only to a board's own screens, so mismatched sets only show empty lists |

Nothing else was new:
- Off-panel geometry (the TfL/Bus no-data label) is gap 1.
- The clock after a minute is gap 3.
- The attribution and the board's columns are firmware behaviour, met with a prop and the data.

## What changes WO5's shape (the system screens)

- **No layoutsim reference** exists for Splash, Loading, Message, Sleeping, Wizard, Help or
  Firmware update. Their boards draw in C++, so WO5's reference is the firmware source itself
  (and its screenshots). Only Diagnostic has a layout JSON, where the firmware's filled corner
  boxes against layoutsim's frames will be a firmware-cause entry.
- **`wd_text` already draws the boards' `drawText()` calls.** It is top-aligned, with
  alignment and truncation. The new pieces are:
  - Splash's logo XBM, for `u8g2gl_xbm`;
  - Loading's progress bar, a 2-px checkerboard; check it against `u8g2gl_progress_bar`'s
    stipple;
  - Sleeping's bouncing position, which the application would drive with geometry bindings;
  - the Message board's fourth line, below the panel.
- **Gap 13 grows.** Each system screen will want its own sets, and Run's case count multiplies
  with them.
