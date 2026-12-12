/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_train_formation/wd_train_formation.cpp
 * Description: trainFormationWidget::tick() and render(), cleaned up in DB-2 WO5b. Fixed: the
 *              facility icons cycle every 1.5 s, as the board meant them to (quirk 11; its
 *              clock was never advanced); one coach width, 15 px, decides the marquee and draws
 *              the coaches (quirk 12; tick() clamped a fitted width the drawing never used);
 *              the marquee clips with U8G2GL's nested clip guard, which restores the clip, where
 *              the board set one and reset it to the panel (gap 8). Kept: the nose rises 3 px
 *              above the body (quirk 13). Text is drawn with U8G2 directly, centred in a coach.
 *
 * Exported Functions/Classes:
 * - wd_train_formation: see wd_train_formation.hpp
 */
#include "wd_train_formation.hpp"

#include <stdio.h>
#include <U8g2lib.h>
#include "u8g2gl/u8g2gl_core.h"

namespace {
constexpr int NOSE_W = 5;              // the nose's base, overlapping the body by a pixel
constexpr int COACH_W = 15;            // a coach, its divider included (MIN_COACH_WIDTH)
constexpr int INNER_W = COACH_W - 1;   // a coach inside its divider
constexpr int TRAIN_H = 11;            // 9 inside + 2 borders
constexpr uint32_t ICON_CYCLE_MS = 1500;  // each of a coach's facility icons in turn

// The firmware's text drawing: transparent glyphs, the reference height over every glyph
// (DisplayManager::begin(), displayManager.cpp:99-100).
void use_font(U8G2& display, const uint8_t* font) {
    if (font != nullptr) display.setFont(font);
    display.setFontRefHeightAll();
    display.setFontMode(1);
}
}  // namespace

void wd_train_formation::set_font(const uint8_t* font) {
    font_ = font;
    u8g2gl_obj::set_font(font);
    mark_dirty();
}

void wd_train_formation::set_icon_font(const uint8_t* font) {
    icon_font_ = font;
    mark_dirty();
}

void wd_train_formation::set_max_coaches(int16_t /*n*/) {}

void wd_train_formation::begin() {
    staged_ = 0;
}

// One coach: the fields of the legacy NrCoachFormation the widget reads.
bool wd_train_formation::add_coach(int32_t number, const char* class_type, bool wheelchair, bool bike, int32_t loading_pct) {
    if (staged_ >= rows_.capacity()) return false;
    const bool first = class_type != nullptr && (class_type[0] == 'f' || class_type[0] == 'F');
    rows_.set_int(staged_, 0, number);
    rows_.set_enum(staged_, 1, first ? 1 : 0);
    rows_.set_bool(staged_, 2, wheelchair);
    rows_.set_bool(staged_, 3, bike);
    rows_.set_int(staged_, 4, loading_pct);
    staged_++;
    return true;
}

// setFormationData(): new coaches, with the mode and marquee carrying on.
void wd_train_formation::commit() {
    count_ = staged_;
    mark_dirty();
}

void wd_train_formation::attach_rows(uint8_t data_index, const u8g2gl_rows& rows) {
    if (data_index != 0) return;
    rows_ = rows;
    staged_ = 0;
    count_ = 0;
    mark_dirty();
}

// The nose and every coach at 15 px.
int wd_train_formation::total_w() const {
    return NOSE_W + static_cast<int>(count_) * COACH_W;
}

// The coaches do not fit the box: one width decides it and draws them (quirk 12).
bool wd_train_formation::is_marquee() const {
    return total_w() > get_w();
}

// trainFormationWidget::tick(): the marquee a pixel per step, changing mode each time it
// wraps; otherwise the mode changes every interval. The facility icons step every 1.5 s.
uint32_t wd_train_formation::tick(uint32_t now_ms) {
    if (count_ == 0) return U8G2GL_IDLE;

    // --- Step 1: The facility icon shown, from the time (quirk 11, fixed) ---
    const uint32_t step = now_ms / ICON_CYCLE_MS;
    if (step != icon_step_) {
        icon_step_ = step;
        if (mode_ == MODE_FACILITIES) mark_dirty();
    }

    // --- Step 2: The marquee, or the mode's interval ---
    uint32_t period;
    if (is_marquee()) {
        if (now_ms - last_animation_ms_ >= static_cast<uint32_t>(step_ms_)) {
            scroll_offset_ -= 1;
            if (scroll_offset_ < -total_w()) {
                scroll_offset_ = get_w();
                mode_ = static_cast<mode>((mode_ + 1) % 3);
            }
            last_animation_ms_ = now_ms;
            mark_dirty();
        }
        period = static_cast<uint32_t>(step_ms_);
    } else {
        if (scroll_offset_ != 0) mark_dirty();
        scroll_offset_ = 0;
        if (now_ms - last_animation_ms_ >= static_cast<uint32_t>(interval_ms_)) {
            mode_ = static_cast<mode>((mode_ + 1) % 3);
            last_animation_ms_ = now_ms;
            mark_dirty();
        }
        period = static_cast<uint32_t>(interval_ms_);
    }

    // --- Step 3: The next deadline: the step or interval, or the next icon ---
    const uint32_t since = now_ms - last_animation_ms_;
    uint32_t next = since >= period ? 0 : period - since;
    if (mode_ == MODE_FACILITIES) {
        const uint32_t to_icon = ICON_CYCLE_MS - now_ms % ICON_CYCLE_MS;
        if (to_icon < next) next = to_icon;
    }
    return next;
}

// drawText(..., CENTER) in one coach: the text centred in the coach's inside, y_offset below
// the train's top, clipped to the coach.
void wd_train_formation::draw_centred(U8G2& display, const uint8_t* font, const char* text, int x, int y,
                                      int y_offset) const {
    u8g2gl_nested_clip clip(display, u8g2gl_rect{static_cast<int16_t>(x), static_cast<int16_t>(y),
                                                 static_cast<int16_t>(INNER_W), static_cast<int16_t>(TRAIN_H)});
    if (!clip.drawable()) return;
    use_font(display, font);
    const int text_w = display.getUTF8Width(text);
    display.drawUTF8(x + (INNER_W - text_w) / 2, y + y_offset, text);
}

// trainFormationWidget::render(): the body as a rounded frame, the nose, the dividers,
// then each coach's number, gauge or icon for the mode.
void wd_train_formation::render(U8G2& display) {
    if (count_ == 0) return;
    const int n = static_cast<int>(count_);
    const int x = get_x();
    const int y = get_y();
    const int train_y = y + (get_h() - TRAIN_H) / 2;
    const bool marquee = is_marquee();

    // --- Step 1: Position, and the box as the clip (the marquee runs past it), restored on return ---
    u8g2gl_nested_clip clip(display, u8g2gl_rect{get_x(), get_y(), get_w(), get_h()});
    if (!clip.drawable()) return;
    const int draw_x = marquee ? x + 1 + scroll_offset_ : x + 1;

    // --- Step 2: Body, nose and dividers ---
    int current_x = draw_x;
    display.setDrawColor(1);
    display.drawRFrame(current_x + NOSE_W, train_y, n * COACH_W, TRAIN_H, 2);
    display.drawTriangle(current_x + 1, train_y + 10, current_x + 1 + NOSE_W, train_y - 3,
                         current_x + 1 + NOSE_W, train_y + 10);
    display.drawLine(current_x + 3, train_y + 10, current_x + 5, train_y + 10);
    for (int i = 1; i < n; ++i) {
        const int div_x = current_x + NOSE_W + i * COACH_W;
        display.drawLine(div_x, train_y, div_x, train_y + TRAIN_H - 1);
    }
    current_x += NOSE_W;

    // --- Step 3: Each coach, by mode ---
    for (int i = 0; i < n; ++i) {
        const int inner_x = current_x + 1;
        const size_t r = static_cast<size_t>(i);
        if (mode_ == MODE_NUMBER) {
            char number[4];
            snprintf(number, sizeof(number), "%d", static_cast<int>(static_cast<uint8_t>(rows_.get_int(r, 0))));
            draw_centred(display, font_, number, inner_x, train_y, 2);
        } else if (mode_ == MODE_FACILITIES) {
            const char* icons[3];
            uint32_t count = 0;
            if (rows_.get_enum(r, 1) == 1) icons[count++] = "\xee\x80\x81";
            if (rows_.get_bool(r, 2)) icons[count++] = "\xee\x80\x82";
            if (rows_.get_bool(r, 3)) icons[count++] = "\xee\x80\x83";
            if (count > 0) draw_centred(display, icon_font_, icons[icon_step_ % count], inner_x, train_y, 8);
        } else {
            const int pct = static_cast<int>(rows_.get_int(r, 4));
            int fill = (9 * pct) / 100;
            if (fill > 9) fill = 9;
            if (fill > 0) display.drawBox(inner_x, (train_y + TRAIN_H - 1) - fill, INNER_W, fill);
        }
        current_x += COACH_W;
    }
}
