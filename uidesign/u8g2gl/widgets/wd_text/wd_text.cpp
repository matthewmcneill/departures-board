/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_text/wd_text.cpp
 * Description: labelWidget::render() and the drawText() call a layout's text primitive
 *              generates (gen_layout_cpp.py), ported. A bound text is copied into the
 *              128-byte buffer labelWidget::setText() fills, so it is cut where the board cuts
 *              it; nothing is drawn for an empty text.
 *
 * Exported Functions/Classes:
 * - wd_text: see wd_text.hpp
 */
#include "wd_text.hpp"

void wd_text::set_font(const uint8_t* font) {
    font_ = font;
    u8g2gl_obj::set_font(font);
    mark_dirty();
}

void wd_text::set_text(const char* text) {
    db_legacy_strlcpy(text_, text != nullptr ? text : "", sizeof(text_));
    mark_dirty();
}

void wd_text::set_valign(wd_text_valign valign) {
    valign_ = valign;
    mark_dirty();
}

void wd_text::set_truncate(bool truncate) {
    truncate_ = truncate;
    mark_dirty();
}

void wd_text::set_box_height(int16_t height) {
    box_height_ = height;
    mark_dirty();
}

void wd_text::render(U8G2& display) {
    // --- Step 1: The text: a binding's, else the literal, in labelWidget's buffer ---
    char scratch[32];
    char text[TEXT_BYTES];
    const char* bound = bound_text(scratch, sizeof(scratch));
    db_legacy_strlcpy(text, bound != nullptr ? bound : text_, sizeof(text));
    if (font_ == nullptr || text[0] == '\0') return;

    // --- Step 2: labelWidget centres by the font's ascent - descent; a primitive does not ---
    db_legacy_state saver(display);
    db_legacy_font(display, font_);
    const int h = box_height_ > 0 ? box_height_ : get_h();
    int y_offset = 0;
    if (valign_ == WD_TEXT_CENTER && h > 0) {
        const int font_h = display.getAscent() - display.getDescent();
        y_offset = (h - font_h) / 2;
    }

    // --- Step 3: drawText() ---
    const u8g2gl_align_t align = get_resolved_style().align;
    const uint8_t legacy_align = align == U8G2GL_ALIGN_CENTER ? DB_ALIGN_CENTER : align == U8G2GL_ALIGN_RIGHT ? DB_ALIGN_RIGHT : DB_ALIGN_LEFT;
    db_legacy_text(display, text, get_x(), get_y(), get_w(), h, legacy_align, truncate_, nullptr, y_offset);
}
