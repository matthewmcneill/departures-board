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
 * Description: Ported line for line from trainFormationWidget::tick() and render(). Quirks
 *              kept (WO2-REPORT.md lists them): tick() decides the marquee from the coach width
 *              that fits (clamped to 15-20 px) while render() draws every coach 15 px wide and
 *              decides its own marquee from that; the facility icon is meant to cycle every
 *              1.5 s but the time it reads is never advanced, so the first icon always shows;
 *              the nose is drawn 3 px above the body.
 *
 * Exported Functions/Classes:
 * - wd_train_formation: see wd_train_formation.hpp
 */
#include "wd_train_formation.hpp"

#include <stdio.h>

namespace {
constexpr int NOSE_W = 5;        // the nose's base, overlapping the body by a pixel
constexpr int MIN_COACH_W = 15;  // MIN_COACH_WIDTH
constexpr int MAX_COACH_W = 20;  // MAX_COACH_WIDTH
constexpr int TRAIN_H = 11;      // 9 inside + 2 borders
constexpr int DRAWN_COACH_W = 15;  // render()'s fixed carriage width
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

// trainFormationWidget::tick(): the marquee a pixel per step, changing mode each time it
// wraps; otherwise the mode changes every interval.
uint32_t wd_train_formation::tick(uint32_t now_ms) {
    if (count_ == 0) return U8G2GL_IDLE;
    const int n = static_cast<int>(count_);
    int coach_w = (get_w() - NOSE_W) / n;
    bool marquee = false;
    if (coach_w > MAX_COACH_W) {
        coach_w = MAX_COACH_W;
    } else if (coach_w < MIN_COACH_W) {
        coach_w = MIN_COACH_W;
        marquee = true;
    }
    const int total_w = NOSE_W + n * coach_w;

    if (marquee) {
        if (now_ms - last_animation_ms_ >= static_cast<uint32_t>(step_ms_)) {
            scroll_offset_ -= 1;
            if (scroll_offset_ < -total_w) {
                scroll_offset_ = get_w();
                mode_ = static_cast<mode>((mode_ + 1) % 3);
            }
            last_animation_ms_ = now_ms;
            mark_dirty();
        }
        const uint32_t since = now_ms - last_animation_ms_;
        return since >= static_cast<uint32_t>(step_ms_) ? 0 : static_cast<uint32_t>(step_ms_) - since;
    }
    if (scroll_offset_ != 0) mark_dirty();
    scroll_offset_ = 0;
    if (now_ms - last_animation_ms_ >= static_cast<uint32_t>(interval_ms_)) {
        mode_ = static_cast<mode>((mode_ + 1) % 3);
        last_animation_ms_ = now_ms;
        mark_dirty();
    }
    const uint32_t since = now_ms - last_animation_ms_;
    return since >= static_cast<uint32_t>(interval_ms_) ? 0 : static_cast<uint32_t>(interval_ms_) - since;
}

// trainFormationWidget::render(): the body as a rounded frame, the nose, the dividers,
// then each coach's number, gauge or icon for the mode.
void wd_train_formation::render(U8G2& display) {
    if (count_ == 0) return;
    const int n = static_cast<int>(count_);
    const int x = get_x();
    const int y = get_y();
    const int w = get_w();
    const int h = get_h();
    const int train_y = y + (h - TRAIN_H) / 2;
    const int total_w = NOSE_W + n * DRAWN_COACH_W;
    const bool marquee = total_w > w;

    // --- Step 1: Position, and the marquee's clip ---
    int draw_x = x + 1;
    if (marquee) {
        display.setClipWindow(x, y, x + w, y + h);
        draw_x = x + 1 + scroll_offset_;
    }

    // --- Step 2: Body, nose and dividers ---
    int current_x = draw_x;
    const int body_w = n * DRAWN_COACH_W;
    display.drawRFrame(current_x + NOSE_W, train_y, body_w, TRAIN_H, 2);
    display.setDrawColor(1);
    display.drawTriangle(current_x + 1, train_y + 10, current_x + 1 + NOSE_W, train_y - 3,
                         current_x + 1 + NOSE_W, train_y + 10);
    display.drawLine(current_x + 3, train_y + 10, current_x + 5, train_y + 10);
    for (int i = 1; i < n; ++i) {
        const int div_x = current_x + NOSE_W + i * DRAWN_COACH_W;
        display.drawLine(div_x, train_y, div_x, train_y + TRAIN_H - 1);
    }
    current_x += NOSE_W;

    // --- Step 3: Each coach, by mode ---
    for (int i = 0; i < n; ++i) {
        const int inner_w = 14;
        const int inner_x = current_x + 1;
        const size_t r = static_cast<size_t>(i);
        if (mode_ == MODE_NUMBER) {
            char number[4];
            snprintf(number, sizeof(number), "%d", static_cast<int>(static_cast<uint8_t>(rows_.get_int(r, 0))));
            db_legacy_text(display, number, inner_x, train_y, inner_w, TRAIN_H, DB_ALIGN_CENTER, false, font_, 2);
        } else if (mode_ == MODE_FACILITIES) {
            const char* icons[3];
            int count = 0;
            if (rows_.get_enum(r, 1) == 1) icons[count++] = "\xee\x80\x81";
            if (rows_.get_bool(r, 2)) icons[count++] = "\xee\x80\x82";
            if (rows_.get_bool(r, 3)) icons[count++] = "\xee\x80\x83";
            if (count > 0) {
                const char* icon = icons[(current_tick_ms_ / 1500) % static_cast<uint32_t>(count)];
                db_legacy_text(display, icon, inner_x, train_y, inner_w, TRAIN_H, DB_ALIGN_CENTER, false, icon_font_, 8);
            }
        } else {
            const int pct = static_cast<int>(rows_.get_int(r, 4));
            int fill = (9 * pct) / 100;
            if (fill > 9) fill = 9;
            if (fill > 0) display.drawBox(inner_x, (train_y + TRAIN_H - 1) - fill, inner_w, fill);
        }
        current_x += DRAWN_COACH_W;
    }

    // --- Step 4: The legacy widget resets the clip to the whole panel ---
    if (marquee) display.setClipWindow(0, 0, 256, 64);
}
