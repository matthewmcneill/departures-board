/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_message_carousel/wd_message_carousel.cpp
 * Description: scrollingMessagePoolWidget::loadNextMessage()'s order, on the view's label. The
 *              label scrolls, dwells and tells the class when a message has been shown through
 *              (SCROLL_CYCLE); the class then shows the next. Messages and the interleaved text
 *              strictly alternate (quirk 8, the legacy's repeat of the interleaved text after
 *              the last pool, is gone with the pools).
 *
 * Exported Functions/Classes:
 * - wd_message_carousel: see wd_message_carousel.hpp
 */
#include "wd_message_carousel.hpp"

#include <cstring>

namespace {

// strlcpy(): the text, cut to the buffer.
void copy_text(char* dest, size_t size, const char* text) {
    const size_t len = text != nullptr ? strnlen(text, size - 1) : 0;
    if (len > 0) memcpy(dest, text, len);
    dest[len] = '\0';
}

}  // namespace

// --- Props ---

void wd_message_carousel::set_text(const char* text) {
    show(text);
}

void wd_message_carousel::set_interleaved(const char* text) {
    copy_text(interleaved_, sizeof(interleaved_), text);
}

// --- Ingestion ---

void wd_message_carousel::begin() {
    staged_ = 0;
}

bool wd_message_carousel::add_message(const char* text) {
    if (staged_ >= rows_.capacity()) return false;
    rows_.set_string(staged_, 0, text);
    staged_++;
    return true;
}

// A refill keeps the carousel's place, as a MessagePool refresh does on the board, and the
// message on screen is a copy, so it is not interrupted.
void wd_message_carousel::commit() {
    row_count_ = staged_;
}

void wd_message_carousel::attach_rows(uint8_t data_index, const u8g2gl_rows& rows) {
    if (data_index != 0) return;
    rows_ = rows;
    staged_ = 0;
    row_count_ = 0;
}

// --- The carousel ---

// shown_ keeps its address, so after the first message the label is told the buffer changed in
// place: it re-measures and starts the new message from the left after its initial delay.
void wd_message_carousel::show(const char* text) {
    copy_text(shown_, sizeof(shown_), text);
    if (message == nullptr) return;
    if (message->get_text() == shown_) {
        message->refresh_text();
    } else {
        message->set_text(shown_);
    }
}

// loadNextMessage(): the interleaved text when it is due, else the next message; with no
// messages, the interleaved text again. False when there is nothing to show.
bool wd_message_carousel::show_next() {
    const bool has_interleaved = interleaved_[0] != '\0';
    if (has_interleaved && (interleaved_next_ || row_count_ == 0)) {
        show(interleaved_);
        interleaved_next_ = false;
        return true;
    }
    if (row_count_ == 0) return false;
    if (next_row_ >= row_count_) next_row_ = 0;
    show(rows_.get_string(next_row_, 0));
    next_row_++;
    interleaved_next_ = true;
    return true;
}

// --- Lifecycle ---

// The first message, once there is one: the board starts its carousel from tick() too.
uint32_t wd_message_carousel::tick(uint32_t /*now_ms*/) {
    if (!is_hidden() && shown_[0] == '\0') show_next();
    return U8G2GL_IDLE;
}

// The label has scrolled the message through, or held one that fits for its dwell. With
// nothing else to show, the label carries on with the message it has.
bool wd_message_carousel::on_child_event(u8g2gl_obj* source, u8g2gl_trigger_t event) {
    if (event != U8G2GL_TRIGGER_SCROLL_CYCLE || source != message) return false;
    show_next();
    return true;
}
