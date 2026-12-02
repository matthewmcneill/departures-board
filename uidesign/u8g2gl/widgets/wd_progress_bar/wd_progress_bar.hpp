/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_progress_bar/wd_progress_bar.hpp
 * Description: The progress bar, ported from the legacy progressBarWidget. C++ rather than
 *              u8g2gl_progress_bar because the built-in always frames its box and fills a
 *              2x2 stipple inside it, where the board draws no frame, a 2-pixel bar at the
 *              box's foot (solid: see the quirk in the .cpp) and a truncated message above.
 *
 * Exported Functions/Classes:
 * - wd_progress_bar: the widget
 *   - set_font(), set_text(), set_percent(), set_animate_ms(), set_show_percent_text()
 *   - bind_percent(): the percent from an int subject; bind_text() is u8g2gl_obj's
 *   - tick(), render(): the lifecycle
 */
#ifndef WD_PROGRESS_BAR_HPP
#define WD_PROGRESS_BAR_HPP

#include <cstddef>
#include <cstdint>
#include "u8g2gl/u8g2gl_obj.h"
#include "u8g2gl/u8g2gl_subject.h"
#include "db_legacy_draw.hpp"

class U8G2;

class wd_progress_bar : public u8g2gl_obj {
public:
    /** progressBarWidget::message. */
    static constexpr size_t TEXT_BYTES = 256;

    wd_progress_bar() = default;
    ~wd_progress_bar() override = default;

    void set_font(const uint8_t* font);
    void set_text(const char* text);
    /** @brief setPercent(): animated over animate_ms from where the bar is now. */
    void set_percent(int32_t percent);
    void set_animate_ms(int32_t ms) { animate_ms_ = ms; }
    void set_show_percent_text(bool show);
    bool bind_percent(u8g2gl_subject_int_base* subject);

    uint32_t tick(uint32_t now_ms) override;
    void render(U8G2& display) override;

private:
    static void on_percent_changed(void* binding);

    const uint8_t* font_{nullptr};
    char text_[TEXT_BYTES]{};
    bool show_percent_text_{false};
    int32_t animate_ms_{0};
    int current_{0};
    int start_{0};
    int target_{0};
    uint32_t anim_start_ms_{0};
    uint32_t anim_duration_ms_{0};
    bool start_pending_{false};
};

#endif  // WD_PROGRESS_BAR_HPP
