<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# DB-1 inventory: the legacy screens and widgets

What the U8G2GL project has to reproduce. Read from the layout JSON
(`modules/displayManager/boards/*/layouts/*.json`), the layout C++ generated from it
(`tools/layoutsim/scripts/gen_layout_cpp.py`, regenerated into `tmp/layouts/`), the board
`.cpp` files, the widgets (`modules/displayManager/widgets/`) and layoutsim
(`tools/layoutsim/src/`), at `myfork/main` @ `0d212df`.

**[BOARD]** marks behaviour that lives in board code rather than in a widget. Those are the
cases most likely to become gaps, because a U8G2GL screen holds widgets and bindings and
the board logic becomes application code that sets subjects and fills rows.

## Conventions every screen shares

- **Panel:** 256×64, SSD1322 (`U8G2_SSD1322_NHD_256X64_F_4W_HW_SPI`, `displayManager.hpp`).
- **Text origin:** `setFontPosTop()` and `setFontMode(1)` (transparent) globally
  (`displayManager.cpp`). Every widget's *y* is the top of the glyph box. U8G2GL's state
  guard also establishes font-position-top, so *y* means the same.
- **Draw order (firmware):** the widgets in JSON order, then the primitives
  (`gen_layout_cpp.py`'s `render()`). **layoutsim** draws the primitives first, then the
  widgets in its registry order (`generated_registry.hpp`), and does not call
  `setFontMode(1)`.
- **Two render paths.** A full `render()` on a board change, then
  `renderAnimationUpdate(ms)` every loop, which redraws only a changed widget's box and
  pushes it with `updateDisplayArea()`. U8G2GL redraws the full frame ([D-4]); the
  per-widget partial updates have no counterpart and need none, but a widget that relies on
  *not* being redrawn (the clock blanks its own box, others draw over what is there) must be
  checked.
- **Timing** is the caller's `millis()`, polled. Several widgets advance one step per call
  once a deadline passes (`if (now > last) { step; last = now + 40; }`), so their speed
  depends on how often they are called. U8G2GL schedules frames from deadlines.
- **Fonts** by legacy name; the U8G2GL names are in `globals.xml`.

| Legacy font | U8G2GL font | Glyphs | Used for |
|---|---|---|---|
| NatRailSmall9 | `natrail_small_9` | 0x20–0x7E, 0x80–0xB0 | NR header, messages, Gadec/Replica services, system text |
| NatRailTall12 | `natrail_tall_12` | 0x20–0x7E, 0x80 | NR row 0 and services, no-data label, headings |
| Underground10 | `underground_10` | 0x20–0x7E, 0x80–0x81 | TfL/Bus header; serviceList's default font |
| NatRailClockSmall7 | `natrail_clock_small_7` | 0–9 | clock seconds font (Default/TfL/Bus; unused in HH_MM) |
| NatRailClockLarge9 | `natrail_clock_large_9` | 0–9, `:` | Gadec/Replica clock, sleeping clock |
| UndergroundClock8 | `underground_clock_8` | space, 0–9, `:` | clockWidget's default font (Default/TfL/Bus clocks) |
| SWRClockHuge11 | `swr_clock_huge_11` | 0–9, `:` | SWR clock |
| SWRClockMega13 | `swr_clock_mega_13` | 0–9, `:`, `A` | SWR platform number |
| WeatherIcons11 / 16 | `weather_icons_11` / `_16` | `?`, `A`–`I` | weather icon (11 used) |
| WifiIcons11 | `wifi_icons_11` | `0`–`4`, `X` | wifi icon |
| FormationIcons7 | `formation_icons_7` | U+E001–E003 | formation facilities |
| u8g2_font_5x7_tr (U8G2) | builtin | — | formation coach numbers |

The plan counts 13 custom BDFs; the repository has **12**. The thirteenth font the boards
draw is U8G2's own `u8g2_font_5x7_tr`, declared as a `<builtin>`.

## The 14 screens

Geometry is x, y, w, h. Columns are width/alignment (L, C, R). "rows/page" is
`h / 13`: the service list's row pitch is a hard-coded 13 px whatever the font.

### 1. National Rail — Default (`layoutDefault.json`)

| Element | Legacy | Geometry | Font | Data |
|---|---|---|---|---|
| locationAndFilters | locationAndFiltersWidget | 0,0,192,11 | NatRailSmall9 | station name; filters text |
| weather | weatherWidget | 192,0,12,11 | WeatherIcons11 | condition id, night |
| wifiWarning | wifiStatusWidget | 204,0,12,11 (forced 11×11) | WifiIcons11 | connected, RSSI |
| sysClock | clockWidget HH_MM, blink, align 0 | 216,0,40,11 | UndergroundClock8 (default) | time |
| header_sep | line | 0,11 → 256,11 | | |
| row0Widget | serviceListWidget skip 0, max 1 | 0,13,256,14 (1 row) | NatRailTall12 | first service |
| servicesWidget | serviceListWidget skip 1, dwell 5000, scroll 1000 | 0,26,256,26 (2 rows) | NatRailTall12 | services 2.. |
| columns (both) | | 24/L 40/L 120/L 16/C 55/R | | ordinal, time, destination, platform, expected |
| footer_sep | line | 0,51 → 256,51 | | |
| msgWidget | scrollingMessagePoolWidget | 0,53,256,12 | NatRailSmall9 | message pools + interleaved |
| noDataLabel | labelWidget, hidden | 10,26,236,15 | NatRailTall12 | "No services found." |

**Behaviour:** header filters marquee; clock colon blink 500 ms; services page every
5 s, 1 s scroll, sweep back from the last page; message carousel. **[BOARD]** row 0 versus
the paged rows (the board fills both widgets with every service, and the widgets' skip/max
split them); row 0's destination alternates with its "via" text every 4 s
(`NationalRailBoard::tick`, `viaToggle`); the interleaved message is the first service's
calling points (+ "Last seen at …" when configured), else the data source's attribution;
the no-data label replaces both lists, reading "Loading data..." before the first update;
error and help system screens replace the whole board.

### 2. National Rail — Gadec (`layoutGadec.json`)

| Element | Geometry | Font | Notes |
|---|---|---|---|
| locationAndFilters | 0,0,256,13 | NatRailSmall9 | |
| row0Widget | 0,13,256,15 (1 row) | NatRailTall12 | columns 0/L 34/L 150/L 16/C 55/R (ordinal hidden by a zero width) |
| msgWidget | 0,28,256,13 | NatRailSmall9 | |
| servicesWidget | 0,41,256,14 (1 row/page) | NatRailSmall9 | columns 34/L 34/L 116/L 16/C 55/R; dwell 5000, scroll 1000 |
| sysClock | 96,53,64,11 | NatRailClockLarge9, HH_MM_SS, no blink | no secondary font: seconds in the main font; alignment never set (uninitialised member) |
| noDataLabel | 10,41,236,14, hidden | NatRailTall12 | |

No weather, wifi or primitives. **Behaviour** as Default; a 1-row page with the
NatRailSmall9 font still pitches 13 px.

### 3. National Rail — Replica (`layoutReplica.json`)

| Element | Geometry | Font | Notes |
|---|---|---|---|
| locationAndFilters | 0,0,228,11 | NatRailSmall9 | |
| weather | 229,0,11,11 | WeatherIcons11 | |
| wifiWarning | 242,1,12,11 | WifiIcons11 | |
| header_sep | 0,11 → 256,11 | | |
| row0Widget | 0,13,256,14 | NatRailTall12 | columns 0/L 34/L 150/L 16/C 55/R |
| msgWidget | 0,27,256,12 | NatRailSmall9 | |
| servicesWidget | 0,40,256,13 (1 row) | NatRailSmall9 | columns 34/L 34/L 116/L 16/C 55/R |
| noDataLabel | 10,39,236,14, hidden | NatRailTall12 | |
| sysClock | 98,52,60,12, align 0 | NatRailClockLarge9, HH_MM_SS, no blink | |

### 4. National Rail — SWR (`layoutSWR.json`)

| Element | Geometry | Font | Notes |
|---|---|---|---|
| boxPlat | frame 0,0,28,51 | | primitive |
| labelPlat | text "Plat" 5,6 (w18 h13, align C) | NatRailTall12 | primitive: firmware centres it in 18×13, layoutsim draws it at 5,6 |
| platformWidget | labelWidget 4,20,20,24, align C | SWRClockMega13 | **[BOARD]** the platform filter, else "A"; layoutsim: the mock's platform |
| row0Widget | 32,0,224,16 | NatRailTall12 | columns 0/L 34/L 126/L 0/R 60/R (ordinal and platform hidden) |
| msgWidget | 32,17,224,14 | NatRailTall12 | |
| formationWidget | trainFormationWidget 32,32,224,17 | 5x7, FormationIcons7 | first service's coaches |
| lineFooter | 30,50 → 256,50 | | |
| servicesWidget | 0,54,190,13 (1 row) | NatRailSmall9 | columns 32/C 30/L 70/L 0/R 50/R; default dwell/scroll |
| sysClock | 190,51,66,16, align R | SWRClockHuge11 + NatRailSmall9 seconds, HH_MM_SS, no blink | |
| noDataLabel | 32,17,224,14, hidden | NatRailTall12 | |

### 5. TfL — Default (`tflBoard/layouts/layoutDefault.json`)

| Element | Geometry | Font | Notes |
|---|---|---|---|
| locationAndFilters | 0,0,192,12 | Underground10 | **[BOARD]** location = station name, filters "" |
| weather | 192,0,12,12 | | |
| wifiWarning | 204,0,12,12 | | |
| sysClock | 216,0,40,12, HH_MM, blink | UndergroundClock8 (default) | |
| row0Widget | 0,12,256,13 (1 row) | Underground10 (default) | columns 16/L 60/L 124/L 56/R |
| servicesWidget | 0,25,256,26 (2 rows) | Underground10 (default) | default dwell 5000 / scroll 1000 |
| msgWidget | 0,52,256,12 | NatRailSmall9 (default) | |
| noDataLabel | 10,35,256,15, hidden | Underground10 | "No arrivals scheduled." |

No primitives. **[BOARD]** each row is ordinal (or "" when ordinals are off), line name,
destination, expected time; row 0 and the list both get every row, split by the JSON's
skip/max (row 0: skip 0, max 1; list: skip 1), as on National Rail. The attribution is set as
the pool's *current text* once, not as an interleaved message. **Reference mismatch:**
layoutsim fills rows as ordinal, time, destination, platform, status, so its TfL and Bus
columns show the time and platform where the board shows the line and the expected time.

### 6. Bus — Default (`busBoard/layouts/layoutDefault.json`)

As TfL, with columns 16/L 25/L 159/L 56/R and "No scheduled services.". **[BOARD]** rows
are ordinal, route number, destination, expected time (else the scheduled time).

### 7–14. The system screens

Only Diagnostic has a layout JSON. The others are drawn by their board's `render()` in C++
with `drawText()` and `drawStr()`; layoutsim cannot render them (WO5 compares them with
firmware screenshots).

| # | Screen | Elements (x, y, w, h; font; alignment) | Data | Behaviour |
|---|---|---|---|---|
| 7 | **Diagnostic** (`layoutDiagnostic.json`) | Border lines, centre cross, grid lines every 32 px, four 4×4 corner boxes | none | static. The firmware draws the boxes filled; layoutsim draws them as frames (no `isFilled`) |
| 8 | **Splash** | Gadec logo XBM 94×40 at 81,0; notice 0,44,256,10 NatRailSmall9 C | notice | static |
| 9 | **Loading** | heading 0,0,256,16 NatRailTall12 C; progressBar 0,15,256,24 (text in h−4, bar at y+20); "Version: 3.0" at 2,53 NatRailSmall9; "Build: …" right-aligned at 256−w−2, 53 | heading, message, percent, build time | the bar animates from the previous percent over a duration |
| 10 | **Message** (errors) | header 0,3,256,10 NatRailSmall9 C; title 0,20,256,14 NatRailTall12 C; lines at 38, 48, 58, 68 (256×10, NatRailSmall9 C); optional warning glyph "}" at 0,50 NatRailTall12 | header, title, 4 lines, warning flag | static. The fourth line is below the panel |
| 11 | **Sleeping** | time "HH:MM" at 60+bx, 32+by NatRailClockLarge9; date "%d %b %Y" at 60+bx, 48+by NatRailSmall9 | time | **[BOARD]** jumps to a random offset (0–19, 0–9) every 60 s; can turn the panel off |
| 12 | **Wizard** | "WiFi Setup Mode" 0,0,256,16 NatRailTall12 C; "Join WiFi: <ssid>" 0,24,256,12 C; "Browse: http://<ip>" or "Connect to configure..." 0,40,256,12 C; "Follow instructions on your phone" 0,54,256,10 L, truncated | SSID, IP | **[BOARD]** a stage counter cycles every 8 s but nothing draws by stage |
| 13 | **Help** | title 0,3,256,10 NatRailSmall9 C; up to 5 lines at 14 + 10i, truncated with "..." | title, lines | static |
| 14 | **Firmware update** | WARNING / FAILED / NO_UPDATES / SUCCESS: the Message board with composed text; DOWNLOADING: the Loading board, heading "Departures Board", "Downloading Firmware" and the percent | state, countdown, version, percent, error | **[BOARD]** which board draws, and the composed sentences (`snprintf`) |

## The legacy widgets

| Widget | Props (layout JSON → setter) | Data | Timing | U8G2GL element |
|---|---|---|---|---|
| **labelWidget** | font, text, align 0/1/2, truncate (unused by layouts) | text (128) | none | built-in `u8g2gl_label` (`long_mode="clip"`, or `dots` for truncate). Vertical centring is the same formula. Right alignment differs by 1 px (legacy `w − textW − 1`) |
| **clockWidget** | font (default UndergroundClock8), secondaryFont, format HH_MM / HH_MM_SS, blink, align 0/1/2 | time from TimeManager (host clock) | colon toggles every 500 ms of calls while blink is on | built-in `u8g2gl_clock`, `bind_time` to `clock_time`. Differences to check in WO3: right alignment (legacy −1 px), vertical centring when the box is shorter than the font (legacy can go negative, U8G2GL clamps to 0), and the seconds' vertical position (legacy aligns the bottoms of the two fonts' boxes, U8G2GL aligns their ascents) |
| **serviceListWidget** | font (default Underground10), columns (≤ 6: width, align), skipRows, maxRows, scrollDwellMs (5000), scrollDurationMs (1000) | up to 16 rows of pointers to the caller's strings | rows/page = h/13; when rows > rows/page: dwell, then a 1-row scroll over the duration (`offset = p·13`), next row; after the last page a "reset sweep" scrolls the first page back in from −page height | **C++ widget** `wd_service_list` (WO2): columns as `<element>`, rows as `<data>`, skip/max as props or as application code (see below). Cells drawn with `drawText(..., truncate=true)`: "..." when too wide; a 0-width column hides its cell |
| **scrollingTextWidget** | font (default NatRailSmall9), text (512) | text | 3 s initial hold; then 1 px per call when 40 ms have passed (≈ 25 px/s) to `messageWidth + 30`, then wraps to −w and reports "finished"; text that fits is centred and "finishes" after 5 s | built-in `u8g2gl_label long_mode="scroll"`, ported from it (`initial_delay_ms` 3000, `static_dwell_ms` 5000, `scroll_px_per_sec` 25). Only used as the pool's base |
| **scrollingMessagePoolWidget** | font; pools (pointers to MessagePools); interleaved message (512) | the pools' messages and one interleaved message | each message is one scroll of the text widget; then the next: the interleaved message, then the next pool message, alternating, pool after pool | **C++ widget** `wd_message_pool` (WO2), messages as `<data>` rows and the interleaved text bound to `first_service_calling`. **[BOARD]** which pools, their priority (`prioritiseRss`) and what the interleaved message is |
| **locationAndFiltersWidget** | font (default NatRailSmall9) | location (128), filters (512) | location truncated with "..." to ≤ 60 % of w (+4 px); filters fill the rest, marquee when too wide: 3 s hold, 1 px / 40 ms, wrap at `filtersWidth + 20` to −area | **C++ widget** or **composite** `wd_location_filters` (WO2): the 60 % split depends on the measured text width, which a `<view>` of two labels cannot express without code |
| **weatherWidget** | font (WeatherIcons11) | the board's WeatherStatus: icon char from the OpenWeather id and night flag (`weatherStatus.hpp`) | redraws on change | **C++ widget** `wd_weather` (the id → glyph table), or a `u8g2gl_glyph` bound to an int the application maps. Draws nothing when invalid |
| **wifiStatusWidget** | none (fixed 11×11) | WiFi status, RSSI | RSSI → 4 bars (−65/−75/−85 dB); disconnected: "X", blinking at 1 Hz after 30 s | **C++ widget** `wd_wifi_status` (the 30 s then blink timing) |
| **trainFormationWidget** | none (fonts fixed: u8g2_font_5x7_tr, FormationIcons7) | coaches (number, class, wheelchair, bike, loading %) | modes NUMBER → LOADING → FACILITIES every 3000 ms; a marquee at 1 px / 50 ms when coaches would be narrower than 15 px (`tick` uses the fitted width, `render` a fixed 15 px: they disagree); the facility icon is meant to cycle every 1500 ms but `currentTickMs` is never updated, so it always shows the first | **C++ widget** `wd_train_formation` (WO2; the fixture's is a starting point) |
| **progressBarWidget** | font (NatRailSmall9) | message, percent, show-percent | animates from the old to the new percent over a duration | built-in `u8g2gl_progress_bar` for the bar, if its look matches (legacy: a 2-px checkerboard bar at y+h−4, text above); else a C++ widget |
| **imageWidget** | bits, w, h | XBM | none | built-in `u8g2gl_xbm` |
| **systemMessageWidget** | — | title (64), 3 lines (128) | none | not used by any board; `wd_system_message` in WO2 only if a screen needs it, otherwise labels |
| **drawingPrimitives** | `drawText(msg, x, y, w, h, align, truncate, font, yOffset)` | | | the label's static path; layouts' `line`, `box` (frame or filled) and `text` primitives map to `u8g2gl_line`, `u8g2gl_box` (`filled`) and `u8g2gl_label` |

## Where the board logic goes

| Board behaviour | Screen(s) | In U8G2GL |
|---|---|---|
| Row 0 versus the paged rows | all departures | the legacy widgets receive the same full list and split it with skip/max. A U8G2GL instance's rows are its own, so either `wd_service_list` takes `skip_rows`/`max_rows` props and is filled twice with the full list, or the application fills `row0` with the first row and `services` with the rest. The sample sets do the latter, which is what each legacy widget shows |
| Row 0's via toggle every 4 s | NR | application (it rewrites a row); or a widget prop for an alternate destination |
| The interleaved message: calling points, last seen, attribution | NR (TfL/Bus set the attribution as plain text) | application sets `first_service_calling`; the pool widget interleaves it |
| No services: hide both lists, show the label, "Loading data..." first | all departures | `has_services` and `no_data_text` subjects, `bind_flag_if_eq` on the label (done in the skeleton) and on the lists |
| The platform filter, else "A" | NR SWR | application sets `platform` |
| The filters text ("to X [Plat N]") | NR | application sets `station_filters` |
| Error, help and WiFi screens replacing a board | all departures | application switches screens; U8G2GL draws each as its own screen |
| Sleeping clock's random jump | Sleeping | geometry bound to subjects ([D-20]) the application sets, or a C++ widget |
| Firmware update's state machine and composed sentences | Firmware update | application: one screen per state, or labels bound to subjects it formats |
