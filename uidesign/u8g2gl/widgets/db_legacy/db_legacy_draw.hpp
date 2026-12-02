/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/db_legacy/db_legacy_draw.hpp
 * Description: The legacy board's text drawing (modules/displayManager/widgets/
 *              drawingPrimitives.cpp), ported so the DB-1 widgets draw the same pixels as
 *              the firmware. Header-only (inline), so every widget that includes it compiles
 *              its own copy and no widget depends on another's unit.
 *
 *              The firmware draws with transparent glyphs and the font reference height over
 *              every glyph (DisplayManager::begin(), displayManager.cpp:99-100: setFontMode(1),
 *              setFontRefHeightAll()). db_legacy_font() applies both after every font change.
 *              (WO2-WO4 set U8G2's default "text" height here, which is what layoutsim draws
 *              with; WO5 found the firmware's setting and moved to it.)
 *
 * Exported Functions/Classes:
 * - db_legacy_align: The legacy TextAlign values (0 left, 1 center, 2 right)
 * - db_legacy_state: RAII save/restore of font, draw colour and clip (U8g2StateSaver)
 * - db_legacy_font(): setFont() in the firmware's reference height and font mode
 * - db_legacy_blank(): blankArea()
 * - db_legacy_text(): drawText(), truncation with "..." included
 * - db_legacy_strlcpy(): strlcpy(), which not every libc provides
 */
#ifndef DB_LEGACY_DRAW_HPP
#define DB_LEGACY_DRAW_HPP

#include <stdint.h>
#include <string.h>

#if __has_include(<U8g2lib.h>)
#include <U8g2lib.h>
#elif __has_include("U8g2lib.h")
#include "U8g2lib.h"
#endif

/** The legacy TextAlign values, as the layout JSON writes them. */
enum db_legacy_align : uint8_t { DB_ALIGN_LEFT = 0, DB_ALIGN_CENTER = 1, DB_ALIGN_RIGHT = 2 };

/** The panel width the legacy code assumes when a width is unset (SCREEN_WIDTH). */
static constexpr int DB_LEGACY_SCREEN_WIDTH = 256;

/**
 * @brief strlcpy(): copies at most size-1 bytes and terminates.
 */
inline void db_legacy_strlcpy(char* dst, const char* src, size_t size) {
    if (size == 0) return;
    size_t i = 0;
    for (; src != nullptr && src[i] != '\0' && i + 1 < size; ++i) dst[i] = src[i];
    dst[i] = '\0';
}

/**
 * @brief Sets a font as the firmware draws it: transparent glyphs, the reference height
 *        over every glyph (displayManager.cpp:99-100). Null leaves the font unchanged.
 */
inline void db_legacy_font(U8G2& display, const uint8_t* font) {
    if (font != nullptr) display.setFont(font);
    display.setFontRefHeightAll();
    display.setFontMode(1);
}

/**
 * @brief U8g2StateSaver: saves the font, draw colour and clip window, and restores them
 *        when it leaves scope.
 */
class db_legacy_state {
public:
    explicit db_legacy_state(U8G2& display) : display_(display) {
        u8g2_t* u8g2 = display.getU8g2();
        font_ = u8g2->font;
        draw_color_ = u8g2->draw_color;
        clip_x0_ = u8g2->clip_x0;
        clip_y0_ = u8g2->clip_y0;
        clip_x1_ = u8g2->clip_x1;
        clip_y1_ = u8g2->clip_y1;
    }
    ~db_legacy_state() {
        if (font_ != nullptr) db_legacy_font(display_, font_);
        display_.setDrawColor(draw_color_);
        display_.setClipWindow(clip_x0_, clip_y0_, clip_x1_, clip_y1_);
    }
    db_legacy_state(const db_legacy_state&) = delete;
    db_legacy_state& operator=(const db_legacy_state&) = delete;

private:
    U8G2& display_;
    const uint8_t* font_;
    uint8_t draw_color_;
    u8g2_uint_t clip_x0_, clip_y0_, clip_x1_, clip_y1_;
};

/**
 * @brief blankArea(): clears a box in draw colour 0.
 */
inline void db_legacy_blank(U8G2& display, int x, int y, int w, int h) {
    db_legacy_state saver(display);
    display.setDrawColor(0);
    display.drawBox(x, y, w, h);
}

/**
 * @brief drawText(): draws a string aligned in a box, clipped to the box intersected
 *        with the current clip, optionally truncated with "...". A literal port, quirks
 *        included: a right-aligned string ends one pixel short of the box, and the clip's
 *        second corner is written as x + w - 1 although U8G2 treats it as exclusive.
 *
 * @param font      Font to draw in, or nullptr for the current one.
 * @param y_offset  Added to y when drawing (not when clipping).
 */
inline void db_legacy_text(U8G2& display, const char* message, int x, int y, int w, int h, uint8_t align,
                           bool truncate, const uint8_t* font = nullptr, int y_offset = 0) {
    // --- Step 1: State, font, and the unsized short cut ---
    db_legacy_state saver(display);
    if (font != nullptr) db_legacy_font(display, font);
    if (message == nullptr) return;
    if (align == DB_ALIGN_LEFT && !truncate && w == -1 && h == -1) {
        display.drawUTF8(x, y, message);
        return;
    }
    if (w == -1) w = DB_LEGACY_SCREEN_WIDTH - x;
    if (h == -1) h = display.getMaxCharHeight();

    // --- Step 2: Alignment ---
    int draw_x = x;
    int text_w = 0;
    if (align != DB_ALIGN_LEFT || truncate) {
        text_w = display.getUTF8Width(message);
        if (align == DB_ALIGN_CENTER) {
            draw_x += (w - text_w) / 2;
        } else if (align == DB_ALIGN_RIGHT) {
            draw_x += (w - text_w) - 1;
        }
    }

    // --- Step 3: The clip: the box intersected with the current clip ---
    u8g2_t* u8g2 = display.getU8g2();
    u8g2_uint_t new_x0 = (x > u8g2->clip_x0) ? x : u8g2->clip_x0;
    u8g2_uint_t new_y0 = (y > u8g2->clip_y0) ? y : u8g2->clip_y0;
    u8g2_uint_t new_x1 = ((x + w - 1) < u8g2->clip_x1) ? (x + w - 1) : u8g2->clip_x1;
    u8g2_uint_t new_y1 = ((y + h - 1) < u8g2->clip_y1) ? (y + h - 1) : u8g2->clip_y1;
    if (new_x0 <= new_x1 && new_y0 <= new_y1) {
        display.setClipWindow(new_x0, new_y0, new_x1, new_y1);
    } else {
        display.setClipWindow(0, 0, 0, 0);
    }

    // --- Step 4: Draw, truncated to fit when asked ---
    if (truncate && text_w > w) {
        char buf[256];
        db_legacy_strlcpy(buf, message, sizeof(buf));
        int ellipsis_w = display.getUTF8Width("...");
        while (strlen(buf) > 0 && display.getUTF8Width(buf) > (w - ellipsis_w)) {
            buf[strlen(buf) - 1] = '\0';
        }
        size_t len = strlen(buf);
        if (len + 4 <= sizeof(buf)) memcpy(buf + len, "...", 4);
        display.drawUTF8(draw_x, y + y_offset, buf);
    } else {
        display.drawUTF8(draw_x, y + y_offset, message);
    }
}

#endif  // DB_LEGACY_DRAW_HPP
