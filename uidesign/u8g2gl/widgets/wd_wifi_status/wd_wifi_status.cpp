/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_wifi_status/wd_wifi_status.cpp
 * Description: Ported from wifiStatusWidget::getRssiCategory(), tick() and render(): the icon
 *              centred in the box with drawText() (top-aligned, no clear). Quirk kept: the
 *              disconnect timer's 0 sentinel, so a disconnection seen at t = 0 starts timing
 *              at the next frame.
 *
 * Exported Functions/Classes:
 * - wd_wifi_status: see wd_wifi_status.hpp
 */
#include "wd_wifi_status.hpp"

void wd_wifi_status::set_font(const uint8_t* font) {
    font_ = font;
    u8g2gl_obj::set_font(font);
    mark_dirty();
}

void wd_wifi_status::set_connected(bool connected) {
    if (connected_ != connected) mark_dirty();
    connected_ = connected;
}

void wd_wifi_status::set_rssi(int32_t rssi) {
    if (rssi_ != rssi) mark_dirty();
    rssi_ = rssi;
}

bool wd_wifi_status::bind_connected(u8g2gl_subject_bool_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_BOOL, &wd_wifi_status::on_connected_changed);
}

bool wd_wifi_status::bind_rssi(u8g2gl_subject_int_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_INT, &wd_wifi_status::on_rssi_changed);
}

void wd_wifi_status::on_connected_changed(void* binding) {
    auto* self = static_cast<wd_wifi_status*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_bool_base*>(binding_subject(binding));
    if (self != nullptr && subject != nullptr) self->set_connected(subject->get());
}

void wd_wifi_status::on_rssi_changed(void* binding) {
    auto* self = static_cast<wd_wifi_status*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_int_base*>(binding_subject(binding));
    if (self != nullptr && subject != nullptr) self->set_rssi(subject->get());
}

// getRssiCategory() and render()'s icon choice.
const char* wd_wifi_status::glyph() const {
    if (!connected_) return "X";
    if (rssi_ < -85) return "1";
    if (rssi_ < -75) return "2";
    if (rssi_ < -65) return "3";
    return "4";
}

// wifiStatusWidget::tick(): steady while connected or for the first 30 s of a
// disconnection, then the cross toggles once a period.
uint32_t wd_wifi_status::tick(uint32_t now_ms) {
    if (is_hidden()) return U8G2GL_IDLE;
    const bool before = blink_state_;
    if (connected_) {
        disconnect_time_ = 0;
        blink_state_ = true;
    } else {
        if (disconnect_time_ == 0) disconnect_time_ = now_ms;
        if (now_ms - disconnect_time_ > static_cast<uint32_t>(blink_after_ms_)) {
            if (now_ms - last_blink_ms_ > static_cast<uint32_t>(blink_period_ms_)) {
                blink_state_ = !blink_state_;
                last_blink_ms_ = now_ms;
            }
        } else {
            blink_state_ = true;
        }
    }
    if (blink_state_ != before) mark_dirty();
    return connected_ ? U8G2GL_IDLE : 1;
}

void wd_wifi_status::render(U8G2& display) {
    if (font_ == nullptr) return;
    if (!connected_ && !blink_state_) return;
    db_legacy_text(display, glyph(), get_x(), get_y(), get_w(), get_h(), DB_ALIGN_CENTER, false, font_);
}
