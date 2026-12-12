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
 * Description: The split of locationAndFiltersWidget::render(), on the view's labels. The
 *              labels draw, shorten and scroll; this class only measures the name, with the
 *              UTF-8 width (quirk 9, fixed in DB-2 WO4b), and sets their boxes.
 *
 * Exported Functions/Classes:
 * - wd_location_filters: see wd_location_filters.hpp
 */
#include "wd_location_filters.hpp"

#include <U8g2lib.h>

namespace {

// A label holds a pointer to its text, and a bound subject's new value arrives at the same
// pointer, rewritten in place: refresh_text() tells the label to re-measure it.
void show_text(u8g2gl_label* label, const char* text) {
    if (label == nullptr) return;
    if (label->get_text() == text) {
        label->refresh_text();
    } else {
        label->set_text(text);
    }
}

}  // namespace

void wd_location_filters::set_location(const char* text) {
    show_text(location_text, text);
    needs_split_ = true;
    mark_dirty();
}

void wd_location_filters::set_filters(const char* text) {
    show_text(filters_text, text);
}

void wd_location_filters::set_max_location_pct(int32_t pct) {
    max_location_pct_ = pct;
    needs_split_ = true;
    mark_dirty();
}

// Runs before the labels', which are drawn after their parent, so they draw in the boxes set
// here on this frame.
void wd_location_filters::render(U8G2& display) {
    if (!needs_split_ || location_text == nullptr || filters_text == nullptr) return;
    needs_split_ = false;

    // --- Step 1: The name's share: its width + 4, at most max_location_pct of the box ---
    const uint8_t* font = location_text->get_resolved_style().font;
    const char* name = location_text->get_text();
    int raw = 4;
    if (font != nullptr && name != nullptr) {
        display.setFont(font);
        raw += display.getUTF8Width(name);
    }
    const int max_w = (get_w() * max_location_pct_) / 100;
    const int16_t name_w = static_cast<int16_t>(raw > max_w ? max_w : raw);

    // --- Step 2: The boxes: the name from the left, the filters in the rest ---
    location_text->set_w(name_w);
    filters_text->set_coords(static_cast<int16_t>(get_x() + name_w), filters_text->get_y(),
                             static_cast<int16_t>(get_w() - name_w), filters_text->get_h());
}
