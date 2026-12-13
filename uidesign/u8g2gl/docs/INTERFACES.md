<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# The display's interfaces: what the data layer publishes

**The rule:** widgets take display-level values; translating a provider's vocabulary
(OpenWeather's condition codes, the radio's dBm) is the data layer's job.

The status icons (`wd_weather`, `wd_wifi_status`) read four subjects from `globals.xml`; the
header (`wd_location_filters`) reads two more, the message line (`wd_message_carousel`) one
subject and its rows, and the departures (`wd_service_list`) and the train (`wd_train_formation`)
only rows. The application's data layer publishes them through the generated setters
(`ui_set_<name>()`) and collection facades; the widgets know neither the source nor its encoding.
DB-2 writes this contract down. It does not change the firmware (`modules/`), which implements
it in a real migration.

## The subjects

| Subject | Type and range | Meaning | Published by |
|---|---|---|---|
| `weather_condition` | enum: `none`, `clear`, `partly_cloudy`, `cloudy`, `rain`, `thunder`, `snow`, `mist`; initial `none` | The weather to show. `none` shows no icon | The weather client |
| `weather_is_night` | bool; initial `false` | Night: `clear` and `partly_cloudy` show their night icons | The weather client |
| `wifi_connected` | bool; initial `true` | Whether WiFi is connected. While it is not, the widget shows a cross, steady at first and then blinking | The WiFi manager |
| `wifi_signal` | int, 0 to 4; initial 4 | The signal level, the convention phones use: 0 no signal, 4 full. Shown only while connected | The WiFi manager |

`weather_condition` is an enum subject: the generated setter takes
`ui_weather_condition_t` (`UI_WEATHER_CONDITION_RAIN`), and a sample set names the value
(`"weather_condition": "rain"`).

## OpenWeather → `weather_condition`

| OpenWeather condition id | `weather_condition` |
|---|---|
| 2xx | `thunder` |
| 3xx, 5xx | `rain` |
| 6xx | `snow` |
| 7xx | `mist` |
| 800 | `clear` |
| 801–802 | `partly_cloudy` |
| 803–804 | `cloudy` |
| anything else, or no data | `none` |

`weather_is_night` is the weather client's day/night flag, unchanged. This table is
`WeatherStatus::getIconChar()`'s (`modules/weatherClient/weatherStatus.hpp`) without the icon
font's letters, which stay in `wd_weather`'s view.

## dBm → `wifi_signal`

| RSSI | `wifi_signal` |
|---|---|
| below −85 dBm | 1 |
| below −75 dBm | 2 |
| below −65 dBm | 3 |
| otherwise | 4 |
| connected, with no reading | 0 |

The thresholds are `wifiStatusWidget::getRssiCategory()`'s. While disconnected, publish
`wifi_connected` false; `wifi_signal` is then not shown.

`tools/samples/convert-mock.mjs` plays the data layer for the sample sets and applies both
tables.

## The header: `station_name` and `station_filters`

`wd_location_filters` shows two texts, bound to these subjects. The widget measures the name and
gives it its width + 4 px, at most 60% of the header, shortened with "..." when longer; the filters
take the rest and scroll round when they do not fit. Both are text to show: the widget neither
builds nor parses them.

| Subject | Type | Meaning | Published by |
|---|---|---|---|
| `station_name` | string, up to 127 bytes | The station or stop name, as the provider names it | Each board's data layer, after an update |
| `station_filters` | string, up to 511 bytes | What the board is filtered to, composed as below; empty when nothing is | Each board's data layer, after an update |

**Composing `station_filters`**, from the board's configuration, as the boards do today:

| Board | Composition | Source |
|---|---|---|
| National Rail | `to <calling station>` when a calling station is configured (its name, `secondaryName`); then `[Plat <filter>]` when a platform filter is configured (`filter`), separated by a space. So `to Crewe [Plat 9]`, `to Crewe`, `[Plat 9]` or empty | `NationalRailBoard::updateData()`, `nationalRailBoard.cpp:239-253` |
| TfL | empty: the board has no filters to show | `TfLBoard::onActivate()`, `tflBoard.cpp:68` |
| Bus | empty, as TfL | `BusBoard::onActivate()`, `busBoard.cpp:72` |

The sample sets' `via …` text is layoutsim's mock header (`callingPoint`), which the parity harness
compares against; the board itself never writes "via".

## The message line: `messages` and `first_service_calling`

`wd_message_carousel` shows one message at a time: it scrolls one that does not fit through once,
holds one that fits for 5 s, then shows the next. Between messages it shows the interleaved text,
when there is one. Its `text` prop is shown first, before any message.

**The messages** are rows of its `<data name="messages">` (one field, `text`), filled through the
generated facade (`ui_<screen>_messages_messages`: `begin()`, `add_row(text)` per message,
`commit()`). The data layer lists them **in the order to show them**; the widget shows them in row
order and goes round. A refill keeps the widget's place, and the message on screen finishes first.
The board's order, which the data layer reproduces:

1. the data source's messages (National Rail's service alerts, TfL's line status, the bus
   source's notices);
2. then the global ones: the weather provider's and the RSS feed's attributions and the RSS
   headlines (`AppContext::getGlobalMessagePool()`).

With `prioritiseRss` set in the configuration, the global ones come first. Which source a message
came from is not passed on: the order carries it (the legacy `pool` field is gone, DB-2 WO4b).

**The interleaved text** is the `interleaved` prop, bound to `first_service_calling` on the
National Rail screens:

| Board | `interleaved` | Source |
|---|---|---|
| National Rail | The first service's calling points; with `showLastSeenLocation`, then `. Last seen at <location>.`; with neither, or no services, the data's attribution | `NationalRailBoard::updateData()`, `nationalRailBoard.cpp:257-274`, and `onActivate()` |
| TfL, Bus | none. The data's attribution is the `text` shown first instead (`Powered by TfL Open Data`, `Powered by bustimes.org`), a literal on the screen | `onActivate()`, `tflBoard.cpp:86-88`, `busBoard.cpp:90-92` |

**TfL's and Bus's attribution comes round each cycle.** After its messages, the data layer lists
the attribution once more, as the **last** message (`Powered by TfL Open Data`,
`Powered by bustimes.org`). The screen's `text` shows it first; from then on it is shown once
per cycle, after the last message. The board showed it once, at `onActivate()`, and never again
(quirk 27, fixed in DB-2 WO6b; attribution terms likely expect it to stay).

`first_service_calling` is a string of up to 511 bytes. `tools/samples/convert-mock.mjs` plays the
data layer for the sample sets: rows of `text` only, in the mock's order, and the calling points
as `first_service_calling`.

## The departures: `row0` and `services`

`wd_service_list` shows rows of text, one cell per column: it draws each cell in its column,
shortened with "..." when it is wider, and pages through the rows when they do not fit. It does
not know a train from a bus; every cell is text the data layer has already formatted.

**The rows** are rows of its `<data name="rows">` (one field, `cells`, repeated `max_cols` times),
filled through the generated facade (`ui_<screen>_<element>_rows`: `begin()`, `add_row(cells, n)`
per service, `commit()`). A commit restarts the paging on the first page, as the board's
`clearRows()` did. A cell may be empty (`nullptr` or `""`); a row with fewer cells than columns
leaves the rest empty.

**Row 0 and the list.** Each departures screen has two instances: `row0`, one row high, and
`services`, the paged list. The board fills **both** list widgets with every service and lets each
widget's `skipRows`/`maxRows` pick its part; a U8G2GL instance holds exactly the rows it shows, so
**the data layer splits**: `row0` gets the first service, `services` the rest. `row0` is declared
`max_rows="1"`, so the whole list would not fit it. With no services, publish `has_services` false
and commit both empty; the screens show `no_data_text` instead. On SWR, where the no-data label
and the message line share a box, the screen hides the message line then, so only the label
shows (quirk 25, fixed in DB-2 WO6b: the board drew both).

**The cells, per board**, in column order:

| Board | Cells | Source |
|---|---|---|
| National Rail | 5: ordinal (`1st`, `2nd`, `3rd`, `4th` …), scheduled time, destination, platform, expected (`On time`, `Cancelled`, a time) | `NationalRailBoard::populateServices()`, `nationalRailBoard.cpp:352-392` |
| TfL | 4: the ordinal when `showServiceOrdinals` is on, else empty; line; destination; expected time: `Due` under a minute, then `1 min`, `2 mins` … (the data source wrote `1 mins`: quirk 30, fixed in DB-2 WO6b) | `TfLBoard::updateData()`, `tflBoard.cpp:190-203`; `tflDataSource.cpp:253-257` |
| Bus | 4: the ordinal when `showServiceOrdinals` is on, else empty; route; destination; expected time, else the scheduled time | `BusBoard::updateData()`, `busBoard.cpp:185-200` |

The TfL and Bus screens declare `max_cols="4"`. A layout may give a column 0 px, which hides its
cells (Gadec and Replica hide row 0's ordinal; SWR hides the platform): the data layer still
publishes every cell, so the columns stay in step.

**Row 0's via.** National Rail alternates row 0's destination with the first service's via text
(`via Crewe`, when it has one) every 4 s: re-fill `row0` with the other text on that schedule
(`NationalRailBoard::tick()`, `nationalRailBoard.cpp:179-185`). Only `row0` is refilled, so the
list's paging carries on.

`tools/samples/convert-mock.mjs` plays the data layer for the sample sets: `row0` the first
service, `services` the rest, five cells on National Rail and the boards' four on TfL and Bus.

## The train: `formation`

`wd_train_formation` shows the first service's coaches, front first, cycling their numbers,
their loading and their facilities. It is on the SWR screen only.

**The coaches** are rows of its `<data name="coaches">`, filled through the generated facade
(`ui_nr_swr_formation_coaches`: `begin()`, `add_row(number, class_type, wheelchair, bike,
loading_pct)` per coach, `commit()`), at most `max_coaches` (12). A commit keeps the mode and
the marquee where they are, as the board's `setFormationData()` did.

| Field | Type and range | Meaning | From the board's `NrCoachFormation` |
|---|---|---|---|
| `number` | int, 0 to 255 | The number shown on the coach | `coachNumber` |
| `class_type` | `standard` or `first` | First class shows the first-class icon | `coachClass`: `F` or `f` is `first`, anything else `standard` |
| `wheelchair` | bool | Has a wheelchair space | `hasWheelchair` |
| `bike` | bool | Has bicycle storage | `hasBikes` |
| `loading_pct` | int, 0 to 100 | How full: the gauge fills 9 rows at 100 | `loading`, a text such as `30%`: its leading integer (`atoi()`) |

The board has a `hasToilet` too; the widget never showed it, so it is not published. With no
formation, commit no coaches: the widget draws nothing. `tools/samples/convert-mock.mjs` takes the
coaches from the mock's `firstServiceFormation`, as the board's data source does.

## The system screens: the build line and the firmware update

**The build line** is `build_label`, on Loading and on Firmware update while downloading:

| Subject | Type | Meaning | Published by |
|---|---|---|---|
| `build_label` | string, up to 31 bytes | `Build: ` and the **build serial**: the value of `BUILD_TIME` (`scripts/build_timestamp.py`: `B`, the build's `YYYYmmddHHMMSS`, `-`, the git hash, `+mod` when the tree was dirty), so `Build: B20261202100000-1a2b3c4` | The boot sequence, before Loading shows; the firmware updater, before downloading |

The firmware never shows the serial: `BUILD_TIME` is a variable, so `#ifdef BUILD_TIME` is false,
and Loading shows `__DATE__ " " __TIME__` and then `appContext::getBuildTime()`'s `YYMMDDHHMM`
(`displayManager.cpp:318-323`, `appContext.cpp:291, 450-460`): quirk 36, fixed in DB-2 WO6b as
this contract.

**The firmware update** screen starts in a defined state, the one `globals.xml` gives
(`firmware_downloading` false, the message subjects empty), and the updater publishes, for each
state, the texts below **before** it switches to the screen:

| State | `firmware_downloading` | The texts |
|---|---|---|
| Warning | false | `message_header` `Firmware Update Available`; `message_title`, `message_line_1`–`3` the sentences `FirmwareUpdateBoard::render()` composes, the countdown included |
| Downloading | true | `loading_heading` `Departures Board`; `progress_text` `Downloading Firmware`; `progress_percent`; **`build_label` as above** |
| Failed, No updates, Success | false | `message_header` `Firmware Update` and the board's sentences, as for Warning |

The board was never given its context and so, while downloading, never drew a build line
(`displayManager.cpp:398-403`, `firmwareUpdateBoard.cpp:155-157`): quirk 37, fixed in DB-2 WO6b
as this contract. `tools/samples/system-sets.mjs` composes each state's texts as the board does.

**The message title** (`message_title`, up to 47 bytes) is published whole: the application does
not cut it. The board copied it into a 32-byte buffer (`messageBoard.hpp:39`), so long titles
lost their end (`The firmware update has complet`): quirk 32, fixed in DB-2 WO6c as this
contract. The screen's body lines sit at y 35, 45 and 55, so all three draw whole on the panel
(quirk 33, fixed in DB-2 WO6c by the layout; the board's third line was cut at row 63).
