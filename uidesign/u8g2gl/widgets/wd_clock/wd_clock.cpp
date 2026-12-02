/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_clock/wd_clock.cpp
 * Description: Ported line for line from clockWidget::tick() and render()
 *              (modules/displayManager/widgets/clockWidget.cpp). Quirks kept: the blink timer
 *              starts from t = 0, so the first toggle is at 500 ms whatever the time; the
 *              seconds' colon is never blinked; widths are measured with getStrWidth(); the
 *              digits are not clipped to the box (a wide clock draws past it).
 *
 * Exported Functions/Classes:
 * - wd_clock: see wd_clock.hpp
 */
#include "wd_clock.hpp"

void wd_clock::set_font(const uint8_t* font) {
    font_ = font;
    u8g2gl_obj::set_font(font);
    mark_dirty();
}

void wd_clock::set_secondary_font(const uint8_t* font) {
    secondary_font_ = font;
    mark_dirty();
}

void wd_clock::set_format(wd_clock_format format) {
    format_ = format;
    mark_dirty();
}

void wd_clock::set_blink(bool enable) {
    blink_ = enable;
    show_colon_ = true;
    mark_dirty();
}

void wd_clock::set_time(int32_t epoch_seconds) {
    const uint32_t value = static_cast<uint32_t>(epoch_seconds);
    if (epoch_ != value) mark_dirty();
    epoch_ = value;
}

void wd_clock::set_box_height(int16_t height) {
    box_height_ = height;
    mark_dirty();
}

bool wd_clock::bind_time(u8g2gl_subject_time_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_TIME, &wd_clock::on_time_changed);
}

void wd_clock::on_time_changed(void* binding) {
    auto* self = static_cast<wd_clock*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_time_base*>(binding_subject(binding));
    if (self == nullptr || subject == nullptr) return;
    if (self->epoch_ != subject->get()) self->mark_dirty();
    self->epoch_ = subject->get();
}

// clockWidget::tick(): the colon toggles each time 500 ms have passed since the last toggle.
uint32_t wd_clock::tick(uint32_t now_ms) {
    if (is_hidden() || !blink_) return U8G2GL_IDLE;
    if (now_ms - last_blink_ms_ >= 500) {
        show_colon_ = !show_colon_;
        last_blink_ms_ = now_ms;
        mark_dirty();
    }
    const uint32_t since = now_ms - last_blink_ms_;
    return since >= 500 ? 0 : 500 - since;
}

// clockWidget::render(): fixed-width digit columns placed by the alignment, centred
// vertically in the box (by the font's ascent - descent), the seconds' bottom aligned with
// the main digits' bottom; the box is cleared first.
void wd_clock::render(U8G2& display) {
    // --- Step 1: Box and font ---
    const int x = get_x();
    const int y = get_y();
    const int render_w = get_w() > 0 ? get_w() : 56;
    const int render_h = box_height_ > 0 ? box_height_ : (get_h() > 0 ? get_h() : 14);
    db_legacy_state saver(display);
    db_legacy_font(display, font_);
    // clockWidget draws unclipped: wider digits run past its box, as on Gadec and Replica,
    // where the last seconds digit lies beyond x + w. U8G2GL clips every element to its
    // bounds before render(), so the firmware's whole-panel clip is restored here.
    display.setMaxClipWindow();

    // --- Step 2: The digits, as strftime("%H"), "%M" and "%S" give them ---
    char hour_str[3] = "--";
    char min_str[3] = "--";
    char sec_str[3] = "--";
    if (epoch_ != U8G2GL_TIME_UNKNOWN) {
        const uint32_t day = epoch_ % 86400U;
        hour_str[0] = static_cast<char>('0' + (day / 3600U) / 10U);
        hour_str[1] = static_cast<char>('0' + (day / 3600U) % 10U);
        min_str[0] = static_cast<char>('0' + ((day % 3600U) / 60U) / 10U);
        min_str[1] = static_cast<char>('0' + ((day % 3600U) / 60U) % 10U);
        sec_str[0] = static_cast<char>('0' + (day % 60U) / 10U);
        sec_str[1] = static_cast<char>('0' + (day % 60U) % 10U);
    }

    // --- Step 3: Widths ---
    const int hour_w = display.getStrWidth(hour_str);
    const int min_w = display.getStrWidth(min_str);
    const int colon_w = display.getStrWidth(":");
    const int max_hour_w = display.getStrWidth("00");
    const int max_min_w = display.getStrWidth("00");
    int sec_w = 0;
    int max_sec_w = 0;
    int sec_colon_w = 0;
    int max_sec_colon_w = 0;
    if (format_ == WD_CLOCK_HH_MM_SS) {
        if (secondary_font_ != nullptr) db_legacy_font(display, secondary_font_);
        sec_w = display.getStrWidth(sec_str);
        max_sec_w = display.getStrWidth("00");
        sec_colon_w = display.getStrWidth(":");
        max_sec_colon_w = display.getStrWidth(":");
        db_legacy_font(display, font_);
    }
    int actual_w = max_hour_w + colon_w + max_min_w + 2;
    if (format_ == WD_CLOCK_HH_MM_SS) actual_w += max_sec_colon_w + max_sec_w + 2;

    // --- Step 4: Placement ---
    const u8g2gl_align_t align = get_resolved_style().align;
    int start_x = x;
    if (align == U8G2GL_ALIGN_CENTER) {
        start_x = x + (render_w - actual_w) / 2;
    } else if (align == U8G2GL_ALIGN_RIGHT) {
        start_x = x + render_w - actual_w - 1;
    }
    const int font_h = display.getAscent() - display.getDescent();
    const int draw_y = y + (render_h - font_h) / 2;
    int sec_draw_y = draw_y;
    if (format_ == WD_CLOCK_HH_MM_SS && secondary_font_ != nullptr) {
        db_legacy_font(display, secondary_font_);
        const int sec_font_h = display.getAscent() - display.getDescent();
        sec_draw_y = draw_y + font_h - sec_font_h;
        db_legacy_font(display, font_);
    }

    // --- Step 5: Clear the box, then draw ---
    db_legacy_blank(display, x, y, render_w, render_h);
    display.drawStr(start_x + (max_hour_w - hour_w), draw_y, hour_str);
    int current_x = start_x + max_hour_w + 1;
    if (show_colon_) display.drawStr(current_x, draw_y, ":");
    current_x += colon_w + 1;
    display.drawStr(current_x + (max_min_w - min_w), draw_y, min_str);
    current_x += max_min_w + 1;
    if (format_ == WD_CLOCK_HH_MM_SS) {
        if (secondary_font_ != nullptr) db_legacy_font(display, secondary_font_);
        display.drawStr(current_x + (max_sec_colon_w - sec_colon_w) / 2, sec_draw_y, ":");
        current_x += max_sec_colon_w + 1;
        display.drawStr(current_x + (max_sec_w - sec_w), sec_draw_y, sec_str);
        if (secondary_font_ != nullptr) db_legacy_font(display, font_);
    }
}
