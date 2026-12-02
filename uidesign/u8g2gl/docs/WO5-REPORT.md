<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# DB-1 WO5 completion report, and stage 3's gap report

**Branch:** `u8g2gl-db1/wo5-system-screens` in `departures-board-db1`, cut from `d589af3`. Not
pushed. **U8G2GL:** CLI 0.29.0 in `U8G2GL-db1cli`. Nothing was committed, branched or checked out
there, and `U8G2GL-e4` was not touched. Nothing was downloaded. No legacy source was changed.

**Result:** all 14 screens are at **firmware parity**.

- **The eight system screens:**
  - Diagnostic is compared with layoutsim.
  - The other seven are compared with a new **firmware reference**, which compiles the legacy
    boards' own drawing code, unmodified.
  - 1,088 compared frames, 0 unexplained.
- **The six departures screens:** re-run after this WO's shared changes. 2,160 frames,
  0 unexplained.
- **Probes:** the 15 committed probes are all at parity.
- **Designer:** Run reports **"✓ parity · 322 cases"**.

**Correction to stages 1 and 2.** The firmware draws with U8G2's font reference height set over
every glyph (`displayManager.cpp:100`, `setFontRefHeightAll()`). layoutsim never sets it, so
layoutsim draws with U8G2's default "text" height. WO2–WO4's widgets matched layoutsim, so they
drew in the wrong height for the firmware.
- **What I changed:** the widgets now use the firmware's height.
- **Where it shows:** three places in all, each now a firmware-cause expected entry backed by a
  probe:
  - the weather icon (Default, Replica, TfL, Bus);
  - SWR's platform number;
  - SWR's formation icons.
- **Stage 1 gap 2 is withdrawn.** It said U8G2GL's all-glyph mode was a gap; in fact the
  all-glyph mode is the firmware's own.

## Commits

| Commit | What |
|---|---|
| `7c8c916` | Widgets: `db_legacy_font()` moves to the firmware's font height. New `wd_progress_bar`. `wd_text` gains `box_height` |
| `45d7ffb` | The harness: `firmware-ref/` (build, stubs and entry point); comparisons against the firmware reference; 15 committed probes (`probes/`, `--probe`, `--probes`); probe-backed expected entries, refused when their probe fails; new entries; README |
| `c018b4f` | The eight system screens. Subjects reworked for the system boards. The Gadec logo as `assets/gadeclogo.xbm`. The 13 system sets and their reference inputs (`tools/samples/system-sets.mjs`, `system/states.json`). `generated/` |
| this one | `docs/WO5-REPORT.md` |

## Provenance check

`WORKORDER-DB-1-WO5.md` (U8G2GL `u8g2gl-db1/pa-records` @ `59ba87c`) names its parent project,
`db-1-departures-replica`. That project's `PROJECT.md` status log records:
- the owner's words "Approve as recommended" (line 36);
- the owner's words "Match the firmware" (line 38);
- the owner's words "Yes, start stage 2" (line 41);
- the PA's verification of WO4 (line 42).

Stage 3 is within the approved scope (D2a), so WO5 went ahead.

## The firmware reference

`tools/parity/firmware-ref/build.mjs` compiles the following into
`tools/layoutsim/build/firmware-ref/ref_engine.js` (git-ignored), with Emscripten 5.0.3:
- **the seven system boards that have no layout JSON:** `splash`, `loading`, `message`,
  `sleeping`, `wizard`, `help` and `firmwareUpdate` (`Board.cpp`), **unmodified**;
- **the widgets they draw with:** `drawingPrimitives`, `progressBarWidget` and `imageWidget`;
- `fonts.cpp` and U8g2.

**All seven boards compiled without any change to legacy source**, so no board fell back to a
screenshot.

`src/ref_main.cpp` drives a board the way the firmware does:
- it sets up the display as `DisplayManager::begin()` does (`displayManager.cpp:97-102`): draw
  colour 1, transparent glyphs, all-glyph font height, top font position;
- it creates the board as `BoardFactory::createSystemBoard()` does, in zeroed memory, so members
  the constructor leaves unset read 0, as fresh heap does;
- it calls `init(context)` where `getSystemBoard()` does (`displayManager.cpp:300-411`). The
  firmware update board gets no context, as in the firmware;
- it calls `onActivate()`;
- each frame it calls `tick(ms)`, `clearBuffer()` and `render()`.

**The stubs** live in `firmware-ref/stubs/`. Each sits in front of the firmware's headers on the
include path. layoutsim's mocks (`Print.h`, `SPI.h`, `Wire.h`) are used read-only, after the
firmware's headers.

| Stub | Returns | Why |
|---|---|---|
| `Arduino.h` | `millis()`: the frame time in ms. `random(n)`: `2n/3`. `String`, `F()`, the SPI constants | The boards animate from `millis()` (layoutsim's `millis()` is the host clock in whole seconds). A fixed `random()` puts the sleep clock's first bounce at (13, 6) on every run |
| `appContext.hpp` | `getTimeManager()`: the reference clock. `getWifiManager().getSSID()` and `getBuildTime()`: the state's. `getDisplayManager()`: aborts | These are the only calls the boards make. The display manager is reached only through `setPowerSave()`, which needs `oledOff` configured, and the reference never configures it. `DisplayManager::setPowerSave()` is defined to abort, for the link |
| `timeManager.hpp` | the state's epoch plus the frame time, broken down in UTC | The set's `clock_time` is the local time the firmware shows |
| `WiFi.h` | `IPAddress`; `WiFi` connected | The wizard stores an `IPAddress` |
| `logger.hpp` | no-op macros | Logging draws nothing |
| `otaUpdater.hpp` | `FwUpdateState` only, copied from `lib/otaUpdater` | The updater needs TLS and LittleFS |

**Input.** Each system set's board input (the setters the firmware calls, with their arguments)
is written once in `tools/samples/system-sets.mjs`. The same file derives the U8G2GL set from
it: the sentences each board composes, cut where each board's `char[]` cuts them. It writes
`samples/<set>.json` and `tools/samples/system/states.json`.

## The probes

Each probe is committed in `tools/parity/probes/<name>.json`. It is run by `--probe <name>` or
`--probes`, and its verdict is cached in `tmp/parity/probes/<name>/` (git-ignored), keyed by
every project file.

Every broad expected entry names its probe. The harness refuses an entry whose probe is not at
parity, or cannot run, and counts that entry's pixels as unexplained. I checked this by pointing
Diagnostic's entry at a missing probe: the entry was "REFUSED" and the frame became a MISMATCH.
The final run's log is `tmp/parity/wo5-probes.txt`.

| Probe | What it changes | Frames | Result | Backs |
|---|---|---|---|---|
| `tfl-mech`, `bus-mech` | the credit line removed; layoutsim's row columns | 88 each | PARITY | `board-columns` (TfL, Bus) |
| `tfl-credit`, `bus-credit` | layoutsim's columns; the credit prepended to the mock's messages; through the first carousel cycle | 116, 61 | PARITY | `attribution-first` (TfL, Bus) |
| `no-services-<screen>` (6) | layoutsim's layout with the no-data label shown and the lists hidden, as each board's `render()` does | 4 each | PARITY | `no-services-label` (all six) |
| `formation-fit`, `formation-marquee` | a probe screen with `wd_train_formation` at SWR's place, 224 and 150 px wide, in layoutsim's font height | 61 each | PARITY | (WO2's formation probes, now committed) |
| `clock-digits` | clocks at 23:59:48 and 16:21:37 on all six departures screens, at t < 1 s | 20 | PARITY | `clock-after-first-minute`, `seconds-clock-after-first-second` |
| `line-height-text` | the widgets in layoutsim's "text" font height (and TfL/Bus as in the mech probes), including a formation facilities frame | 30 | PARITY | every `font-height-all` entry |
| `diagnostic-frames` | Diagnostic's corner boxes as frames | 2 | PARITY | `corner-boxes-filled` |

Each probe's own short expected list covers only differences that other probes show, such as
the font height and SWR's "Plat".

## The widgets

| Change | Why |
|---|---|
| **`db_legacy_font()`** now uses `setFontRefHeightAll()` | It is the firmware's setting (`displayManager.cpp:100`) |
| **`wd_progress_bar`** (new, C++) | `u8g2gl_progress_bar` always frames its box and fills a 2×2 stipple inside it. The board draws no frame: a 2-pixel bar at the box's foot (solid, see quirk 35), with a centred, truncated message above. Props: `font`, `text`/`bind_text`, `percent`/`bind_percent`, `animate_ms` (the `setProgress()` duration), `show_percent_text` |
| **`wd_text`** gains `box_height` | The board clips text to `y + h - 1`. When a box is cut at the panel, its last row (row 63) would otherwise be lost: Message's third line |
| **The logo** is `u8g2gl_xbm` with `assets/gadeclogo.xbm` | A copy of `gadeclogo_bits` (`gfx/xbmgfx.h`), with a refresh note, as for the fonts. No `<convert>` was needed |

## The screens and their subjects

Board behaviour becomes subjects that the application sets.

| Screen | Elements | Subjects | Sets |
|---|---|---|---|
| Diagnostic | 13 lines, 4 filled boxes | none | (none) |
| Splash | logo XBM at 81,0; notice | `splash_notice` | `splash`, `splash-notice` |
| Loading | heading; `wd_progress_bar` (600 ms); "Version: 3.0"; build line | `loading_heading`, `progress_text`, `progress_percent`, `build_label` | `loading` (0→30 % over 600 ms) |
| Message | header, title, three lines (the fourth is below the panel), warning glyph | `message_header`, `message_title`, `message_line_1`–`4`, `message_warning` | `message-comms-error`, `message-auth-error` |
| Sleeping | time and date, each in a container at the board's origin, offset by bound x/y | `sleep_time_text`, `sleep_date_text`, `sleep_offset_x`, `sleep_offset_y` | `sleeping`, `sleeping-bounced` |
| Wizard | title; join line; browse line; instructions (truncated) | `wizard_join_line`, `wizard_browse_line` | `wizard`, `wizard-no-ip` |
| Help | title and five truncated lines | `help_title`, `help_line_1`–`5` | `help` |
| Firmware update | the message layout and the loading layout, switched by a flag | the message and loading subjects, `firmware_downloading` | `firmware-update-warning`, `-downloading`, `-failed` |

**Sizing.** Each string's `max_len` is the board's buffer less its terminator, so a longer text
is cut where the board cuts it. These replace the WO1 placeholders: `firmware_version` (now
the literal text), `build_time` (now `build_label`), `wizard_ssid` and `wizard_address`.

**Sample sets cannot be scoped to screens.** The format has no screen scope (gap 13). Every
set is therefore offered on every screen, and Run checks 14 screens × 23 = **322 cases**
(60 in WO4).

## The checks

- **`validate`:** "Validation passed: 0 errors, 0 warnings."
- **`generate`:** 21 files (eight new screen units). A second run reports all 21 `unchanged`,
  and `generate --check` exits 0.
- **Compile:** the harness reports **0 warnings** (`-Wall -Wextra -Wpedantic`) for all nine
  widgets.

### Parity, system screens

Each set was compared at every 1 s over 0–59 s and every 50 ms over 0–1 s, which covers
Loading's 600 ms progress animation. `sleeping-bounced` was compared at 60.1–119 s, after the
reference's first bounce. Log: `tmp/parity/wo5-system.txt`.

| Screen | Set | Frames | Raw at t = 0 | Largest raw | Unexplained |
|---|---|---|---|---|---|
| Diagnostic | (none) | 79 | 16 | 16 | **0** (corner boxes) |
| Splash | splash, splash-notice | 79 each | 0 | 0 | **0** |
| Loading | loading | 79 | 0 | 0 | **0** |
| Message | message-comms-error, message-auth-error | 79 each | 0 | 0 | **0** |
| Sleeping | sleeping | 79 | 0 | 0 | **0** |
| Sleeping | sleeping-bounced (60.1–119 s) | 61 | 0 | 0 | **0** |
| Wizard | wizard, wizard-no-ip | 79 each | 0 | 0 | **0** |
| Help | help | 79 | 0 | 0 | **0** |
| Firmware update | warning, downloading, failed | 79 each | 0 | 0 | **0** |

The seven firmware-reference screens are at **raw 0**: pixel-identical to the firmware's own
drawing code, the animations included.

### Parity, departures screens (re-run after the shared changes)

Each set was compared at 90 times: every 1 s over 0–59 s, the page turns, and WO2's
animation times. Log: `tmp/parity/wo5-departures.txt`.

| Screen | Sets | Raw at t = 0 | Unexplained |
|---|---|---|---|
| Default | 5 NR sets | 25 (font height); 236 on no-services | **0** |
| Gadec | 5 NR sets | 0; 211 on no-services | **0** |
| Replica | 5 NR sets | 25; 236 on no-services | **0** |
| SWR | 5 NR sets | 50 (font height, "Plat"); 2 on `man`; 193 on no-services | **0** |
| TfL | tflBoard, -no-services | 1163, 917 | **0** |
| Bus | busBoard, -no-services | 892, 681 | **0** |

The raw counts rose against WO2–WO4 because the widgets now draw in the firmware's font height
rather than layoutsim's. These are the `font-height-all` entries, backed by `line-height-text`.

## The expected-difference lists (new in WO5)

| Screen | Entry | Cause | Pixels | Justification | Probe |
|---|---|---|---|---|---|
| Default, Replica, TfL, Bus | `font-height-all` (weather icon) | firmware | 25 / 25 / 26 / 26 | `displayManager.cpp:100` `setFontRefHeightAll()`; layoutsim sets only `setFontPosTop()` (`tools/layoutsim/src/main.cpp:111`). The icon is drawn at the box's top (`weatherWidget.cpp:79`) | `line-height-text` |
| SWR | `font-height-all` (platform number) | firmware | 48 | the same; the label centres by ascent − descent (`labelWidget.cpp:78`) | `line-height-text` |
| SWR | `font-height-all` (formation) | firmware | up to 200, in facilities mode | the same; the icons are drawn with a y offset of 8 (`trainFormationWidget.cpp:150`) | `line-height-text` |
| Diagnostic | `corner-boxes-filled` (4 regions) | firmware | 16 | `gen_layout_cpp.py:208-212`: a box with no `isFilled` becomes `drawBox()`; layoutsim draws a frame (`layoutParser.hpp:236`) | `diagnostic-frames` |

All earlier entries now name their probes; the table is in the probe section above. **The
Diagnostic corner-box case from the owner's ruling is met.**

## Legacy quirks matched (new in WO5; quirks 1–31 still apply)

| # | Quirk | Legacy source | What fixing it would change |
|---|---|---|---|
| 32 | The message title buffer is 32 bytes, so the firmware update's title prints "A new version of the Departures" | `messageBoard.hpp:39` | The whole sentence would show (it would need a wider box or two lines) |
| 33 | The message board's fourth line is drawn at y 68, below the panel, so it never shows. The firmware update warning and the auth error both put text there | `messageBoard.cpp` `render()` | The line would be visible |
| 34 | The third line's clip runs to y + h − 1 = 67, so its row 63 shows. Matched through `box_height` | `drawingPrimitives.cpp:139` | — |
| 35 | The progress bar is meant to be a checkerboard, but the draw colour stays 1, so both rows fill | `progressBarWidget.cpp:191-192` | A dotted bar |
| 36 | The build line shows `__DATE__ " " __TIME__`, never the build serial: `#ifdef BUILD_TIME` tests a macro, but `BUILD_TIME` is a variable (`src/buildTime.hpp:17`) | `displayManager.cpp:318` | The serial (`B20261202…-hash`) would show |
| 37 | The firmware update board is never given its context, and its constructor leaves the pointer unset. While downloading, `if (context)` reads whatever the heap held. The reference assumes zeroed memory (no build line) | `displayManager.cpp:398-403`, `firmwareUpdateBoard.cpp:156` | Defined behaviour. Downloading would show the build line |
| 38 | The wizard's stage counter advances every 8 s, but nothing draws by stage | `wizardBoard.cpp:69` | — (dead code) |
| 39 | The sleep clock first moves after 60 s, to `random(20)`, `random(10)` | `sleepingBoard.cpp:76` | — |
| 40 | No firmware code calls `setWarningIcon()`, so the "}" warning glyph never shows | `messageBoard.cpp` | — (`message-auth-error` exercises it anyway) |
| 41 | No caller sets the splash notice | `splashBoard.cpp` | — (`splash-notice` exercises it) |
| 42 | The help board keeps the callers' line pointers, not copies | `helpBoard.cpp:48` | — (safe today: the strings are static or outlive the frame) |

## The designer check (headless)

Port **5410**, `--no-open`, served from the `tmp/u8g2gl-tree/` copy (as in WO2–WO4), driven by
the designer's own Playwright, then stopped: nothing listens on 5410. The script is
`tmp/designer-check.mjs` and the log is `tmp/designer/wo5-designer-check.txt`.

- **Each screen with each set:** 14 screens × 23 (no set + 22 sets) = **322 canvases**, with
  **0 Problems**. Screenshots: `tmp/designer/wo5-<screen>-set-<set>.png`.
- **Run:** **"✓ parity · 322 cases"**. Screenshot: `tmp/designer/wo5-run-verdict.png`.
- **Widget context:**
  - `wd_progress_bar` lists its two usages, on Loading and Firmware update;
  - `wd_text` lists 38.

  Screenshots: `tmp/designer/wo5-widget-<name>.png`.

## Stage 3 gap report: new since stage 2

| # | Gap | Screens | Class | Severity | Workaround in DB-1 |
|---|---|---|---|---|---|
| 2 | **Withdrawn.** U8G2GL's all-glyph font height is the firmware's own (`displayManager.cpp:100`) | — | — | — | The widgets now use it. The built-ins `u8g2gl_label` and `u8g2gl_clock` draw in the firmware's height after all |
| 14 | Bound geometry is relative to its container, and an element's own x/y do not offset it. A position that a subject moves from a non-zero origin needs a container at that origin | Sleeping | schema (owner) | low | A container per bound pair (time, date) |
| 15 | `u8g2gl_progress_bar` always frames its box and stipples inside it; it has no unframed bar | Loading, Firmware update | runtime | low | `wd_progress_bar` |
| 16 | `<xbm src>`, like `<bdf src>`, reads only inside the project | Splash | owner (asset policy, as gap 5) | low | `assets/gadeclogo.xbm`, a copy with a refresh note |

**Gap 1 (off-panel geometry) grew** to four widgets with `box_height` and one omitted element
(Message's fourth line). **Gap 13 (sets not scoped to screens)** costs 322 Run cases.

No schema change was needed. Nothing blocked WO5.

## What changes WO6's shape (REPLICATION.md)

- **Two references.** WO6 can describe two references: layoutsim, for the six departures
  screens and Diagnostic; and the firmware reference, for the seven others.
- **Converting firmware-cause entries.** The firmware reference could also take the departures
  boards, though it would need their data sources stubbed. That would turn most
  `firmware`-cause entries into raw 0 against the firmware itself.
- **The stage 1/2 font-height correction.** It belongs in REPLICATION.md as a lesson: a layoutsim
  match is not a firmware match until the reference is checked against the firmware's own setup
  code.
- **The quirks.** 42 are listed for the owner, across WO2–WO5.
