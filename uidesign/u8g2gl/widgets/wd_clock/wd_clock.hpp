/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_clock/wd_clock.hpp
 * Description: The board clock, ported from the legacy clockWidget. It differs from U8G2GL's
 *              u8g2gl_clock in exactly the ways the firmware does: right alignment one pixel
 *              short, vertical centring that may go above the box, the seconds' boxes aligned
 *              by their bottoms, transparent glyphs, a box cleared before drawing, and no
 *              clip to the box. The time comes from a time subject (epoch seconds, local), which the
 *              application keeps current, where the legacy widget read the host clock.
 *
 * Exported Functions/Classes:
 * - wd_clock_format: WD_CLOCK_HH_MM, WD_CLOCK_HH_MM_SS
 * - wd_clock: the widget
 *   - set_font(), set_secondary_font(), set_format(), set_blink(), set_time(), bind_time()
 *   - tick(), render(): the lifecycle
 */
#ifndef WD_CLOCK_HPP
#define WD_CLOCK_HPP

#include <cstdint>
#include "u8g2gl/u8g2gl_obj.h"
#include "u8g2gl/u8g2gl_subject.h"
#include "db_legacy_draw.hpp"

class U8G2;

/** clockWidget::ClockFormat. */
enum wd_clock_format : uint8_t { WD_CLOCK_HH_MM = 0, WD_CLOCK_HH_MM_SS = 1 };

class wd_clock : public u8g2gl_obj {
public:
    wd_clock() = default;
    ~wd_clock() override = default;

    void set_font(const uint8_t* font);
    void set_secondary_font(const uint8_t* font);
    void set_format(wd_clock_format format);
    /** @brief setBlink(): also shows the colon. */
    void set_blink(bool enable);
    void set_time(int32_t epoch_seconds);
    /** @brief The legacy box height when the box runs off the panel; 0 uses the height. */
    void set_box_height(int16_t height);
    bool bind_time(u8g2gl_subject_time_base* subject);

    uint32_t tick(uint32_t now_ms) override;
    void render(U8G2& display) override;

private:
    static void on_time_changed(void* binding);

    const uint8_t* font_{nullptr};
    const uint8_t* secondary_font_{nullptr};
    wd_clock_format format_{WD_CLOCK_HH_MM};
    bool blink_{true};
    bool show_colon_{true};
    uint32_t last_blink_ms_{0};
    uint32_t epoch_{0};
    int16_t box_height_{0};
};

#endif  // WD_CLOCK_HPP
