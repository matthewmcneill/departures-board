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

The status icons (`wd_weather`, `wd_wifi_status`) read four subjects from `globals.xml`. The
application's data layer publishes them through the generated setters (`ui_set_<name>()`);
the widgets know neither the source nor its encoding. DB-2 writes this contract down. It
does not change the firmware (`modules/`), which implements it in a real migration.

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
