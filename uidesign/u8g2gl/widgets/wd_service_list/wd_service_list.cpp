/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_service_list/wd_service_list.cpp
 * Description: serviceListWidget's paging, on the view's row slots. tick() is the legacy one
 *              (its dwell timer's 0 sentinel, the integer offset taken from a float fraction,
 *              and one extra row shown during a row scroll but not during the sweep: quirks
 *              1 and 3, which do not matter); where the legacy render() drew rows at
 *              y - offset, place_rows() moves the slots there. The labels draw, shorten with
 *              "..." and are clipped by the tree.
 *
 * Exported Functions/Classes:
 * - wd_service_list: see wd_service_list.hpp
 */
#include "wd_service_list.hpp"

namespace {

// A label holds a pointer to its text. A slot that moves to another row is given that row's
// pointers; a commit rewrites a row in place, at the same pointer, and refresh_text() tells
// the label to re-measure it.
void show_text(u8g2gl_label* label, const char* text) {
    if (label == nullptr) return;
    if (label->get_text() == text) {
        label->refresh_text();
    } else {
        label->set_text(text);
    }
}

}  // namespace

// --- Props ---

void wd_service_list::set_row_pitch(int32_t pitch) {
    if (pitch > 0) row_pitch_ = static_cast<int16_t>(pitch);
    place_rows();
}

// setScrollDwell()/setScrollDuration(): a negative value is ignored.
void wd_service_list::set_scroll_dwell_ms(int32_t ms) {
    if (ms >= 0) dwell_ms_ = ms;
}

void wd_service_list::set_scroll_duration_ms(int32_t ms) {
    if (ms >= 0) duration_ms_ = ms;
}

// Kept, not applied: init configures the cells from their own XML after this call, so
// on_view_ready() lays them out.
void wd_service_list::add_column(int16_t width, u8g2gl_align_t align) {
    if (column_count_ >= COLUMNS) return;
    columns_[column_count_++] = column{width, align};
}

// --- Ingestion ---

void wd_service_list::begin() {
    staged_ = 0;
}

// wd_service_list::add_row
// Stages one row in place. Cells past the storage's columns are dropped and missing
// ones stored empty, so a short row never shows an earlier batch's text.
//   cells — the row's texts, nullptr for an empty cell
//   n     — how many `cells` holds
bool wd_service_list::add_row(const char* const* cells, size_t n) {
    if (staged_ >= rows_.capacity()) return false;
    const uint32_t columns = rows_.repeat(0);
    for (uint32_t c = 0; c < columns; ++c) {
        rows_.set_string(staged_, 0, c < n ? cells[c] : nullptr, c);
    }
    staged_++;
    return true;
}

// wd_service_list::commit
// The legacy board repopulates with clearRows() then addRow() per service, and
// clearRows() restarts the paging; a commit is that repopulation.
void wd_service_list::commit() {
    row_count_ = staged_;
    reset_paging();
    refill_ = true;
    place_rows();
}

void wd_service_list::attach_rows(uint8_t data_index, const u8g2gl_rows& rows) {
    if (data_index != 0) return;
    rows_ = rows;
    staged_ = 0;
    row_count_ = 0;
    reset_paging();
    place_rows();
}

// serviceListWidget::clearRows(), less the row count.
void wd_service_list::reset_paging() {
    top_row_ = 0;
    animating_ = false;
    reset_animating_ = false;
    y_offset_ = 0;
    last_dwell_start_ = 0;
}

int wd_service_list::rows_per_page() const {
    return get_h() / row_pitch_;
}

// --- The view ---

u8g2gl_obj* wd_service_list::slot(size_t s) const {
    switch (s) {
    case 0: return slot0;
    case 1: return slot1;
    case 2: return slot2;
    default: return nullptr;
    }
}

u8g2gl_label* wd_service_list::cell(size_t s, size_t c) const {
    static constexpr size_t N = COLUMNS;
    u8g2gl_label* const cells[SLOTS * N] = {
        slot0_cell0, slot0_cell1, slot0_cell2, slot0_cell3, slot0_cell4,
        slot1_cell0, slot1_cell1, slot1_cell2, slot1_cell3, slot1_cell4,
        slot2_cell0, slot2_cell1, slot2_cell2, slot2_cell3, slot2_cell4,
    };
    return (s < SLOTS && c < N) ? cells[s * N + c] : nullptr;
}

// wd_service_list::move_slot
// Coordinates are absolute, so a slot's cells move with it, not inside it.
void wd_service_list::move_slot(size_t s, int16_t y) {
    if (u8g2gl_obj* row = slot(s)) row->set_y(y);
    for (size_t c = 0; c < COLUMNS; ++c) {
        if (u8g2gl_label* label = cell(s, c)) label->set_y(y);
    }
}

// wd_service_list::fill_slot
// The row's texts into the slot's cells, when it shows another row or the rows were rewritten.
void wd_service_list::fill_slot(size_t s, size_t row) {
    if (!refill_ && shown_row_[s] == static_cast<int>(row)) return;
    const uint32_t stored = rows_.repeat(0);
    for (size_t c = 0; c < COLUMNS; ++c) {
        show_text(cell(s, c), c < stored ? rows_.get_string(row, 0, static_cast<uint32_t>(c)) : nullptr);
    }
    shown_row_[s] = static_cast<int>(row);
}

// wd_service_list::place_rows
// serviceListWidget::render()'s rows, as slots: row top + i at y - offset + i * pitch, a page's
// worth, and one more while a row scrolls in. A slot with no row to show is hidden.
void wd_service_list::place_rows() {
    if (!ready_) return;
    const int per_page = get_h() > 0 ? rows_per_page() : 3;
    const int shown = animating_ ? per_page + 1 : per_page;
    int row_y = get_y() - y_offset_;
    for (size_t s = 0; s < SLOTS; ++s) {
        const int row = top_row_ + static_cast<int>(s);
        const bool visible = static_cast<int>(s) < shown && row < static_cast<int>(row_count_);
        if (u8g2gl_obj* r = slot(s)) r->set_hidden(!visible);
        if (visible) {
            move_slot(s, static_cast<int16_t>(row_y));
            fill_slot(s, static_cast<size_t>(row));
        } else {
            shown_row_[s] = -1;
        }
        row_y += row_pitch_;
    }
    refill_ = false;
}

// wd_service_list::on_view_ready
// Each cell at its column, left to right from the list's edge, with its alignment. A column
// of width 0, or past the instance's columns, hides its cells, as drawText() in a 0-wide
// box draws nothing.
void wd_service_list::on_view_ready() {
    // --- Step 1: The cells, by column ---
    int16_t x = get_x();
    for (size_t c = 0; c < COLUMNS; ++c) {
        const bool used = c < column_count_ && columns_[c].width > 0;
        for (size_t s = 0; s < SLOTS; ++s) {
            u8g2gl_label* label = cell(s, c);
            if (label == nullptr) continue;
            label->set_hidden(!used);
            if (!used) continue;
            label->set_x(x);
            label->set_w(columns_[c].width);
            label->set_align(columns_[c].align);
        }
        if (c < column_count_) x = static_cast<int16_t>(x + columns_[c].width);
    }

    // --- Step 2: The slots, at their rows ---
    ready_ = true;
    refill_ = true;
    place_rows();
}

// --- Lifecycle ---

// wd_service_list::tick
// serviceListWidget::tick(): hold a page for the dwell, scroll one row in over the
// duration, and after the last page sweep the first page back in from above.
//   now_ms — the frame's time
// Returns the time to the next change: 0 while scrolling, the rest of the dwell while
// holding, idle when everything fits.
uint32_t wd_service_list::tick(uint32_t now_ms) {
    // --- Step 1: Nothing moves when hidden, empty, or when every row fits ---
    const int h = get_h();
    if (is_hidden() || row_count_ == 0 || h <= 0) return U8G2GL_IDLE;
    const int per_page = rows_per_page();
    if (static_cast<int>(row_count_) <= per_page) {
        if (top_row_ != 0 || animating_ || reset_animating_ || y_offset_ != 0) {
            top_row_ = 0;
            animating_ = false;
            reset_animating_ = false;
            y_offset_ = 0;
            place_rows();
        }
        return U8G2GL_IDLE;
    }

    const int old_top = top_row_;
    const int old_offset = y_offset_;
    const bool old_animating = animating_;

    // --- Step 2: At the end of the dwell, start a row scroll or the sweep back ---
    // The 0 sentinel is the legacy one: a dwell started at t = 0 restarts at the next call.
    if (!animating_ && !reset_animating_) {
        if (last_dwell_start_ == 0) last_dwell_start_ = now_ms;
        if (now_ms - last_dwell_start_ >= static_cast<uint32_t>(dwell_ms_)) {
            if (top_row_ + per_page >= static_cast<int>(row_count_)) {
                reset_animating_ = true;
                animation_start_ms_ = now_ms;
                top_row_ = 0;
            } else {
                animating_ = true;
                animation_start_ms_ = now_ms;
            }
        }
    }

    // --- Step 3: Advance the scroll ---
    if (animating_) {
        uint32_t elapsed = now_ms - animation_start_ms_;
        if (elapsed >= static_cast<uint32_t>(duration_ms_)) {
            animating_ = false;
            top_row_++;
            last_dwell_start_ = now_ms;
            y_offset_ = 0;
        } else {
            float p = static_cast<float>(elapsed) / static_cast<float>(duration_ms_);
            y_offset_ = static_cast<int>(p * static_cast<float>(row_pitch_));
        }
    } else if (reset_animating_) {
        uint32_t elapsed = now_ms - animation_start_ms_;
        int page_px = per_page * row_pitch_;
        if (elapsed >= static_cast<uint32_t>(duration_ms_)) {
            reset_animating_ = false;
            last_dwell_start_ = now_ms;
            y_offset_ = 0;
        } else {
            float p = static_cast<float>(elapsed) / static_cast<float>(duration_ms_);
            y_offset_ = -page_px + static_cast<int>(p * static_cast<float>(page_px));
        }
    }

    // --- Step 4: Move the slots on any change; report the next deadline ---
    if (top_row_ != old_top || y_offset_ != old_offset || animating_ != old_animating) place_rows();
    if (animating_ || reset_animating_) return 0;
    uint32_t held = now_ms - last_dwell_start_;
    return held >= static_cast<uint32_t>(dwell_ms_) ? 0 : static_cast<uint32_t>(dwell_ms_) - held;
}
