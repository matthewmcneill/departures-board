/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_message_pool/wd_message_pool.hpp
 * Description: The message line, ported from the legacy scrollingMessagePoolWidget and the
 *              scrollingTextWidget it extends (modules/displayManager/widgets/). Each message
 *              is scrolled through once, from the left edge after a 3 s hold, one pixel per
 *              step until it has gone 30 px past its end; a message that fits is centred and
 *              held for 5 s. Then the next: the interleaved message, then the next pool
 *              message, alternating, pool after pool.
 *
 *              The legacy widget holds pointers to live MessagePools. Here the pools are the
 *              rows of one <data>, in carousel order, a pool being a run of rows with the same
 *              `pool` number; the widget walks them exactly as the legacy loop walks its pools.
 *
 * Exported Functions/Classes:
 * - wd_message_pool: the widget
 *   - set_font(), set_max_messages(), set_max_message_chars(), set_initial_delay_ms(),
 *     set_scroll_step_ms(), set_static_dwell_ms(): the props
 *   - set_initial_text(): the first message (the TfL and Bus attribution)
 *   - set_interleaved(), bind_interleaved(): the interleaved message
 *   - begin(), add_message(), commit(): ingestion (design_spec §9.2)
 *   - attach_rows(), tick(), render(): the lifecycle
 */
#ifndef WD_MESSAGE_POOL_HPP
#define WD_MESSAGE_POOL_HPP

#include <cstddef>
#include <cstdint>
#include "u8g2gl/u8g2gl_obj.h"
#include "u8g2gl/u8g2gl_rows.h"
#include "u8g2gl/u8g2gl_subject.h"
#include "db_legacy_draw.hpp"

class U8G2;

class wd_message_pool : public u8g2gl_obj {
public:
    /** The legacy scrollingTextWidget::currentText and interleavedMessage buffers. */
    static constexpr size_t TEXT_BYTES = 512;
    /** Pools the run index keeps; the board has two. */
    static constexpr size_t MAX_POOLS = 8;

    wd_message_pool() = default;
    ~wd_message_pool() override = default;

    // --- Props ---
    void set_font(const uint8_t* font);
    void set_max_messages(int16_t n);         ///< Sizes the generated storage; no run-time effect
    void set_max_message_chars(int16_t n);    ///< Sizes the generated storage; no run-time effect
    void set_initial_delay_ms(int32_t ms);
    void set_scroll_step_ms(int32_t ms);
    void set_static_dwell_ms(int32_t ms);

    /** @brief scrollingTextWidget::setText() from the board: shown now, before the carousel. */
    void set_initial_text(const char* text);
    /** @brief setInterleavedMessage(): takes effect when the carousel next reaches it. */
    void set_interleaved(const char* text);
    bool bind_interleaved(u8g2gl_subject_string_base* subject);

    // --- Ingestion (§9.2) ---
    void begin();
    bool add_message(int32_t pool, const char* text);
    void commit();

    // --- Lifecycle ---
    void attach_rows(uint8_t data_index, const u8g2gl_rows& rows) override;
    uint32_t tick(uint32_t now_ms) override;
    void render(U8G2& display) override;

private:
    static void on_interleaved_changed(void* binding);

    // scrollingTextWidget
    void set_text(const char* text);
    void reset_scroll();
    void layout(U8G2& display);
    void scroll_tick(uint32_t now_ms);
    int box_w() const { return get_w() > 0 ? get_w() : DB_LEGACY_SCREEN_WIDTH; }

    // scrollingMessagePoolWidget
    bool load_next_message();
    void index_pools();

    const uint8_t* font_{nullptr};
    int32_t initial_delay_ms_{3000};
    int32_t step_ms_{40};
    int32_t static_dwell_ms_{2000};

    char text_[TEXT_BYTES]{};
    char interleaved_[TEXT_BYTES]{};
    int scroll_x_{0};
    int message_width_{0};
    uint32_t last_scroll_ms_{0};
    bool needs_scroll_{false};
    bool needs_layout_{true};
    bool scroll_finished_{false};

    u8g2gl_rows rows_{};
    size_t staged_{0};
    size_t row_count_{0};
    size_t pool_start_[MAX_POOLS]{};
    size_t pool_len_[MAX_POOLS]{};
    size_t pool_count_{0};
    size_t pool_index_{0};
    size_t message_index_{0};
    bool interleaved_next_{true};
};

#endif  // WD_MESSAGE_POOL_HPP
