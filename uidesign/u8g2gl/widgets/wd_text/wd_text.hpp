/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_text/wd_text.hpp
 * Description: One line of text drawn with the firmware's drawText(): the general widget
 *              for the board's text that u8g2gl_label does not draw identically. `valign
 *              top` is a layout's `text` primitive and the system boards' drawText() calls;
 *              `valign center` is labelWidget::render(). Both use the firmware's font
 *              settings (db_legacy_font()).
 *
 * Exported Functions/Classes:
 * - wd_text_valign: WD_TEXT_TOP, WD_TEXT_CENTER
 * - wd_text: the widget
 *   - set_font(), set_text(), set_valign(), set_truncate(), set_box_height(); bind_text()
 *     is u8g2gl_obj's
 *   - render(): the lifecycle
 */
#ifndef WD_TEXT_HPP
#define WD_TEXT_HPP

#include <cstddef>
#include <cstdint>
#include "u8g2gl/u8g2gl_obj.h"
#include "db_legacy_draw.hpp"

class U8G2;

enum wd_text_valign : uint8_t { WD_TEXT_TOP = 0, WD_TEXT_CENTER = 1 };

class wd_text : public u8g2gl_obj {
public:
    /** labelWidget's textBuffer. */
    static constexpr size_t TEXT_BYTES = 128;

    wd_text() = default;
    ~wd_text() override = default;

    void set_font(const uint8_t* font);
    void set_text(const char* text);
    void set_valign(wd_text_valign valign);
    void set_truncate(bool truncate);
    /** @brief The board's box height when the box runs off the panel; 0 uses the height. */
    void set_box_height(int16_t height);

    void render(U8G2& display) override;

private:
    const uint8_t* font_{nullptr};
    char text_[TEXT_BYTES]{};
    wd_text_valign valign_{WD_TEXT_TOP};
    bool truncate_{false};
    int16_t box_height_{0};
};

#endif  // WD_TEXT_HPP
