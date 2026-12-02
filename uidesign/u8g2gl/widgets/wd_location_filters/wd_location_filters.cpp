/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_location_filters/wd_location_filters.cpp
 * Description: Ported line for line from locationAndFiltersWidget::setLocation(),
 *              setFilters(), tick() and render(). Quirks kept: the layout, and the reset of
 *              the scroll, happen at the first render after a change; the marquee's speed
 *              depends on the frame cadence (a step is due 40 ms after the last); the
 *              filters are clipped to the area's x + w - 1.
 *
 * Exported Functions/Classes:
 * - wd_location_filters: see wd_location_filters.hpp
 */
#include "wd_location_filters.hpp"

void wd_location_filters::set_font(const uint8_t* font) {
    if (font_ == font) return;
    font_ = font;
    u8g2gl_obj::set_font(font);
    needs_layout_ = true;
    mark_dirty();
}

// setLocation(): a change re-lays the header out at the next draw.
void wd_location_filters::set_location(const char* text) {
    if (text == nullptr) {
        location_[0] = '\0';
    } else if (strcmp(location_, text) != 0) {
        db_legacy_strlcpy(location_, text, sizeof(location_));
        needs_layout_ = true;
    }
    mark_dirty();
}

// setFilters(): as setLocation().
void wd_location_filters::set_filters(const char* text) {
    if (text == nullptr) {
        filters_[0] = '\0';
    } else if (strcmp(filters_, text) != 0) {
        db_legacy_strlcpy(filters_, text, sizeof(filters_));
        needs_layout_ = true;
    }
    mark_dirty();
}

void wd_location_filters::set_max_location_pct(int32_t pct) { max_location_pct_ = pct; needs_layout_ = true; }
void wd_location_filters::set_initial_delay_ms(int32_t ms) { initial_delay_ms_ = ms; }
void wd_location_filters::set_scroll_step_ms(int32_t ms) { step_ms_ = ms; }

bool wd_location_filters::bind_location(u8g2gl_subject_string_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_STRING, &wd_location_filters::on_location_changed);
}

bool wd_location_filters::bind_filters(u8g2gl_subject_string_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_STRING, &wd_location_filters::on_filters_changed);
}

void wd_location_filters::on_location_changed(void* binding) {
    auto* self = static_cast<wd_location_filters*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_string_base*>(binding_subject(binding));
    if (self != nullptr && subject != nullptr) self->set_location(subject->get());
}

void wd_location_filters::on_filters_changed(void* binding) {
    auto* self = static_cast<wd_location_filters*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_string_base*>(binding_subject(binding));
    if (self != nullptr && subject != nullptr) self->set_filters(subject->get());
}

// locationAndFiltersWidget::tick(): only while the filters need to scroll.
uint32_t wd_location_filters::tick(uint32_t now_ms) {
    if (is_hidden() || !needs_scroll_) return needs_layout_ ? 0 : U8G2GL_IDLE;
    if (last_scroll_ms_ == 0) {
        last_scroll_ms_ = now_ms + static_cast<uint32_t>(initial_delay_ms_);
        return static_cast<uint32_t>(initial_delay_ms_) + 1;
    }
    if (now_ms > last_scroll_ms_) {
        scroll_x_++;
        const int area_w = get_w() - location_width_;
        if (scroll_x_ > filters_width_ + 20) scroll_x_ = -area_w;
        last_scroll_ms_ = now_ms + static_cast<uint32_t>(step_ms_);
        mark_dirty();
    }
    return last_scroll_ms_ + 1 > now_ms ? last_scroll_ms_ + 1 - now_ms : 0;
}

// locationAndFiltersWidget::render(): lay out after a change, clear the box, draw the
// name truncated in its share, then the filters, scrolled when they do not fit.
void wd_location_filters::render(U8G2& display) {
    if (font_ == nullptr) return;
    db_legacy_state saver(display);
    db_legacy_font(display, font_);
    const int x = get_x();
    const int y = get_y();
    const int w = get_w();
    const int h = get_h();

    // --- Step 1: The split, measured at the first draw after a change ---
    if (needs_layout_) {
        const int raw = display.getStrWidth(location_) + 4;
        const int max_w = (w * max_location_pct_) / 100;
        location_width_ = raw > max_w ? max_w : raw;
        filters_width_ = display.getStrWidth(filters_);
        needs_scroll_ = filters_width_ > (w - location_width_);
        scroll_x_ = 0;
        last_scroll_ms_ = 0;
        needs_layout_ = false;
    }

    // --- Step 2: Draw ---
    const int area_w = w - location_width_;
    db_legacy_blank(display, x, y, w, h);
    db_legacy_text(display, location_, x, y, location_width_, h, DB_ALIGN_LEFT, true);
    if (filters_[0] != '\0') {
        const int filters_x = x + location_width_;
        if (needs_scroll_) {
            display.setClipWindow(filters_x, y, filters_x + area_w - 1, y + h - 1);
            db_legacy_text(display, filters_, filters_x - scroll_x_, y, filters_width_ + scroll_x_, h, DB_ALIGN_LEFT, false);
        } else {
            db_legacy_text(display, filters_, filters_x, y, area_w, h, DB_ALIGN_LEFT, false);
        }
    }
}
