<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# DB-1: the departures board, replicated in U8G2GL

DB-1 rebuilt every screen of the departures board (Gadec's design) as a U8G2GL project in
`uidesign/u8g2gl/`. It then checked every screen, pixel by pixel and frame by frame, against
the firmware. This is the summary. The work orders' reports (`WO1-REPORT.md` to
`WO5-REPORT.md`) have the detail.

## 1. The result

**All 14 screens draw the same pixels as the firmware**, at every time checked, with every
sample set. Every difference from the reference is listed, justified by a line of firmware
source, and backed by a committed probe.

| Screens | Reference | Why this reference |
|---|---|---|
| National Rail Default, Gadec, Replica, SWR; TfL; Bus; Diagnostic (7) | **layoutsim**, the repository's own Wasm renderer of the layout JSON, driven with layoutsim's mock data | These screens are layout JSON. layoutsim renders the JSON with the same widget code the firmware compiles |
| Splash, Loading, Message, Sleeping, Wizard, Help, Firmware update (7) | **The firmware reference** (`tools/parity/firmware-ref/`): the legacy boards' own C++, compiled unmodified with stubs | These boards have no layout JSON; they draw in C++, which layoutsim cannot run |

There are two references because neither covers everything. Where layoutsim and the firmware
disagree, the owner ruled **"Match the firmware"**. Those cases are expected differences, each
with its firmware line.

**The final check** is `parity.mjs --all`, run on 2026-12-02 (section 2):

| | Count | Result |
|---|---|---|
| Comparisons (screen × its board's sets) | 38 | all at parity |
| Compared frames | 3,214 | **0 unexplained** |
| Probes | 15 (551 frames) | **all at parity** |

The designer's own Run (firmware harness against its live canvas) gives **"✓ parity · 322
cases"** (WO5).

## 2. How to run it

From the repository root, with Emscripten 5.0.3 on PATH (layoutsim's own `tools/layoutsim/emsdk`
is that version):

```bash
source tools/layoutsim/emsdk/emsdk_env.sh
node uidesign/u8g2gl/tools/parity/parity.mjs --all \
    --u8g2gl ../U8G2GL-db1cli --u8g2 ../U8G2GL/extern/u8g2   # a built U8G2GL CLI; U8G2 at its pinned commit
```

With its builds current it takes **about 30 seconds** on this machine (the run below: 28 s
wall-clock). From cold, add a few minutes for the builds it makes first. It
- builds layoutsim and the firmware reference if they are missing (git-ignored outputs);
- builds the U8G2GL test-run harness;
- runs every screen with each of its own board's sets, then every probe;
- exits 2 if anything is not at parity.

`tools/parity/README.md` covers single runs (`--screen`, `--set`, `--t`), probes (`--probe`,
`--probes`) and time windows. The output of the final run:

```
screen            set                              compared  skipped  max raw  max unexplained  verdict
nr_default        nationalRailBoard                      90        0       25                0  PARITY
nr_default        man                                    90        0       25                0  PARITY
nr_default        nationalRailBoard-no-services          90        0      236                0  PARITY
nr_default        nationalRailBoard-disruption           90        0       25                0  PARITY
nr_default        nationalRailBoard-long-filters         90        0       25                0  PARITY
nr_gadec          nationalRailBoard                      90        0      120                0  PARITY
nr_gadec          man                                    90        0      137                0  PARITY
nr_gadec          nationalRailBoard-no-services          90        0      315                0  PARITY
nr_gadec          nationalRailBoard-disruption           90        0      120                0  PARITY
nr_gadec          nationalRailBoard-long-filters         90        0      120                0  PARITY
nr_replica        nationalRailBoard                      90        0      129                0  PARITY
nr_replica        man                                    90        0      129                0  PARITY
nr_replica        nationalRailBoard-no-services          90        0      340                0  PARITY
nr_replica        nationalRailBoard-disruption           90        0      129                0  PARITY
nr_replica        nationalRailBoard-long-filters         90        0      129                0  PARITY
nr_swr            nationalRailBoard                      90        0      291                0  PARITY
nr_swr            man                                    90        0       46                0  PARITY
nr_swr            nationalRailBoard-no-services          90        0      284                0  PARITY
nr_swr            nationalRailBoard-disruption           90        0      291                0  PARITY
nr_swr            nationalRailBoard-long-filters         90        0      291                0  PARITY
tfl_default       tflBoard                               88        0     1189                0  PARITY
tfl_default       tflBoard-no-services                   88        0      942                0  PARITY
bus_default       busBoard                               88        0      892                0  PARITY
bus_default       busBoard-no-services                   88        0      681                0  PARITY
diagnostic        (none)                                 62        0       16                0  PARITY
splash            splash                                 80        0        0                0  PARITY
splash            splash-notice                          80        0        0                0  PARITY
loading           loading                                80        0        0                0  PARITY
message           message-comms-error                    80        0        0                0  PARITY
message           message-auth-error                     80        0        0                0  PARITY
sleeping          sleeping                               60        0        0                0  PARITY
sleeping          sleeping-bounced                       60        0        0                0  PARITY
wizard            wizard                                 80        0        0                0  PARITY
wizard            wizard-no-ip                           80        0        0                0  PARITY
help              help                                   80        0        0                0  PARITY
firmware_update   firmware-update-warning                80        0        0                0  PARITY
firmware_update   firmware-update-downloading            80        0        0                0  PARITY
firmware_update   firmware-update-failed                 80        0        0                0  PARITY
probe bus-credit                      61 frame(s)  PARITY
probe bus-mech                        88 frame(s)  PARITY
probe clock-digits                    20 frame(s)  PARITY
probe diagnostic-frames                2 frame(s)  PARITY
probe formation-fit                   61 frame(s)  PARITY
probe formation-marquee               61 frame(s)  PARITY
probe line-height-text                30 frame(s)  PARITY
probe no-services-bus_default          4 frame(s)  PARITY
probe no-services-nr_default           4 frame(s)  PARITY
probe no-services-nr_gadec             4 frame(s)  PARITY
probe no-services-nr_replica           4 frame(s)  PARITY
probe no-services-nr_swr               4 frame(s)  PARITY
probe no-services-tfl_default          4 frame(s)  PARITY
probe tfl-credit                     116 frame(s)  PARITY
probe tfl-mech                        88 frame(s)  PARITY
ALL: 38 comparison(s), 3214 compared frame(s), 0 unexplained; 15 probe(s), 551 frame(s), all at PARITY; 0.5 min
exit 0 wall 28 s
```

**Time windows.** Two sets are valid only for part of a run, which `tools/parity/windows.json`
records:
- `sleeping` is the sleep clock before its first bounce, so 0–59.999 s;
- `sleeping-bounced` is the clock after it, so 60.001–119.999 s.

A time outside a set's window is skipped and reported as skipped, never as a mismatch.

## 3. What it took

### Widgets

All the widgets are U8G2GL C++ widgets in `widgets/`. Each one ports its legacy widget line
for line, quirks included, through one shared port of the legacy `drawText()`
(`widgets/db_legacy/`).

| Widget | Replaces | Why C++ |
|---|---|---|
| `wd_service_list` | serviceListWidget | A variable row count; paging with a dwell, a row scroll and a reset sweep |
| `wd_message_pool` | scrollingMessagePoolWidget + scrollingTextWidget | A carousel over pools with an interleaved message; a marquee measured at run time |
| `wd_location_filters` | locationAndFiltersWidget | The name/filters split depends on the name's measured width |
| `wd_weather` | weatherWidget | The condition → icon table is code |
| `wd_wifi_status` | wifiStatusWidget | A timed state machine (steady for 30 s after disconnecting, then blinking) |
| `wd_train_formation` | trainFormationWidget | A variable coach count, a mode machine, pixel arithmetic |
| `wd_clock` | clockWidget | Fixed digit columns, two fonts, and four placement differences from `u8g2gl_clock` |
| `wd_text` | labelWidget, layout `text` primitives, the system boards' `drawText()` | Top-aligned text and the board's clipping, which `u8g2gl_label` does not reproduce |
| `wd_progress_bar` | progressBarWidget | `u8g2gl_progress_bar` always frames its box; the board's bar is unframed and 2 px |

The built-ins are used where they match: `u8g2gl_line`, `u8g2gl_box`, `u8g2gl_xbm` (the
Gadec logo) and `u8g2gl_obj` containers. The fonts are the 12 legacy BDFs through `<bdf>`; their
compiled bytes equal the legacy `fonts.cpp`.

### What the application must set

These are the application-code side of a migration: what each legacy board does today in C++.
All of them are subjects in `globals.xml`, or rows through the generated facades.

| Area | Subjects (or rows) | Set by, today |
|---|---|---|
| Header | `station_name`, `station_filters` ("to X [Plat N]"), `clock_time` (via a `u8g2gl_wall_clock`) | the NR/TfL/Bus boards' `updateData()` |
| Status icons | `weather_available`, `weather_condition_id`, `weather_is_night`, `wifi_connected`, `wifi_rssi` | the weather client, WiFi |
| Services | rows of `row0` (the first service) and `services` (the rest); `has_services`; `no_data_text` ("Loading data..." before the first update) | `populateServices()`, `render()` |
| Messages | rows of `messages` (`pool`, `text`), in carousel order: a run of rows per pool, the pools in priority order (`prioritiseRss`); `first_service_calling` (calling points, "Last seen at", else the attribution) | the boards' `onActivate()`/`updateData()` |
| SWR | `platform` (the filter, else "A"); rows of `formation` | `updateData()` |
| Row 0's via | re-fill `row0` with the via text every 4 s | `NationalRailBoard::tick()` |
| Splash, Loading | `splash_notice`; `loading_heading`, `progress_text`, `progress_percent`, `build_label` ("Build: …") | `appContext` boot sequence |
| Message, Firmware update | `message_header`, `message_title`, `message_line_1`–`4`, `message_warning`, `firmware_downloading`; the sentences composed as the boards compose them | `getSystemBoard()`, the OTA callbacks |
| Help, Wizard | `help_title`, `help_line_1`–`5`; `wizard_join_line`, `wizard_browse_line` | `getSystemBoard()` |
| Sleeping | `sleep_time_text`, `sleep_date_text`, `sleep_offset_x`, `sleep_offset_y` (a new random offset every 60 s) | `SleepingBoard::tick()`/`render()` |
| Which screen | switching screens (a board, its error/help screens, the system screens) | `DisplayManager` |

`tools/samples/system-sets.mjs` shows, for each system state, exactly what the application
must compose.

### Row 0

The legacy board fills **both** list widgets with every service, and each widget's
`skipRows`/`maxRows` picks its part. In U8G2GL a collection's rows are each instance's own
storage. So **the application splits**: `row0` gets the first service and `services` gets
the rest. Feeding the whole list to a one-row instance would overflow its capacity. The split
is the same on all six departures screens.

## 4. The quirks

The legacy code's surprises are matched because "match the firmware" means matching them.
Here they are, numbered as in the reports, with a recommendation for each. **The owner
decides.**

| # | Quirk | Source | Fixing it would | Recommend |
|---|---|---|---|---|
| 1 | The service list's dwell timer uses 0 as "unset", so a dwell started at t = 0 restarts a frame later | `serviceListWidget.cpp:191` | turn the first page ~17 ms sooner | doesn't matter |
| 2 | Rows are pitched at 13 px whatever the font | `serviceListWidget.cpp:179, 267, 291` | tighten the NatRailSmall9 lists (Gadec, Replica, SWR) | keep (it is the look) |
| 3 | One extra row is drawn during a row scroll but not during the reset sweep | `serviceListWidget.cpp:272` | nothing visible | doesn't matter |
| 4 | A cell's clip is the widget's height, so a scrolling row draws over the footer rule | `drawingPrimitives.cpp:138-139` | stop the overdraw mid-scroll | fix |
| 5 | Clips are written `x + w - 1` though U8G2's corner is exclusive, so a box's last column and row are never drawn | `drawingPrimitives.cpp:138` and the widgets | add one pixel inside each box | doesn't matter |
| 6 | Right-aligned text ends 1 px short of its box | `drawingPrimitives.cpp:128` | move the expected column 1 px | keep (deliberate) |
| 7 | Marquee speed depends on how often the loop runs (a pixel once 40 ms have passed) | `scrollingTextWidget.cpp:108`, `locationAndFiltersWidget.cpp` | give every device the same speed | fix |
| 8 | After the last pool message the interleaved message shows twice | `scrollingMessagePoolWidget.cpp:77, 112` | alternate strictly | doesn't matter |
| 9 | Messages are measured with `getStrWidth()`, not the UTF-8 width | `scrollingTextWidget.cpp:125, 163` | scroll non-ASCII messages their full length | fix |
| 10 | Filters wrap 20 px past their end, messages 30 | `locationAndFiltersWidget.cpp:100`, `scrollingTextWidget.cpp:103` | consistency only | doesn't matter |
| 11 | The formation's facility icon never cycles (`currentTickMs` is never advanced) | `trainFormationWidget.cpp:148` | cycle icons every 1.5 s, as intended | fix |
| 12 | The formation's marquee test (`tick()`) and drawing (`render()`) use different coach widths | `trainFormationWidget.cpp` `tick()` vs `:84` | make the marquee decision consistent | fix |
| 13 | The formation's nose rises 3 px above the body; the marquee clip is 1 px wider than the box | `trainFormationWidget.cpp:111, 97` | keep the nose in the body's band | keep (it is the look) |
| 14 | The WiFi disconnect timer uses 0 as "unset" | `wifiStatusWidget.cpp:65` | time a disconnection at t = 0 a frame sooner | doesn't matter |
| 15 | Default's message line box runs a row off the panel | `layoutDefault.json` | nothing visible | doesn't matter |
| 16 | The colon blinks from t = 0, not in step with the seconds | `clockWidget.cpp:64` | blink on the second | doesn't matter |
| 17 | A right-aligned clock ends 1 px short | `clockWidget.cpp:161` | move SWR's clock 1 px | keep |
| 18 | The seconds sit on their box's bottom, not the baseline | `clockWidget.cpp:175` | move SWR's seconds to the digits' baseline | doesn't matter |
| 19 | Vertical centring can go above the box | `clockWidget.cpp:168` | nothing on these layouts | doesn't matter |
| 20 | The seconds' colon never blinks | `clockWidget.cpp:205` | blink it too | keep |
| 21 | The clock draws unclipped; Gadec's and Replica's last seconds digit lies past its box | `clockWidget.cpp` render | cut the digit unless the boxes widen | fix (widen the layouts' clock boxes) |
| 22 | Gadec's clock alignment is never initialised | `clockWidget.hpp:47` | make it defined (left, as observed) | fix (undefined behaviour) |
| 23 | SWR's "Plat" (19 px) is centred in an 18 px box and its "t" clipped | `gen_layout_cpp.py:224`, `layoutSWR.json` | show the whole "t" | fix (widen the box) |
| 24 | SWR's list and clock boxes run off the panel | `layoutSWR.json` | nothing visible | doesn't matter |
| 25 | SWR's message line and no-data label share one box and both draw | `layoutSWR.json`, `NationalRailBoard::render()` | show only the label when there are no services | fix |
| 26 | One-row NatRailSmall9 lists keep the 13 px pitch; 0-width columns hide cells | `serviceListWidget.cpp:179`, the JSONs | (as 2) | keep |
| 27 | TfL's/Bus's credit line is shown once, then never again | `tflBoard.cpp:88`, `busBoard.cpp:92` | show it again each cycle | fix (attribution terms likely expect it) |
| 28 | TfL's and Bus's clock alignment is never initialised | `clockWidget.hpp:47` | make it defined | fix (undefined behaviour) |
| 29 | TfL's/Bus's no-data label box runs off the panel | the JSONs | nothing visible | doesn't matter |
| 30 | TfL writes "1 mins" | `tflDataSource.cpp:255-256` | read "1 min" | fix |
| 31 | TfL/Bus lists pitched at 13 | `serviceListWidget.cpp:179` | (as 2) | keep |
| 32 | The message title buffer is 32 bytes: the update title prints "A new version of the Departures" | `messageBoard.hpp:39` | show the sentence | fix |
| 33 | The message board's fourth line is drawn at y 68, below the panel. The firmware update's SUCCESS state puts "The board will restart in N seconds..." there, so it never shows. (WO5-REPORT.md says the warning and the auth error use it; they fill only three lines) | `messageBoard.cpp` `render()`, `firmwareUpdateBoard.cpp` `render()` | show four lines | fix |
| 34 | The third line reaches row 63 only through the `y + h - 1` clip | `drawingPrimitives.cpp:139` | — | doesn't matter |
| 35 | The "checkerboard" progress bar is solid (the draw colour stays 1) | `progressBarWidget.cpp:191-192` | a dotted bar | keep (solid reads better) |
| 36 | The build line shows `__DATE__ __TIME__`, never the build serial (`#ifdef BUILD_TIME` tests a variable) | `displayManager.cpp:318` | show the serial | fix |
| 37 | The firmware update board's context is never set and never initialised | `displayManager.cpp:398-403`, `firmwareUpdateBoard.cpp:156` | defined behaviour; a build line while downloading | fix (undefined behaviour) |
| 38 | The wizard's stage counter cycles but draws nothing | `wizardBoard.cpp:69` | — | doesn't matter (dead code) |
| 39 | The sleep clock first moves after 60 s | `sleepingBoard.cpp:76` | — | keep |
| 40 | Nothing calls `setWarningIcon()` | `messageBoard.cpp` | — | doesn't matter |
| 41 | Nothing sets the splash notice | `splashBoard.cpp` | — | doesn't matter |
| 42 | The help board keeps its callers' line pointers | `helpBoard.cpp:48` | copies | keep (safe today) |

## 5. The gaps in U8G2GL

Every gap found, across the three stages. **No schema change was needed, and nothing
blocked the work.** The PA's draft plan **DB1-GAPS** covers gaps **1, 3 and 9**, the ones
that put workarounds into widget code.

| # | Gap | Screens | Class | Severity | Workaround in DB-1 |
|---|---|---|---|---|---|
| 1 | Geometry off the panel is refused; legacy layouts use it, and the box's height drives drawing | Default, SWR, TfL, Bus, Message | CLI (validator) | medium | heights cut at the panel, `box_height` in four widgets, Message's fourth line omitted |
| 2 | **Withdrawn.** Reported in stage 1 as "U8G2GL draws in the all-glyph font height, the firmware in 'text'". The firmware sets the all-glyph height itself (`displayManager.cpp:100`); it was layoutsim, the reference, that used 'text'. WO5 found it and moved the widgets to the firmware's setting | — | — | — | — |
| 3 | The test-run harness has no wall clock, so a time subject never advances in a run | every clock | CLI | medium | harness-cause expected entries, backed by `clock-digits` |
| 4 | No CLI command runs the test-run harness or renders a screen at given times | the harness | CLI | low | `parity.mjs` imports the CLI's `dist/` modules |
| 5 | `<bdf src>` must be inside the project; `validate` passes one outside that `generate` refuses | fonts | owner (asset policy) + CLI | medium | copies in `fonts/` with a refresh note |
| 6 | The design server and Run cannot be pointed at a U8G2 checkout | designer | CLI | low | served from a tree copy |
| 7 | A sample set fills only an element's one `<data>` | message lines | schema (owner) | low | one `<data>` with a `pool` field |
| 8 | No API to read and restore the clip | every DB-1 widget | runtime | low | the widgets read `u8g2_t`'s clip |
| 9 | Every element is clipped to its bounds; the firmware's clock draws past its box | Gadec, Replica | runtime | medium | `wd_clock` widens the clip itself |
| 10 | Collection widgets preview empty in the widget context; an unplaced widget only in a free frame | designer | designer (E-4b) | low | probes |
| 11 | The reference's own differences (no board code, primitives first, solid glyphs, `drawStr()` text, 'text' font height) | all | not U8G2GL | — | the firmware ruling, expected entries and probes |
| 12 | Board behaviour is application code (row 0, via, the interleaved message, platform "A", no-data text, screen switching) | departures | application | — | subjects and facades (section 3) |
| 13 | Sample sets are project-wide, not scoped to screens | all | designer / schema (owner) | low | none; Run checks 322 cases |
| 14 | Bound geometry is container-relative; an element's own x/y do not offset it | Sleeping | schema (owner) | low | a container per bound pair |
| 15 | `u8g2gl_progress_bar` has no unframed bar | Loading, Firmware update | runtime | low | `wd_progress_bar` |
| 16 | `<xbm src>` reads only inside the project | Splash | owner (as 5) | low | a copy in `assets/` |

## 6. Lessons

- **Check the reference against the firmware's own setup code.** Stages 1 and 2 matched
  layoutsim pixel for pixel, yet three elements were wrong for the firmware. The firmware's
  `DisplayManager::begin()` sets the all-glyph font height, and layoutsim does not. Only
  reading the firmware's setup code, while building the firmware reference in WO5, caught it.
  A reference is a claim about the firmware that has to be verified, not assumed.
- **Compile the real code when you can.** The firmware reference needed six small stubs and
  no change to legacy source. It found nothing wrong in U8G2GL and made the system screens'
  parity exact: raw 0, not "explained".
- **Broad expected entries need proof.** An entry that masks a whole list or message line at
  every time can hide anything. Each one now names a committed probe that removes the
  difference and shows the rest at parity, and the harness refuses the entry if that probe
  fails.
- **Port line for line, quirks included, then list them.** Matching first and fixing later
  keeps the comparison honest and gives the owner one decision table (section 4) instead of
  silent changes.
- **Timing is data.** The legacy widgets step once per loop call; the harness gives both sides
  the same frame times, so every animation compares exactly. Sets that exist only at some
  times need windows (section 2).
- **Where U8G2GL clips or validates more strictly than the legacy code**, a faithful port
  needs a workaround (`box_height`, the clock's clip). Those are the gaps worth fixing first
  (DB1-GAPS).

## 7. What a real migration still needs

1. **The application code** that sets the subjects and fills the rows (section 3). This
   replaces the legacy boards' drawing calls, the screen switching in `DisplayManager`, and the
   data plumbing into widgets, with a `u8g2gl_wall_clock` for `clock_time`.
2. **The foundation integration.** The U8G2GL runtime in `esp32-app-foundation` is held as a
   draft stack until cut-over (R10).
3. **Hardware testing** on the SSD1322 panel: timing under the real loop (quirk 7), flash and
   RAM against the budget `generate` reports, and the real data sources. DB-1 used no hardware
   and no live data.
4. **The owner's decisions:** the quirks (section 4) and the owner-class gaps (5, 7, 13, 14, 16).
