/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_message_pool/wd_message_pool.cpp
 * Description: The message line's carousel and marquee, ported line for line from
 *              scrollingMessagePoolWidget::loadNextMessage()/tick() and scrollingTextWidget::
 *              setText()/resetScroll()/tick()/render(). Quirks kept: a step is due when the
 *              frame time passes the last step + 40 ms, so the speed depends on the frame
 *              cadence; the text is measured, and the scroll reset, at the first render after a
 *              change; after the last message of the last pool the interleaved message is
 *              shown twice in a row.
 *
 * Exported Functions/Classes:
 * - wd_message_pool: see wd_message_pool.hpp
 */
#include "wd_message_pool.hpp"

// --- Props ---

void wd_message_pool::set_font(const uint8_t* font) {
    if (font_ == font) return;
    font_ = font;
    u8g2gl_obj::set_font(font);
    needs_layout_ = true;
    mark_dirty();
}

void wd_message_pool::set_max_messages(int16_t /*n*/) {}
void wd_message_pool::set_max_message_chars(int16_t /*n*/) {}
void wd_message_pool::set_initial_delay_ms(int32_t ms) { initial_delay_ms_ = ms; }
void wd_message_pool::set_scroll_step_ms(int32_t ms) { step_ms_ = ms; }
void wd_message_pool::set_static_dwell_ms(int32_t ms) { static_dwell_ms_ = ms; }

// The TfL and Bus boards' onActivate() calls setText(attribution) on the pool: it is the
// current message until it has scrolled (or dwelt), then the carousel takes over.
void wd_message_pool::set_initial_text(const char* text) {
    set_text(text);
}

// setInterleavedMessage(): stored, and shown when the carousel next reaches it.
void wd_message_pool::set_interleaved(const char* text) {
    db_legacy_strlcpy(interleaved_, text != nullptr ? text : "", sizeof(interleaved_));
}

bool wd_message_pool::bind_interleaved(u8g2gl_subject_string_base* subject) {
    return add_value_binding(subject, U8G2GL_SUBJECT_STRING, &wd_message_pool::on_interleaved_changed);
}

void wd_message_pool::on_interleaved_changed(void* binding) {
    auto* self = static_cast<wd_message_pool*>(binding_object(binding));
    auto* subject = static_cast<u8g2gl_subject_string_base*>(binding_subject(binding));
    if (self == nullptr || subject == nullptr) return;
    self->set_interleaved(subject->get());
}

// --- Ingestion ---

void wd_message_pool::begin() {
    staged_ = 0;
}

bool wd_message_pool::add_message(int32_t pool, const char* text) {
    if (staged_ >= rows_.capacity()) return false;
    rows_.set_int(staged_, 0, pool);
    rows_.set_string(staged_, 1, text);
    staged_++;
    return true;
}

// A commit changes the pools' contents in place, as a MessagePool refresh does on the
// board: the carousel's position is kept, and the message on screen is not interrupted.
void wd_message_pool::commit() {
    row_count_ = staged_;
    index_pools();
}

void wd_message_pool::attach_rows(uint8_t data_index, const u8g2gl_rows& rows) {
    if (data_index != 0) return;
    rows_ = rows;
    staged_ = 0;
    row_count_ = 0;
    index_pools();
}

// The runs of rows with one pool number: the board's pools, in order.
void wd_message_pool::index_pools() {
    pool_count_ = 0;
    for (size_t r = 0; r < row_count_; ++r) {
        const bool same = pool_count_ > 0 && rows_.get_int(r, 0) == rows_.get_int(pool_start_[pool_count_ - 1], 0);
        if (same) {
            pool_len_[pool_count_ - 1]++;
        } else if (pool_count_ < MAX_POOLS) {
            pool_start_[pool_count_] = r;
            pool_len_[pool_count_] = 1;
            pool_count_++;
        }
    }
    if (pool_index_ >= pool_count_) {
        pool_index_ = 0;
        message_index_ = 0;
    }
}

// --- scrollingTextWidget ---

void wd_message_pool::set_text(const char* text) {
    if (text == nullptr) {
        text_[0] = '\0';
        needs_layout_ = true;
        mark_dirty();
        return;
    }
    if (strcmp(text_, text) == 0) return;
    db_legacy_strlcpy(text_, text, sizeof(text_));
    needs_layout_ = true;
    scroll_finished_ = false;
    mark_dirty();
}

void wd_message_pool::reset_scroll() {
    if (scroll_x_ != 0) mark_dirty();
    scroll_x_ = 0;
    last_scroll_ms_ = 0;
    scroll_finished_ = false;
}

// scrollingTextWidget::tick(): the hold, then a step per frame once one is due.
void wd_message_pool::scroll_tick(uint32_t now_ms) {
    if (last_scroll_ms_ == 0) {
        last_scroll_ms_ = now_ms + static_cast<uint32_t>(initial_delay_ms_);
        return;
    }
    if (!needs_scroll_) {
        if (now_ms > last_scroll_ms_ + static_cast<uint32_t>(static_dwell_ms_)) scroll_finished_ = true;
        return;
    }
    if (now_ms > last_scroll_ms_) {
        scroll_x_++;
        if (scroll_x_ > message_width_ + 30) {
            scroll_finished_ = true;
            scroll_x_ = -box_w();
        }
        last_scroll_ms_ = now_ms + static_cast<uint32_t>(step_ms_);
        mark_dirty();
    }
}

// The measurement scrollingTextWidget::render() makes on the first draw after a change.
void wd_message_pool::layout(U8G2& display) {
    db_legacy_font(display, font_);
    message_width_ = display.getStrWidth(text_);
    needs_scroll_ = message_width_ > box_w();
    reset_scroll();
    needs_layout_ = false;
}

// --- scrollingMessagePoolWidget ---

// loadNextMessage(): the interleaved message when it is due, else the next pool message,
// pool after pool; with every pool exhausted, the interleaved message again.
bool wd_message_pool::load_next_message() {
    if (interleaved_[0] != '\0' && interleaved_next_) {
        set_text(interleaved_);
        interleaved_next_ = false;
        return true;
    }
    if (pool_count_ == 0) {
        if (interleaved_[0] != '\0') {
            set_text(interleaved_);
            interleaved_next_ = false;
            return true;
        }
        return false;
    }
    size_t checked = 0;
    while (checked < pool_count_) {
        if (message_index_ < pool_len_[pool_index_]) {
            set_text(rows_.get_string(pool_start_[pool_index_] + message_index_, 1));
            message_index_++;
            interleaved_next_ = true;
            return true;
        }
        pool_index_ = (pool_index_ + 1) % pool_count_;
        message_index_ = 0;
        checked++;
    }
    if (interleaved_[0] != '\0') {
        set_text(interleaved_);
        interleaved_next_ = false;
        return true;
    }
    return false;
}

// --- Lifecycle ---

uint32_t wd_message_pool::tick(uint32_t now_ms) {
    // --- Step 1: scrollingMessagePoolWidget::tick() ---
    if (is_hidden()) return U8G2GL_IDLE;
    if (text_[0] == '\0') {
        if (!load_next_message()) return U8G2GL_IDLE;
    }
    scroll_tick(now_ms);
    if (scroll_finished_) {
        if (load_next_message()) reset_scroll();
    }

    // --- Step 2: The next deadline ---
    if (needs_layout_ || last_scroll_ms_ == 0) return 0;
    const uint32_t due = needs_scroll_ ? last_scroll_ms_ + 1 : last_scroll_ms_ + static_cast<uint32_t>(static_dwell_ms_) + 1;
    return due > now_ms ? due - now_ms : 0;
}

// scrollingTextWidget::render(): measure after a change, clear the box, then the text
// scrolled (clipped to x + w - 1) or centred.
void wd_message_pool::render(U8G2& display) {
    if (text_[0] == '\0') return;
    if (needs_layout_) layout(display);
    const int x = get_x();
    const int y = get_y();
    const int w = box_w();
    const int h = get_h() > 0 ? get_h() : 12;
    db_legacy_blank(display, x, y, w, h);

    db_legacy_state saver(display);
    db_legacy_font(display, font_);
    if (needs_scroll_) {
        display.setClipWindow(x, y, x + w - 1, y + h - 1);
        db_legacy_text(display, text_, x - scroll_x_, y, w + scroll_x_, h, DB_ALIGN_LEFT, false);
    } else {
        db_legacy_text(display, text_, x, y, w, h, DB_ALIGN_CENTER, false);
    }
}
