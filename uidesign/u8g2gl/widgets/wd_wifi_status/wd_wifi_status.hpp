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
 * Description: The class of the layout + C++ widget <wd_wifi_status> (DB-2 WO3b). Its <view>
 *              (wd_wifi_status.xml) holds the level glyph and the cross; this class holds only
 *              the props' setters and the blink: the level shows while connected; when
 *              disconnected the cross is steady for blink_after_ms, then turns off and on every
 *              blink_period_ms. The bindings of `connected` and `signal` are generated
 *              (prop= on <bind>), so the class declares none.
 *
 * Exported Functions/Classes:
 * - wd_wifi_status: the widget
 *   - set_connected(), set_signal(), set_blink_after_ms(), set_blink_period_ms(): the props
 *   - tick(), on_view_ready(): the lifecycle
 */
#ifndef WD_WIFI_STATUS_HPP
#define WD_WIFI_STATUS_HPP

#include <cstdint>
#include "wd_wifi_status_view.hpp"

class wd_wifi_status : public wd_wifi_status_view {
public:
    void set_connected(bool connected);
    void set_signal(int32_t signal);
    void set_blink_after_ms(int32_t ms) { blink_after_ms_ = ms; }
    void set_blink_period_ms(int32_t ms) { blink_period_ms_ = ms; }

    uint32_t tick(uint32_t now_ms) override;
    void on_view_ready() override;

private:
    void show();

    bool connected_{true};
    int32_t signal_{4};
    int32_t blink_after_ms_{30000};
    int32_t blink_period_ms_{1000};
    bool timing_{false};                 // a disconnection is being timed (quirk 14: no 0 sentinel)
    uint32_t disconnected_since_ms_{0};  // when it began; meaningful only while timing_
    bool cross_lit_{true};
};

#endif  // WD_WIFI_STATUS_HPP
