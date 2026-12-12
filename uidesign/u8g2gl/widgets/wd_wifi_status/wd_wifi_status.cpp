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
 * Description: The blink of wifiStatusWidget::tick(), on the view's glyphs. The cross's phase
 *              is computed from the time since the disconnection rather than toggled frame by
 *              frame, so it keeps its period whatever the frame rate. The disconnection's start
 *              is tracked with its own flag, so one seen at t = 0 is timed from 0 (quirk 14,
 *              fixed in DB-2 WO3b). Every change goes through the glyphs' own setters, which
 *              mark the frame dirty.
 *
 * Exported Functions/Classes:
 * - wd_wifi_status: see wd_wifi_status.hpp
 */
#include "wd_wifi_status.hpp"

void wd_wifi_status::set_connected(bool connected) {
    connected_ = connected;
    if (connected) {
        timing_ = false;
        cross_lit_ = true;
    }
    show();
}

void wd_wifi_status::set_signal(int32_t signal) {
    signal_ = signal;
    if (level != nullptr) level->set_index(signal);
}

void wd_wifi_status::on_view_ready() {
    if (level != nullptr) level->set_index(signal_);
    show();
}

// The level while connected; otherwise the cross, when lit.
void wd_wifi_status::show() {
    if (level != nullptr) level->set_hidden(!connected_);
    if (cross != nullptr) cross->set_hidden(connected_ || !cross_lit_);
}

uint32_t wd_wifi_status::tick(uint32_t now_ms) {
    if (connected_) return U8G2GL_IDLE;
    if (!timing_) {
        timing_ = true;
        disconnected_since_ms_ = now_ms;
    }
    const uint32_t elapsed = now_ms - disconnected_since_ms_;
    const uint32_t after = blink_after_ms_ > 0 ? static_cast<uint32_t>(blink_after_ms_) : 0;
    bool lit = true;
    uint32_t next = U8G2GL_IDLE;
    if (elapsed < after) {
        next = after - elapsed;
    } else if (blink_period_ms_ > 0) {
        // Steady, then off for a period, on for a period, and so on.
        const uint32_t period = static_cast<uint32_t>(blink_period_ms_);
        const uint32_t into = elapsed - after;
        lit = (into / period) % 2 == 1;
        next = period - into % period;
    }
    if (lit != cross_lit_) {
        cross_lit_ = lit;
        show();
    }
    return next;
}
