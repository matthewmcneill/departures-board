/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_message_carousel/wd_message_carousel.hpp
 * Description: The class of the layout + C++ widget <wd_message_carousel> (DB-2 WO4b, formerly
 *              wd_message_pool). Its <view> (wd_message_carousel.xml) holds the label that draws
 *              and scrolls. This class holds the messages (its <data> rows, in the order to show
 *              them) and the interleaved text, and on the label's SCROLL_CYCLE shows the next:
 *              the interleaved text when it is set and due, else the next message, round and
 *              round. The `text` prop is shown first. The binding of `interleaved` is generated
 *              (prop= on <bind>), so the class declares none.
 *
 * Exported Functions/Classes:
 * - wd_message_carousel: the widget
 *   - set_text(), set_interleaved(): the props
 *   - begin(), add_message(), commit(): ingestion (design_spec §9.2)
 *   - attach_rows(), tick(), on_child_event(): the lifecycle
 */
#ifndef WD_MESSAGE_CAROUSEL_HPP
#define WD_MESSAGE_CAROUSEL_HPP

#include <cstddef>
#include <cstdint>
#include "u8g2gl/u8g2gl_rows.h"
#include "wd_message_carousel_view.hpp"

class wd_message_carousel : public wd_message_carousel_view {
public:
    /** The legacy scrollingTextWidget::currentText and interleavedMessage buffers. */
    static constexpr size_t TEXT_BYTES = 512;

    // --- Props ---
    /** @brief Shown now, before the messages (the TfL and Bus attribution). */
    void set_text(const char* text);
    /** @brief Takes effect when the carousel next reaches it. */
    void set_interleaved(const char* text);

    // --- Ingestion (§9.2) ---
    void begin();
    bool add_message(const char* text);
    void commit();

    // --- Lifecycle ---
    void attach_rows(uint8_t data_index, const u8g2gl_rows& rows) override;
    uint32_t tick(uint32_t now_ms) override;
    bool on_child_event(u8g2gl_obj* source, u8g2gl_trigger_t event) override;

private:
    void show(const char* text);
    bool show_next();

    char shown_[TEXT_BYTES]{};        // what the label draws: a copy, so a refill never changes it mid-message
    char interleaved_[TEXT_BYTES]{};

    u8g2gl_rows rows_{};
    size_t staged_{0};
    size_t row_count_{0};
    size_t next_row_{0};
    bool interleaved_next_{true};
};

#endif  // WD_MESSAGE_CAROUSEL_HPP
