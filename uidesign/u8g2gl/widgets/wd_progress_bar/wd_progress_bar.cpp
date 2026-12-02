/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_progress_bar/wd_progress_bar.cpp
 * Description: Ported line for line from progressBarWidget::setPercent(), tick() and render().
 *              Quirks kept: the bar is meant to alternate its two rows column by column (a
 *              "checkerboard"), but the draw colour is 1 for both drawHVLine() calls, so every
 *              filled column lights both rows; the animated percent is truncated from a float;
 *              the message is clipped to the box less the bar's 4 rows.
 *              The legacy setPercent() reads millis() when called; here the animation starts
 *              at the next tick after the change, which is the same frame (a change made
 *              before a frame is seen by that frame's tick).
 *
 * Exported Functions/Classes:
 * - wd_progress_bar: see wd_progress_bar.hpp
 */
#include "wd_progress_bar.hpp"

#include <stdio.h>

void wd_progress_bar::set_font(const uint8_t* font) {
    font_ = font;
    u8g2gl_obj::set_font(font);
    mark_dirty();
}

void wd_progress_bar::set_text(const char* text) {
    db_legacy_strlcpy(text_, text != nullptr ? text : "", sizeof(text_));
    mark_dirty();
}

void wd_progress_bar::set_show_percent_text(bool show) {
    show_percent_text_ = show;
    mark_dirty();
}

// setPercent(): clamped to 0-100; with a duration, animate from the current percent.
void wd_progress_bar::set_percent(int32_t percent) {
    int p = static_cast<int>(percent);
    if (p < 0) p = 0;
    if (p > 100) p = 100;
    anim_duration_ms_ = static_cast<uint32_t>(animate_ms_ > 0 ? animate_ms_ : 0);
    if (anim_duration_ms_ > 0) {
        start_ = current_;
        target_ = p;
        start_pending_ = true;
    } else {
        current_ = p;
        target_ = p;
    }
    mark_dirty();
}

bool wd_progress_bar::bind_percent(u8g2gl_subject_int_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_INT, &wd_progress_bar::on_percent_changed);
}

void wd_progress_bar::on_percent_changed(void* binding) {
    auto* self = static_cast<wd_progress_bar*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_int_base*>(binding_subject(binding));
    if (self != nullptr && subject != nullptr) self->set_percent(subject->get());
}

// tick(): move toward the target over the duration.
uint32_t wd_progress_bar::tick(uint32_t now_ms) {
    if (is_hidden()) return U8G2GL_IDLE;
    if (start_pending_) {
        anim_start_ms_ = now_ms;
        start_pending_ = false;
    }
    if (anim_duration_ms_ > 0 && current_ != target_) {
        const uint32_t elapsed = now_ms - anim_start_ms_;
        const int before = current_;
        if (elapsed >= anim_duration_ms_) {
            current_ = target_;
        } else {
            const float progress = static_cast<float>(elapsed) / static_cast<float>(anim_duration_ms_);
            current_ = static_cast<int>(static_cast<float>(start_) + static_cast<float>(target_ - start_) * progress);
        }
        if (current_ != before) mark_dirty();
        return current_ != target_ ? 0 : U8G2GL_IDLE;
    }
    return U8G2GL_IDLE;
}

// render(): clear the box, the message centred and truncated above, the bar at the foot.
void wd_progress_bar::render(U8G2& display) {
    const int x = get_x();
    const int y = get_y();
    const int w = get_w() > 0 ? get_w() : DB_LEGACY_SCREEN_WIDTH;
    const int h = get_h() > 0 ? get_h() : 20;
    db_legacy_blank(display, x, y, w, h);
    db_legacy_state saver(display);
    db_legacy_font(display, font_);

    // --- Step 1: The message ---
    char scratch[32];
    const char* bound = bound_text(scratch, sizeof(scratch));
    const char* message = bound != nullptr ? bound : text_;
    if (message[0] != '\0' || show_percent_text_) {
        char full[128];
        if (show_percent_text_) {
            if (message[0] != '\0') snprintf(full, sizeof(full), "%s %d%%", message, current_);
            else snprintf(full, sizeof(full), "%d%%", current_);
        } else {
            db_legacy_strlcpy(full, message, sizeof(full));
        }
        db_legacy_text(display, full, x, y, w, h - 4, DB_ALIGN_CENTER, true);
    }

    // --- Step 2: The bar: clear two rows, then fill a column per percent of the width ---
    const int bar_y = y + h - 4;
    const int fill = (current_ * w) / 100;
    bool toggle = false;
    display.setDrawColor(0);
    display.drawBox(x, bar_y, w, 2);
    display.setDrawColor(1);
    for (int i = 0; i < fill; i++) {
        if (toggle) {
            display.drawHVLine(x + i, bar_y, 1, 1);
            display.drawHVLine(x + i, bar_y + 1, 1, 0);
        } else {
            display.drawHVLine(x + i, bar_y, 1, 0);
            display.drawHVLine(x + i, bar_y + 1, 1, 1);
        }
        toggle = !toggle;
    }
}
