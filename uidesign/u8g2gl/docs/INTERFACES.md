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
header (`wd_location_filters`) reads two more, and the message line (`wd_message_carousel`) one
subject and its rows. The application's data layer publishes them through the generated setters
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

`first_service_calling` is a string of up to 511 bytes. `tools/samples/convert-mock.mjs` plays the
data layer for the sample sets: rows of `text` only, in the mock's order, and the calling points
as `first_service_calling`.
