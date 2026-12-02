<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# DB-1 WO3 completion report, and stage 1's gap report

**Branch:** `u8g2gl-db1/wo3-national-rail` in `departures-board-db1`, cut from `af8c4ea`. Not pushed.
**U8G2GL:** CLI 0.29.0 in `U8G2GL-db1cli`. Nothing was committed, branched or checked out there.

**Result:** all four National Rail screens (Default, Gadec, Replica and SWR) are at **firmware
parity**. The harness compared 1,540 frames: 4 screens × 5 sets × 77 times. Every frame has
**0 unexplained pixels**.

At t = 0, the raw counts against layoutsim are:
- Default: 0 differing pixels;
- Gadec: 0;
- Replica: 0;
- SWR: 2, which is the firmware's clipped "Plat".

The designer's Run reports **"✓ parity · 32 cases"**: 4 screens × (initial values + 7 sets).

## Commits

| Commit | What |
|---|---|
| `2920c1d` | `wd_clock` (the firmware clock) and `wd_text` (labelWidget and the layouts' text primitive); `box_height` on `wd_service_list` and `wd_clock` |
| `a8a4a4d` | `screen_nr_gadec.xml`, `screen_nr_replica.xml`, `screen_nr_swr.xml`; Default moved to `wd_clock` and `wd_text`; the sets fill all four screens; `expected/nr_gadec.json`, `nr_replica.json`, `nr_swr.json`; `generated/` regenerated; parity README |
| this one | `docs/WO3-REPORT.md` |

## Provenance check

`WORKORDER-DB-1-WO3.md` (U8G2GL `u8g2gl-db1/pa-records` @ `83718b6`) names its parent project,
`db-1-departures-replica`. That project's `PROJECT.md` status log records:
- the owner's words "Approve as recommended" (line 36);
- the owner's words "Match the firmware" (line 38);
- the PA's verification of WO2 (line 39).

The records are consistent, so WO3 went ahead.

## The widgets

| Widget | Replaces | What it adds | Why C++ |
|---|---|---|---|
| `wd_clock` | clockWidget | `font`, `secondary_font`, `format` (`hh_mm`/`hh_mm_ss`), `blink`, `box_height`, `time` / `bind_time`, and the inherited `align`. It reproduces the clock's quirks (listed below). The time comes from a time subject instead of the host clock | fixed digit columns, dual-font placement and the blink state; `u8g2gl_clock` differs in four places (WO2) |
| `wd_text` | labelWidget, and a layout's `text` primitive | `font`, `text` / `bind_text` (inherited), `valign` (`top` is a primitive's `drawText()`; `center` is labelWidget), `truncate`, and the inherited `align` | one general widget for every firmware text `u8g2gl_label` does not draw identically: SWR's "Plat" (top-aligned), the SWR platform number, and the no-data labels |
| `box_height` prop on `wd_service_list` and `wd_clock` | — | the JSON's own height, where the JSON's box runs off the panel. SWR's list is at y 54 + 13 and SWR's clock at y 51 + 16. U8G2GL refuses such geometry, so `height` is cut at the panel and `box_height` drives the paging, centring and clearing | WO2's gap 1, which now needs a prop |

**Default now uses `wd_clock` and `wd_text`.** It stays at parity either way: 0 raw with
`u8g2gl_clock`/`u8g2gl_label` in WO2, and 0 raw now. I chose to switch so that the four screens
share one firmware-faithful clock and one text widget.

## The screens

Each screen follows its JSON in the firmware's draw order: the widgets in the JSON's order, then
the primitives (`gen_layout_cpp.py`'s `render()`).

- **Gadec:**
  - The ordinal column is 0 wide, so it is hidden.
  - The paged list is in NatRailSmall9, one row a page, still pitched at 13 px.
  - The HH_MM_SS clock is in NatRailClockLarge9 with no secondary font and no blink.
  - There are no weather or wifi icons.
- **Replica:**
  - As Gadec, plus the weather and wifi icons and the header rule.
- **SWR:**
  - the platform box, frame and number (`wd_text` centred, SWRClockMega13, bound to
    `platform`);
  - "Plat" (`wd_text` top-aligned and centred across, as the firmware draws it);
  - row 0, with its ordinal and platform columns 0 wide;
  - the message line in NatRailTall12;
  - the formation;
  - the footer rule;
  - the paged list at y 54 (`box_height="13"`);
  - the right-aligned HH_MM_SS clock in SWRClockHuge11 with NatRailSmall9 seconds
    (`box_height="16"`).

**The converter** now writes rows for every National Rail screen that exists: row0, services and
messages on all four, and the formation on SWR only. Every National Rail set therefore fills all
four screens.

## The checks

- **`validate`:** "Validation passed: 0 errors, 0 warnings."
- **`generate`:** 11 files (three new screen units). A second run reports all 11 `unchanged`,
  and `generate --check` exits 0.
- **Compile:** the harness reports **0 warnings** (`-Wall -Wextra -Wpedantic`) for all eight
  widgets.

### Parity

Each run below compared 77 times:
- every 1 s over 0–59 s;
- every 100 ms over 4.9–6.3 s;
- 500 and 999 ms;
- WO2's animation times: 5500, 6100, 38000, 47400 and 48300 ms.

The full log is in `tmp/parity/wo3-sweep.txt`.

| Screen | Set | Raw at t = 0 | Largest raw | Unexplained (all frames) |
|---|---|---|---|---|
| Default | nationalRailBoard, man, -disruption, -long-filters | 0 | 0 | **0** |
| Default | -no-services | 211 | 211 | **0** |
| Gadec | nationalRailBoard, -disruption, -long-filters | 0 | 104 | **0** |
| Gadec | man | 0 | 115 | **0** |
| Gadec | -no-services | 211 | 315 | **0** |
| Replica | nationalRailBoard, man, -disruption, -long-filters | 0 | 104 | **0** |
| Replica | -no-services | 211 | 315 | **0** |
| SWR | nationalRailBoard, man, -disruption, -long-filters | 2 | 46 | **0** |
| SWR | -no-services | 145 | 236 | **0** |

The raw counts above 0 are all accounted for by expected entries:
- On Gadec, Replica and SWR they come from the seconds clock from t = 1 s, which is the harness
  wall-clock gap.
- On SWR they also include "Plat".
- On the no-services set they include the label.

**The seconds digits at t < 1 s match.** At 0, 500 and 999 ms all three seconds screens are at
raw 0 (SWR: the 2 "Plat" pixels only). The sample sets' clocks are always ":00", so I added a
probe set that tests other digits. It is a project copy with `clock_time` set to 23:59:48 and
16:21:37. At t = 0 and 600 ms **all four screens are at raw 0** (SWR: "Plat" only), so every
digit 0–9 is checked in all three clock fonts and in the seconds font.

**Default is unchanged** after the shared changes (`box_height`, and the move to `wd_clock` and
`wd_text`): raw 0 on all four of its sets with services, and 211 (the label) on no-services,
across the whole sweep.

### Probes (`tmp/probes/`, scratch, not committed)

| Probe | Result |
|---|---|
| Other clock digits (23:59:48, 16:21:37), all four screens | raw 0 (SWR: the 2 "Plat" pixels) |
| No-services label as the firmware shows it (layout JSON with `noDataLabel` visible and the lists hidden), Gadec and Replica | raw 0 at 0 and 500 ms |
| The same, SWR | 65 U8G2GL-only pixels, where the message line and the label overlap (both are at 32,17,224,14). The firmware draws glyphs **transparent** (`displayManager.cpp:99`), and layoutsim never sets the font mode, so it draws them solid. With the probe's glyphs drawn solid instead, the difference falls to the 2 "Plat" pixels. So U8G2GL matches the firmware here |

## The expected-difference lists

These are `tools/parity/expected/<screen>.json`.

| Screen | Entry | Cause | Pixels | Justification |
|---|---|---|---|---|
| all four | `no-services-label` | firmware | 211 (Default, Gadec, Replica); 143 at t = 0 on SWR | `nationalRailBoard.cpp:338-342`: with no services the board hides the lists and shows the label, but layoutsim runs no board code. On SWR the label also overlaps the message line, with transparent glyphs (`displayManager.cpp:99`) |
| Default | `clock-after-first-minute` | harness | 26 (from 60 s) | `clockWidget.cpp:116` reads the host clock at every draw; the test-run harness has no wall clock |
| Gadec, Replica, SWR | `seconds-clock-after-first-second` | harness | up to 104 (Gadec, Replica), 44 (SWR), from 1 s | the same: the seconds change every second |
| SWR | `plat-label-centred` | firmware | 2 (legacy-only) | `gen_layout_cpp.py:224` turns a text primitive into `drawText(…, 5, 6, 18, 13, CENTER, …)`. The text is 19 px wide, so centring starts it at x 5, and the clip (`x + w - 1`) cuts the right edge of the "t". layoutsim draws it with `drawStr()` at 5, 6 (`layoutParser.hpp:268`) |

**The SWR "Plat" case from the owner's ruling is met.** U8G2GL draws "Plat" as the firmware does.

## Legacy quirks matched (new in WO3; WO2's 15 still apply)

| # | Quirk | Legacy source | What fixing it would change |
|---|---|---|---|
| 16 | The colon's blink timer runs from t = 0, so the first toggle is at 500 ms whatever the time, not on the second | `clockWidget.cpp:64` | The colon would blink in step with the seconds |
| 17 | Right-aligned clock ends a pixel short of its box | `clockWidget.cpp:161` | SWR's clock moves 1 px right |
| 18 | The seconds sit with their box's bottom on the main digits' box bottom, not on the baseline | `clockWidget.cpp:175` | SWR's NatRailSmall9 seconds would move to the digits' baseline |
| 19 | Vertical centring by ascent − descent, which may go above the box | `clockWidget.cpp:168` | none on these layouts |
| 20 | The seconds' colon never blinks | `clockWidget.cpp:205` | It would blink with the main colon |
| 21 | The clock is drawn unclipped. Gadec's and Replica's last seconds digit lies past the box's right edge (the box is narrower than the clock) | `clockWidget.cpp` render, no clip | The last digit would be cut. **U8G2GL clips each element to its bounds, so `wd_clock` restores the whole-panel clip itself** (gap 9) |
| 22 | Gadec's clock alignment is never initialised (the JSON sets none, and the constructor leaves `alignment` unset) | `clockWidget.hpp:47` | Defined behaviour. Left matches the layoutsim build at every digit; the device's value is whatever its heap held |
| 23 | SWR's "Plat" is centred in an 18 px box although it is 19 px wide, and clipped, losing the "t"'s right edge | generated `layoutSWR.cpp` (`gen_layout_cpp.py:224`) | The "t" would be whole |
| 24 | SWR's list and clock boxes run off the panel (54 + 13, 51 + 16) | `layoutSWR.json` | Nothing visible. Matched through `box_height` (gap 1) |
| 25 | SWR's message line and no-data label share one box; with no services both draw, transparent, one over the other | `layoutSWR.json`, `NationalRailBoard::render()` | Only the label would show |
| 26 | On Gadec, Replica and SWR the one-row lists in NatRailSmall9 keep the 13 px pitch, and the ordinal or platform columns are 0 wide | `serviceListWidget.cpp:179`; the JSONs | Already covered by WO2's quirk 2 |

## The designer check (headless)

Port **5410**, `--no-open`, served from the `tmp/u8g2gl-tree/` copy as in WO2 (the CLI tree's
U8G2 submodule is empty). It was driven by the designer's own Playwright and then stopped:
nothing listens on 5410. The script is `tmp/designer-check.mjs` and the log is
`tmp/designer/wo3-designer-check.txt`.

- **Each screen with each set:** 4 screens × 8 (no set + 7 sets) = **32 canvases drawn**, with
  **0 Problems**. Screenshots: `tmp/designer/wo3-<screen>-set-<set>.png`.
- **Run:** **"✓ parity · 32 cases"**. Screenshot: `tmp/designer/wo3-run-verdict.png`.
- **The new widgets in the widget context:**
  - `wd_clock` lists its four usages, at 40×11, 64×11, 60×12 and 66×13;
  - `wd_text` lists six;
  - `wd_train_formation` now opens at "nr_swr › formation · 224×17".

  Screenshots: `tmp/designer/wo3-widget-<name>.png`.

## Stage 1 gap report: every U8G2GL gap from WO1 to WO3

Severity is for a real migration of the board to U8G2GL:
- **high**: blocks it, or forces a lasting workaround in the product;
- **medium**: a workaround in the project or tooling that a real project would also need;
- **low**: tooling friction, or cosmetic.

| # | Gap | Screens | Class | Severity | Workaround in DB-1 |
|---|---|---|---|---|---|
| 1 | Geometry off the panel is refused. The legacy layouts use it (Default's message line, SWR's list and clock), and the box's height drives drawing | Default, SWR | CLI (validator rule) | medium | Height cut at the panel, plus a `box_height` prop in two widgets. A warning instead of an error, or drawing that keeps the declared size, would remove both |
| 2 | Every element is drawn with the font reference height set to "all glyphs". The firmware uses U8G2's default "text" mode, and the built-ins cannot be told otherwise | all (latent) | runtime | medium | `db_legacy_font()` in every DB-1 widget; built-ins avoided for text and clocks |
| 3 | The test-run harness has no wall clock, so a time subject never advances in a run | every screen with a clock; seconds clocks from 1 s | CLI | medium | Expected entries (harness cause); digits checked at t < 1 s and by probe sets |
| 4 | No CLI command runs the test-run harness or renders a screen at given times | the parity harness | CLI | low | `parity.mjs` imports `cli/dist` internals |
| 5 | `<bdf src>` must be inside the project; and `validate` passes a src outside it that `generate` then refuses | all (fonts) | owner (asset policy) and CLI (the validate/generate mismatch) | medium | The 12 BDFs copied into `fonts/`, with a refresh note |
| 6 | The design server and Run have no way to point at a U8G2 checkout; with the CLI tree's submodule empty they cannot build | designer | CLI | low (a packaged CLI carries its framework) | Served from a tree copy in `tmp/` |
| 7 | A sample set fills only an element's one `<data>`, so the board's several message pools cannot be separate collections | every message line | schema / owner | low | One `<data messages>` with a `pool` field; the widget walks runs of pools as the legacy loop does |
| 8 | No API to read and restore the U8G2 clip window | every DB-1 widget | runtime | low | The widgets read `u8g2_t`'s clip fields directly, as the legacy code does |
| 9 | Every element is clipped to its bounds before `render()`; the firmware draws some widgets unclipped (the clock's digits past its box) | Gadec, Replica | runtime | medium | `wd_clock` calls `setMaxClipWindow()`, painting outside its bounds. An opt-out (an `overflow` style) would make that legitimate |
| 10 | A widget no screen places previews only in a free frame, with no rows; collection widgets preview empty in the widget context | widget context | designer (E-4b) | low | Probes; E-4b's saved frames will cover it |
| 11 | The reference (layoutsim) does not run board code, draws primitives first, draws glyphs solid where the firmware draws them transparent, and draws text primitives with `drawStr()` | all | not U8G2GL: the reference | — | The firmware ruling; each case is a firmware-cause entry or a probe |
| 12 | Board behaviour that is application code in U8G2GL: row 0 versus the paged rows, the via toggle, the interleaved message's choice, the platform "A" fallback, the no-data text, the system screens replacing a board | all departures | application (not a gap in U8G2GL) | — | Subjects and facades. The application splits rows between `row0` and `services` (WO2's decision) |

**No schema change was needed in stage 1.** The owner decisions are gap 5 (where `<bdf>` may
read fonts from) and gap 7 (several `<data>` blocks per element in sample sets), and neither
blocks anything. The gaps worth fixing in U8G2GL before a real migration are 1, 2, 3 and 9.
They are the ones that put workarounds in widget code: a size prop, a font-mode reset and a clip
escape.

## What changes WO4's shape (TfL and Bus)

- **The widgets are ready.** `wd_text` covers labels and text primitives. `wd_clock` covers the
  HH_MM clocks with their default UndergroundClock8 font.
- **Two TfL/Bus behaviours to plan for:**
  - The attribution is set as the pool's *current* text, not as an interleaved message
    (`tflBoard.cpp` / `busBoard.cpp` `onActivate()`), so `wd_message_pool` will need an initial
    text prop or binding.
  - The column contents differ. The board fills the line or route and the expected time, where
    layoutsim's mock fills the time and the platform. That will be the first firmware-cause
    entry over data, not geometry.
- **Missing defaults in the TfL/Bus JSON.** It gives no font for the lists, the clock or the
  message line, so the legacy defaults apply: Underground10, UndergroundClock8 and NatRailSmall9.
- **The bus mock has no weather.** layoutsim still draws its default sun, and the converter
  already matches that.
