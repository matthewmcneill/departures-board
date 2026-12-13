<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# The departures board in U8G2GL: an exemplar

This is the departures board (Gadec's design, on a 256×64 SSD1322 OLED) rebuilt as a U8G2GL
project in `uidesign/u8g2gl/`, and checked pixel by pixel, frame by frame, against the firmware.
It is written for someone deciding whether U8G2GL suits their own panel: what the board needed,
how much of it the library expresses as layout, what still takes C++, and what the library had to
grow to get there.

It was done in two stages:
- **DB-1** replicated all 14 screens exactly, quirks included, with every widget a C++ port of
  its legacy widget (the stage reports are `WO1-REPORT.md` to `WO5-REPORT.md`).
- **DB-2** then moved each widget as far down the ladder below as it would go, adding to U8G2GL
  what a widget lacked rather than working round it (additions A1–A14, section 3), fixed the
  quirks the owner chose to fix, and wrote down the interfaces the display expects.

## 1. The board, and the ladder

The board shows departures from National Rail (four layouts: Default, Gadec, Replica, SWR), TfL
and bus sources, and eight system screens (splash, loading, message, sleeping, wizard, help,
firmware update, diagnostic). The departures screens are a header (station, filters, weather,
WiFi, clock), a first-service row, a paged list of services, a message line and, on SWR, a
train formation.

**The ladder.** Each widget goes as low as it can:

1. **Layout only:** a `<view>` of built-ins (labels, glyphs, bars, boxes, containers), no C++.
2. **Layout + C++:** a `<view>` that draws, and a small class that only decides: what to show,
   where, when. The class holds no drawing code.
3. **C++ only:** a class that draws, for structure a static view cannot express.

A widget that needed C++ only because a built-in lacked a feature got the feature in U8G2GL
instead (section 3).

| Rung | Widget | Why this rung |
|---|---|---|
| Layout only | `wd_weather` | Two glyph tables (day, night) choose the icon by `weather_condition` and hide by `weather_is_night`: binding expresses it all |
| Layout only | `wd_progress_bar` | A label above an unframed 2 px bar, both bound through `type="subject"` props |
| Layout only (built-in) | the text, the clock | `u8g2gl_label` and `u8g2gl_clock` do what `wd_text` and `wd_clock` did, so those widgets are gone |
| Layout + C++ | `wd_wifi_status` | The level glyph and the cross are layout; the blink (steady 30 s after disconnecting, then blinking) is time-dependent state |
| Layout + C++ | `wd_location_filters` | Two labels; the split between them depends on the name's measured width, which a layout cannot express ([D-7]: no run-time layout) |
| Layout + C++ | `wd_message_carousel` | One scrolling label; which message comes next, and when, is a sequence over run-time data |
| Layout + C++ | `wd_service_list` | Three row slots of five labels; how many rows, which row is in which slot and the paging are run-time data |
| C++ only | `wd_train_formation` | A variable coach count, a mode machine and pixel arithmetic: a `<view>` can say "three carriages", not "N carriages" (design_spec §6.5) |

## 2. Each widget, before and after

**C++ lines** are counted as DB-2 has counted them throughout: the `.cpp` and `.hpp` lines after
each file's leading header comment, blank lines included.

| Widget | DB-1: C++ lines, drawing | DB-2: what is layout | DB-2: what the class does | DB-2 C++ lines |
|---|---|---|---|---|
| `wd_text` | 81; drew through `db_legacy`'s port of `drawText()` | Replaced by `u8g2gl_label` (`valign` A1, `align`, `long_mode="dots"` A4/A14) with the `board_text` style | — | 0 |
| `wd_clock` | 177; drew digits, secondary font, colon | Replaced by `u8g2gl_clock`: every clock states its `align`; Gadec's and Replica's boxes hold the whole time | — | 0 |
| `wd_progress_bar` | 158; drew the text and the bar | A label (centred, `dots`) over an unframed solid 2 px `u8g2gl_progress_bar` (A2) | — (layout only) | 0 |
| `wd_weather` | 126; chose and drew the icon | Two `u8g2gl_glyph`s, day table `" ACEFGHI"`, night `" BDEFGHI"`, indexed by `weather_condition` (A6, A7), hidden by `weather_is_night` | — (layout only) | 0 |
| `wd_wifi_status` | 117; read the radio's RSSI, drew the level or the cross | The level glyph (`"01234"`) and the cross, bound to `wifi_signal` and `wifi_connected` through generated bindings (A5, A7) | The setters and the blink timer, with its own flag (quirk 14) | 81 |
| `wd_location_filters` | 156; measured and drew both texts, scrolled the filters | The name (`dots`) and the filters (`scroll_circular`) labels, bound to `station_name` and `station_filters` (A5) | Measures the name (its width + 4 px, at most 60% of the box) and sets the two labels' boxes, in `render()` so a change shows on the same frame | 82 |
| `wd_message_pool` → `wd_message_carousel` | 304; held pools of messages, drew and scrolled them | One `scroll_circular` label; the messages are `<data>` rows (A10) | Holds the messages and the interleaved text; on the label's `SCROLL_CYCLE` event (A8) shows the next, through `refresh_text()` (A11) | 141 |
| `wd_service_list` | 276; drew every cell of every visible row through `drawText()` | A fixed pool of three row slots, each a container of five labels (`dots`); the columns are `<column>` static children (A12); the rows `<data>` (A10) | Lays the cells out from the columns once, fills the slots from the rows, and moves **only the slots** to page a row at a time; the labels follow their slot (A13). No drawing | 324 |
| `wd_train_formation` | 210; drew coaches, gauges, icons | — (C++ only) | Draws with U8G2 directly, clipped by `u8g2gl_nested_clip` (A3); icons cycle every 1.5 s (quirk 11); one coach width for the marquee and the drawing (quirk 12) | 239 |
| `db_legacy/` | 140; the shared port of the legacy `drawText()` | — | Deleted (DB-2 WO5b) | 0 |
| **Total** | **1,745**; all nine widgets drew | | **one** widget draws | **867** |

Every DB-1 widget drew; in DB-2 only the train formation does. The service list is the one widget
whose C++ did not shrink (276 → 324): placing 18 elements takes more code than drawing rows did.
Before A13 it was 331, because the class moved each slot and its five labels one by one; with A13
it moves the slot alone, from `commit()` and from `tick()`, both of which run inside the screen's
tree (the generated facade opens it, as `tick()` does).

## 3. What DB-2 added to U8G2GL

Each addition was found by a widget that could not climb the ladder without it, approved by the
owner before its work order, and built and tested in U8G2GL with its own fixtures (no
departures-board content enters the MIT library).

| # | Addition | Kind | Needed by |
|---|---|---|---|
| A1 | `valign="top\|center\|bottom"` on the label, a style property | schema, additive | `wd_text`: the board's text sits at the top of its box |
| A2 | `frame="true\|false"` on the progress bar | schema, additive | `wd_progress_bar`: an unframed 2 px fill |
| A3 | A clip read/restore API (`u8g2gl_nested_clip`) | runtime | `wd_train_formation` (and the list in DB-1): widgets read `u8g2_t`'s clip directly |
| A4 | The label's `dots` keeps whole glyphs and aligns the shortened text | runtime | the list's cells, every shortened label |
| A5 | Generated bindings for a widget prop (`prop=` on `<bind>`) | generator | `wd_wifi_status`, `wd_location_filters`, `wd_message_carousel` |
| A6 | Enum subjects | schema, additive | `wd_weather`: `weather_condition` |
| A7 | A glyph chosen by a subject (`glyphs`, `bind_index`) | schema, additive | `wd_weather`, `wd_wifi_status` |
| A8 | Widget events bubbled to the class (`SCROLL_CYCLE`, the clock's minute, the bar's completion) | runtime | `wd_message_carousel`: move on when a message finishes |
| A9 | The designer edits `<bind>` and flag conditions | designer | the icons' and lists' conditions (the owner's rule: no XML-only capability) |
| A10 | `<data>` on a layout + C++ widget | validator | `wd_message_carousel`, `wd_service_list` |
| A11 | A public label refresh (`refresh_text()`) | runtime | the carousel and the list: a row rewritten in place |
| A12 | Static children (`<column>`) on a layout + C++ widget | validator | `wd_service_list` |
| A13 | Moving a container moves its contents; facades and each screen's `tick()` open their screen's tree | runtime, generator | `wd_service_list`: the slot moves, its labels follow |
| A14 | The label measures text as drawn (the advances of every glyph but the last, plus the last glyph's offset and width) | runtime | `wd_service_list`: TfL's 16 px column showed "..." where "1..." fits |

**No schema version change** was needed: every schema addition was additive and 0.7 was
unreleased. DB-2 ends against U8G2GL runtime 0.25.0, CLI 0.40.0, schema 0.7.

**Still open in U8G2GL** after DB-2 (none blocks the board): the button, clock, progress bar and
the designer bridge's `measureText` still measure with `getUTF8Width()`, not A14's drawn extent;
a subject set while its screen is not shown still moves a container alone if its binding reaches a
class setter that moves one (design_spec §7.1); and Q-16, a container with a bound position may
hold no children.

## 4. The interfaces

**The rule:** widgets take display-level values; translating a provider's vocabulary is the
application's data layer's job. The weather widget takes `weather_condition` (an enum) and
`weather_is_night`, not OpenWeather's condition codes; the WiFi widget takes `wifi_connected`
and `wifi_signal` (0–4), not dBm; the list takes rows of text cells, not trains or buses; the
carousel takes messages in the order to show them, not the legacy pools. Each widget knows neither
the source nor its encoding.

[INTERFACES.md](INTERFACES.md) is the contract: every subject and row the display reads, its type
and range, who publishes it, the translation tables, and the board-code behaviour the data layer
must reproduce (row 0's split and via, the attribution each cycle, TfL's "1 min", the build
serial, the firmware update's states). `tools/samples/convert-mock.mjs` and
`tools/samples/system-sets.mjs` play the data layer for the sample sets, so the sets are worked
examples of it.

## 5. Parity

### The owner's rule

Two rulings decide what "the same" means:
- **Match the firmware.** Where the two references (below) disagree, the firmware (its source in
  `modules/displayManager/`) is right.
- **Not pixel-perfect** (DB-2): "Don't assume that the original one we are replicating is
  completely accurate and perfect … our implementation will be cleaner and more symmetric." Where
  a built-in differs from the board only by a pixel accident, the built-in wins and the difference
  is recorded as an expected entry, not reproduced.

So nothing is unexplained: every differing pixel is either identical, or inside an expected entry
that names its cause, and a broad entry is backed by a committed probe that removes the
difference and shows everything else at parity.

| Screens | Reference |
|---|---|
| National Rail Default, Gadec, Replica, SWR; TfL; Bus; Diagnostic | **layoutsim**, the repository's Wasm renderer of the layout JSON, with its mock data |
| Splash, Loading, Message, Sleeping, Wizard, Help, Firmware update | **The firmware reference** (`tools/parity/firmware-ref/`): the legacy boards' own C++, compiled unmodified with stubs |

### How to run it

From the repository root, with U8G2GL's managed Emscripten (U8G2GL's own
`scripts/with-toolchain.mjs` selects it; nothing needs sourcing):

```bash
node ../U8G2GL-db2wo6/scripts/with-toolchain.mjs \
    node uidesign/u8g2gl/tools/parity/parity.mjs --all --u8g2gl ../U8G2GL-db2wo6
```

`--u8g2gl` is a U8G2GL tree whose CLI is built. With its builds current the run takes about a
minute. It builds layoutsim and the firmware reference if they are missing, runs every screen with
each of its own board's sets, then every probe, and exits 2 if anything is not at parity.
`tools/parity/README.md` covers single runs, probes and time windows.

### The final run

2026-12-13, against U8G2GL runtime 0.25.0, CLI 0.40.0, at the end of DB-2 WO6b (without the five
`U8G2GL_OFF_PANEL` warnings the harness build prints each time):

```
screen            set                              compared  skipped  max raw  max unexplained  verdict
nr_default        nationalRailBoard                      90        0     1193                0  PARITY
nr_default        man                                    90        0     1059                0  PARITY
nr_default        nationalRailBoard-no-services          90        0      973                0  PARITY
nr_default        nationalRailBoard-disruption           90        0     1217                0  PARITY
nr_default        nationalRailBoard-long-filters         90        0     1410                0  PARITY
nr_gadec          nationalRailBoard                      90        0     1001                0  PARITY
nr_gadec          man                                    90        0      869                0  PARITY
nr_gadec          nationalRailBoard-no-services          90        0      943                0  PARITY
nr_gadec          nationalRailBoard-disruption           90        0     1019                0  PARITY
nr_gadec          nationalRailBoard-long-filters         90        0     1373                0  PARITY
nr_replica        nationalRailBoard                      90        0     1047                0  PARITY
nr_replica        man                                    90        0      915                0  PARITY
nr_replica        nationalRailBoard-no-services          90        0      969                0  PARITY
nr_replica        nationalRailBoard-disruption           90        0     1068                0  PARITY
nr_replica        nationalRailBoard-long-filters         90        0     1337                0  PARITY
nr_swr            nationalRailBoard                      90        0     1425                0  PARITY
nr_swr            man                                    90        0     1045                0  PARITY
nr_swr            nationalRailBoard-no-services          90        0      828                0  PARITY
nr_swr            nationalRailBoard-disruption           90        0     1420                0  PARITY
nr_swr            nationalRailBoard-long-filters         90        0     1425                0  PARITY
tfl_default       tflBoard                               88        0     1203                0  PARITY
tfl_default       tflBoard-no-services                   88        0      949                0  PARITY
bus_default       busBoard                               88        0      896                0  PARITY
bus_default       busBoard-no-services                   88        0      685                0  PARITY
diagnostic        (none)                                 62        0       16                0  PARITY
splash            splash                                 80        0        0                0  PARITY
splash            splash-notice                          80        0        8                0  PARITY
loading           loading                                80        0        0                0  PARITY
message           message-comms-error                    80        0        0                0  PARITY
message           message-auth-error                     80        0        0                0  PARITY
sleeping          sleeping                               60        0        0                0  PARITY
sleeping          sleeping-bounced                       60        0        0                0  PARITY
wizard            wizard                                 80        0        5                0  PARITY
wizard            wizard-no-ip                           80        0        5                0  PARITY
help              help                                   80        0       25                0  PARITY
firmware_update   firmware-update-warning                80        0        2                0  PARITY
firmware_update   firmware-update-downloading            80        0      390                0  PARITY
firmware_update   firmware-update-failed                 80        0        3                0  PARITY
firmware_update   firmware-update-success                80        0       10                0  PARITY
ALL: 39 comparison(s), 3294 compared frame(s), 0 unexplained; 21 probe(s), 1238 frame(s), all at PARITY
```

All 21 probes are at parity: `bus-credit`, `bus-mech`, `clock-box-quirk-21`,
`diagnostic-frames`, `formation-fit`, `formation-icons-quirk-11`, `formation-marquee`,
`gadec-boxes-quirk-43`, `line-height-text`, `list-paging-quirk-4`, `marquee-cadence`,
`no-services-*` (six), `plat-box-quirk-23`, `tfl-credit`, `tfl-mech`, `wifi-blink`.
`validate` passes with the five known `U8G2GL_OFF_PANEL` warnings (SWR's list and clock, Default's
message line, the third message line on Message and Firmware update).

"Max raw" is large on the departures screens because the built-ins differ from the board
deliberately (the marquee speed, flush right alignment, the attribution); "max unexplained" is what
counts. **Time windows:** `sleeping` is valid for 0–59.999 s and `sleeping-bounced` for
60.001–119.999 s (`tools/parity/windows.json`); a time outside a set's window is skipped, never
judged.

### The remaining expected entries, by cause

Each entry is in `tools/parity/expected/<screen>.json` with its firmware line.

**The reference differs from the firmware** (U8G2GL matches the firmware; each backed by a probe):

| Entry | Screens | What | Probe |
|---|---|---|---|
| `font-height-all` | Default, Replica, SWR, TfL, Bus | The firmware draws text in the all-glyph font height; layoutsim in U8G2's default | `line-height-text` |
| `no-services-label` | the six departures screens | The board shows the no-data label with no services; layoutsim never runs board code | `no-services-*` |
| `attribution-first` | TfL, Bus | The board shows the attribution first; layoutsim starts with the first message | `tfl-credit`, `bus-credit` |
| `board-columns` | TfL, Bus | The boards' own four cells, not layoutsim's five | `tfl-mech`, `bus-mech` |
| `corner-boxes-filled` | Diagnostic | The firmware fills the corner boxes | `diagnostic-frames` |

**A quirk the owner chose to fix, or a pixel accident the built-in drops:**

| Entry | Screens | What | Probe |
|---|---|---|---|
| `marquee` | the departures screens | Quirk 7, fixed: the built-in scrolls at an exact 25 px/s; the board's speed depends on its frame rate | `marquee-cadence`, `tfl-credit`, `bus-credit` |
| `formation-icons-cycle` | SWR | Quirk 11, fixed: the facility icons cycle every 1.5 s | `formation-icons-quirk-11` |
| `no-data-alone` | SWR | Quirk 25, fixed: with no services only the no-data label shows | `no-services-nr_swr` |
| `build-line-downloading` | Firmware update | Quirk 37, fixed: the build line while downloading | none (one 11 px row of text, one set) |
| `cell-right-flush`, `clock-right-flush` | NR screens | Quirks 6 and 17, dropped: right-aligned text ends flush with its box, not 1 px short | none (the right-aligned column only) |
| `zero-width-first-column` | Gadec, Replica | Quirk 26, kept: a 0-wide column hides its cell whole | none |

**U8G2GL's built-ins, where they are cleaner than the board:**

| Entry | Screens | What |
|---|---|---|
| `box-last-column`, `box-last-row` | most screens | A label is clipped to its whole box, so its last column and row draw (quirk 5: the board's clip was 1 px short) |
| `dots-shortening` | SWR | A4: the label keeps the longest prefix whose width with "..." fits, so "Alderley Ed..." is whole; the board drew "Alderley Edg..." and clipped the dots |

Centred text matches the board: U8G2GL centres a text's lit pixels (from the first glyph's left bearing to its last lit column), as U8G2's balanced width did, so a centred '11' or '10th' sits where the board drew it.

DB-2 WO6b also re-baselined the probes for A14: the TfL/Bus probes' `dots-shortening` entry for
the 16 px ordinal column is gone ("1..." now fits, as the board drew it), and Bus's 25 px column
now fits "11:..." where the board drew "11..." (`dots-drawn-extent`, in the probes that use
layoutsim's cells).

## 6. The quirks

The legacy code's surprises, numbered as in the DB-1 reports, each with its final mark: **fixed**
(the screens or a built-in now do it right), **kept** (it is the look), **contract** (the fix is the
application's data layer, written in [INTERFACES.md](INTERFACES.md) and shown in the sample sets),
**doesn't matter** (whatever the simplest U8G2GL build gives), or **open**.

| # | Quirk | Source | Mark |
|---|---|---|---|
| 1 | The list's dwell timer uses 0 as "unset" | `serviceListWidget.cpp:191` | doesn't matter (the class keeps it) |
| 2 | Rows are pitched at 13 px whatever the font | `serviceListWidget.cpp:179` | kept |
| 3 | One extra row drawn during a row scroll, not the sweep | `serviceListWidget.cpp:272` | doesn't matter |
| 4 | A cell's clip is the widget's height, so a scrolling row draws over the footer | `drawingPrimitives.cpp:138-139` | fixed, WO5b (the tree clips the slots; probe `list-paging-quirk-4`) |
| 5 | Clips are 1 px short, so a box's last column and row never draw | `drawingPrimitives.cpp:138` | doesn't matter (the built-ins draw them) |
| 6 | Right-aligned text ends 1 px short | `drawingPrimitives.cpp:128` | doesn't matter (dropped, WO2b) |
| 7 | Marquee speed depends on the loop's rate | `scrollingTextWidget.cpp:108` | fixed, WO4b |
| 8 | The interleaved message shows twice after the last pool message | `scrollingMessagePoolWidget.cpp:77, 112` | doesn't matter (strict alternation, WO4b) |
| 9 | Messages measured with `getStrWidth()`, not UTF-8 | `scrollingTextWidget.cpp:125, 163` | fixed, WO4b |
| 10 | Filters wrap 20 px past their end, messages 30 | `locationAndFiltersWidget.cpp:100` | doesn't matter (the built-in's 30 px) |
| 11 | The formation's icons never cycle | `trainFormationWidget.cpp:148` | fixed, WO5b |
| 12 | The formation's marquee test and drawing use different widths | `trainFormationWidget.cpp:84` | fixed, WO5b |
| 13 | The nose rises 3 px above the body; the marquee clip is 1 px wide | `trainFormationWidget.cpp:97, 111` | kept |
| 14 | The WiFi disconnect timer uses 0 as "unset" | `wifiStatusWidget.cpp:65` | fixed, WO3b |
| 15 | Default's message box runs off the panel | `layoutDefault.json` | doesn't matter |
| 16 | The colon blinks from t = 0 | `clockWidget.cpp:64` | doesn't matter |
| 17 | A right-aligned clock ends 1 px short | `clockWidget.cpp:161` | doesn't matter (dropped, WO2b) |
| 18 | The seconds sit on their box's bottom | `clockWidget.cpp:175` | doesn't matter |
| 19 | Vertical centring can go above the box | `clockWidget.cpp:168` | doesn't matter |
| 20 | The seconds' colon never blinks | `clockWidget.cpp:205` | kept |
| 21 | Gadec's and Replica's last seconds digit lies past its box | `clockWidget.cpp` | fixed, WO2b (wider boxes) |
| 22 | Gadec's clock alignment is never initialised | `clockWidget.hpp:47` | fixed, WO2b |
| 23 | SWR's "Plat" has its "t" clipped | `layoutSWR.json` | fixed, WO2b |
| 24 | SWR's list and clock run off the panel | `layoutSWR.json` | doesn't matter |
| 25 | SWR's message line and no-data label share a box and both draw | `layoutSWR.json`, `NationalRailBoard::render()` | **fixed, WO6b** (the screen hides the message line with no services) |
| 26 | One-row NatRailSmall9 lists keep the 13 px pitch; 0-wide columns hide cells | `serviceListWidget.cpp:179` | kept (whole since WO5b) |
| 27 | TfL's/Bus's credit line is shown once, never again | `tflBoard.cpp:88`, `busBoard.cpp:92` | **contract, WO6b** (the data layer lists it as the last message) |
| 28 | TfL's and Bus's clock alignment is never initialised | `clockWidget.hpp:47` | fixed, WO2b |
| 29 | TfL's/Bus's no-data box runs off the panel | the JSONs | doesn't matter |
| 30 | TfL writes "1 mins" | `tflDataSource.cpp:256` | **contract, WO6b** ("1 min") |
| 31 | TfL/Bus lists pitched at 13 | `serviceListWidget.cpp:179` | kept |
| 32 | The message title buffer is 32 bytes, so the update title is cut | `messageBoard.hpp:39` | **contract, WO6c** (`message_title` holds 47 bytes; the application publishes it whole; entry `title-whole`) |
| 33 | Success's restart line ("The board will restart in N seconds...") is cut by the panel. It is the third body line, at y 58, like Warning's "* DO NOT REMOVE ..." (DB-1's note said the fourth; `setContent()`'s fifth argument is line 3) | `firmwareUpdateBoard.cpp:172-175`, `messageBoard.cpp:86-92` | **fixed, WO6c** (the body lines at 35, 45, 55 in 9-row boxes; all three draw whole; entry `body-lines-whole`) |
| 34 | The third line reaches row 63 only through the clip | `drawingPrimitives.cpp:139` | doesn't matter |
| 35 | The "checkerboard" progress bar is solid | `progressBarWidget.cpp:191-192` | kept |
| 36 | The build line never shows the build serial (`#ifdef BUILD_TIME` tests a variable) | `displayManager.cpp:318`, `appContext.cpp:450` | **contract, WO6b** (`build_label` carries the serial) |
| 37 | The firmware update board is never given its context, so draws no build line | `displayManager.cpp:398-403` | **contract, WO6b** (the build line while downloading; entry `build-line-downloading`) |
| 38 | The wizard's stage counter draws nothing | `wizardBoard.cpp:69` | doesn't matter |
| 39 | The sleep clock first moves after 60 s | `sleepingBoard.cpp:76` | kept |
| 40 | Nothing calls `setWarningIcon()` | `messageBoard.cpp` | doesn't matter |
| 41 | Nothing sets the splash notice | `splashBoard.cpp` | doesn't matter |
| 42 | The help board keeps its callers' line pointers | `helpBoard.cpp:48` | kept |
| 43 | Gadec's list box overlaps its clock box | `layoutGadec.json` | fixed, WO5b (box sizes; probe `gadec-boxes-quirk-43`) |

## 7. The C++, DB-1 → DB-2

| | DB-1 | DB-2 |
|---|---|---|
| Widgets with C++ | 9, plus `db_legacy/` | 5 |
| Widgets that draw | 9 | 1 (`wd_train_formation`) |
| C++ lines | 1,745 | 867 |

By stage (DB-2's work orders): WO2b, the text, clock and progress bar, 416 → 0; WO3b, the icons,
243 → 81; WO4b, the header and message line, 460 → 223; WO5b, the list and formation, 626 → 570
(`db_legacy/` 140 → 0); WO6b, the list on A13, 331 → 324.

## 8. Lessons

- **A built-in that lacks a feature is cheaper to extend than to work round.** Every DB-2 addition
  is small and general, and each removed C++ from the board.
- **Prefer the clean behaviour over the legacy accident, and write the difference down.** Most
  remaining expected entries are U8G2GL being more regular than the board.
- **A container should carry its contents.** Without A13 the list class moved 18 elements by hand,
  and an application that committed rows while the screen was hidden would have split slots from
  their labels.
- **Measure text as it is drawn.** A width that counts a glyph's bearing twice moves centred text
  and refuses "..." that fits.
- **Broad expected entries need proof, and tight regions.** The TfL/Bus `dots-shortening` entry
  also hid quirk 26 in the `line-height-text` probe; removing it showed the difference, which now
  has its own entry.
- **Compile the real code when you can.** The firmware reference needed six small stubs and no
  change to legacy source, and makes the system screens' parity exact.
- **Timing is data.** Both sides get the same frame times, so every animation compares exactly.

## 9. What a real migration still needs

1. **The application code** that publishes the subjects and rows ([INTERFACES.md](INTERFACES.md)),
   with a `u8g2gl_wall_clock` for `clock_time`, in place of the legacy boards' drawing calls and
   `DisplayManager`'s screen switching. The firmware (`modules/`) is unchanged by DB-2.
2. **The foundation integration:** the U8G2GL runtime in `esp32-app-foundation` is held as a draft
   stack until cut-over.
3. **Hardware testing** on the SSD1322 panel: timing under the real loop, flash and RAM against
   the budget `generate` reports, the real data sources.
