/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_wifi_status/wd_wifi_status.hpp
 * Description: The WiFi icon, ported from the legacy wifiStatusWidget: the RSSI as bars
 *              while connected; when disconnected a cross, steady for 30 s and then blinking.
 *              C++ because of that timed state machine.
 *
 * Exported Functions/Classes:
 * - wd_wifi_status: the widget
 *   - set_font(), set_connected(), set_rssi(), set_blink_after_ms(), set_blink_period_ms()
 *   - bind_connected(), bind_rssi()
 *   - tick(), render(): the lifecycle
 */
#ifndef WD_WIFI_STATUS_HPP
#define WD_WIFI_STATUS_HPP

#include <cstdint>
#include "u8g2gl/u8g2gl_obj.h"
#include "u8g2gl/u8g2gl_subject.h"
#include "db_legacy_draw.hpp"

class U8G2;

class wd_wifi_status : public u8g2gl_obj {
public:
    wd_wifi_status() = default;
    ~wd_wifi_status() override = default;

    void set_font(const uint8_t* font);
    void set_connected(bool connected);
    void set_rssi(int32_t rssi);
    void set_blink_after_ms(int32_t ms) { blink_after_ms_ = ms; }
    void set_blink_period_ms(int32_t ms) { blink_period_ms_ = ms; }
    bool bind_connected(u8g2gl_subject_bool_base* subject);
    bool bind_rssi(u8g2gl_subject_int_base* subject);

    uint32_t tick(uint32_t now_ms) override;
    void render(U8G2& display) override;

private:
    static void on_connected_changed(void* binding);
    static void on_rssi_changed(void* binding);
    const char* glyph() const;

    const uint8_t* font_{nullptr};
    bool connected_{true};
    int32_t rssi_{-50};
    int32_t blink_after_ms_{30000};
    int32_t blink_period_ms_{1000};
    uint32_t disconnect_time_{0};
    uint32_t last_blink_ms_{0};
    bool blink_state_{true};
};

#endif  // WD_WIFI_STATUS_HPP
