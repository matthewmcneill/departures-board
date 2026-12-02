/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_weather/wd_weather.cpp
 * Description: Ported from weatherWidget::render() and WeatherStatus::getIconChar(): clear
 *              the box, then the icon centred horizontally at the top of the box (no vertical
 *              centring), clipped to x + w - 1.
 *
 * Exported Functions/Classes:
 * - wd_weather: see wd_weather.hpp
 */
#include "wd_weather.hpp"

void wd_weather::set_font(const uint8_t* font) {
    font_ = font;
    u8g2gl_obj::set_font(font);
    mark_dirty();
}

void wd_weather::set_available(bool available) {
    if (available_ != available) mark_dirty();
    available_ = available;
}

void wd_weather::set_condition_id(int32_t id) {
    if (condition_id_ != id) mark_dirty();
    condition_id_ = id;
}

void wd_weather::set_is_night(bool night) {
    if (is_night_ != night) mark_dirty();
    is_night_ = night;
}

bool wd_weather::bind_available(u8g2gl_subject_bool_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_BOOL, &wd_weather::on_available_changed);
}

bool wd_weather::bind_condition_id(u8g2gl_subject_int_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_INT, &wd_weather::on_condition_changed);
}

bool wd_weather::bind_is_night(u8g2gl_subject_bool_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_BOOL, &wd_weather::on_night_changed);
}

void wd_weather::on_available_changed(void* binding) {
    auto* self = static_cast<wd_weather*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_bool_base*>(binding_subject(binding));
    if (self != nullptr && subject != nullptr) self->set_available(subject->get());
}

void wd_weather::on_condition_changed(void* binding) {
    auto* self = static_cast<wd_weather*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_int_base*>(binding_subject(binding));
    if (self != nullptr && subject != nullptr) self->set_condition_id(subject->get());
}

void wd_weather::on_night_changed(void* binding) {
    auto* self = static_cast<wd_weather*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_bool_base*>(binding_subject(binding));
    if (self != nullptr && subject != nullptr) self->set_is_night(subject->get());
}

// WeatherStatus::getIconChar(): the OpenWeather groups to the icon font's letters.
char wd_weather::icon() const {
    if (!available_) return '?';
    const int32_t id = condition_id_;
    if (id == 800) return is_night_ ? 'B' : 'A';
    if (id == 801 || id == 802) return is_night_ ? 'D' : 'C';
    if (id >= 803 && id <= 804) return 'E';
    if (id >= 200 && id < 300) return 'G';
    if ((id >= 300 && id < 400) || (id >= 500 && id < 600)) return 'F';
    if (id >= 600 && id < 700) return 'H';
    if (id >= 700 && id < 800) return 'I';
    return '?';
}

void wd_weather::render(U8G2& display) {
    const int x = get_x();
    const int y = get_y();
    const int w = get_w();
    const int h = get_h();
    db_legacy_state saver(display);
    display.setDrawColor(0);
    display.drawBox(x, y, w, h);
    const char glyph = icon();
    if (available_ && glyph != '?' && font_ != nullptr) {
        display.setDrawColor(1);
        db_legacy_font(display, font_);
        const char text[2] = {glyph, '\0'};
        const int text_w = display.getStrWidth(text);
        const int draw_x = x + (w > text_w ? (w - text_w) / 2 : 0);
        display.setClipWindow(x, y, x + w - 1, y + h - 1);
        display.drawStr(draw_x, y, text);
    }
}
