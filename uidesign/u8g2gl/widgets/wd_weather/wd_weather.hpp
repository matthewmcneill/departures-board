/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_weather/wd_weather.hpp
 * Description: The weather icon, ported from the legacy weatherWidget and
 *              WeatherStatus::getIconChar() (modules/weatherClient/weatherStatus.hpp). C++
 *              because the condition id → glyph table is code; a <view> could only show a
 *              glyph the application had already chosen.
 *
 * Exported Functions/Classes:
 * - wd_weather: the widget
 *   - set_font(), set_available(), set_condition_id(), set_is_night(): the props
 *   - bind_available(), bind_condition_id(), bind_is_night(): the bindings
 *   - icon(): the glyph for the current weather, '?' for none
 *   - render(): the lifecycle
 */
#ifndef WD_WEATHER_HPP
#define WD_WEATHER_HPP

#include <cstdint>
#include "u8g2gl/u8g2gl_obj.h"
#include "u8g2gl/u8g2gl_subject.h"
#include "db_legacy_draw.hpp"

class U8G2;

class wd_weather : public u8g2gl_obj {
public:
    wd_weather() = default;
    ~wd_weather() override = default;

    void set_font(const uint8_t* font);
    void set_available(bool available);
    void set_condition_id(int32_t id);
    void set_is_night(bool night);
    bool bind_available(u8g2gl_subject_bool_base* subject);
    bool bind_condition_id(u8g2gl_subject_int_base* subject);
    bool bind_is_night(u8g2gl_subject_bool_base* subject);

    /** @brief WeatherStatus::getIconChar(). */
    char icon() const;

    void render(U8G2& display) override;

private:
    static void on_available_changed(void* binding);
    static void on_condition_changed(void* binding);
    static void on_night_changed(void* binding);

    const uint8_t* font_{nullptr};
    bool available_{false};
    int32_t condition_id_{800};
    bool is_night_{false};
};

#endif  // WD_WEATHER_HPP
