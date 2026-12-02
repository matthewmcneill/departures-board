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
 * Description: The departures table's paging and drawing, ported line for line from
 *              serviceListWidget::tick() and render(), so the pixels and the timing are the
 *              firmware's. The legacy quirks are kept (WO2-REPORT.md lists them): the dwell
 *              timer's 0 sentinel, which restarts the dwell at the first call after t = 0;
 *              the integer offset taken from a float fraction; one extra row drawn during a
 *              row scroll but not during the sweep.
 *
 * Exported Functions/Classes:
 * - wd_service_list: see wd_service_list.hpp
 */
#include "wd_service_list.hpp"

// --- Props ---

void wd_service_list::set_font(const uint8_t* font) {
    if (font_ == font) return;
    font_ = font;
    u8g2gl_obj::set_font(font);
    mark_dirty();
}

// The three sizing props are read by the generator, which allocates this instance's
// rows from them; the view attach_rows() hands over is the only capacity there is.
void wd_service_list::set_max_rows(int16_t /*rows*/) {}
void wd_service_list::set_max_cols(int16_t /*cols*/) {}
void wd_service_list::set_max_cell_chars(int16_t /*chars*/) {}

void wd_service_list::set_box_height(int16_t height) {
    box_height_ = height;
    mark_dirty();
}

void wd_service_list::set_row_pitch(int16_t pitch) {
    if (pitch > 0) row_pitch_ = pitch;
    mark_dirty();
}

// setScrollDwell()/setScrollDuration(): a negative value is ignored.
void wd_service_list::set_scroll_dwell_ms(int32_t ms) {
    if (ms >= 0) dwell_ms_ = ms;
}

void wd_service_list::set_scroll_duration_ms(int32_t ms) {
    if (ms >= 0) duration_ms_ = ms;
}

void wd_service_list::add_column(int16_t width, db_legacy_align align) {
    if (column_count_ >= MAX_COLUMNS) return;
    columns_[column_count_++] = column{width, align};
    mark_dirty();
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
    mark_dirty();
}

void wd_service_list::attach_rows(uint8_t data_index, const u8g2gl_rows& rows) {
    if (data_index != 0) return;
    rows_ = rows;
    staged_ = 0;
    row_count_ = 0;
    reset_paging();
    mark_dirty();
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
    return box_h() / row_pitch_;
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
    const int h = box_h();
    if (is_hidden() || row_count_ == 0 || h <= 0) return U8G2GL_IDLE;
    const int per_page = rows_per_page();
    if (static_cast<int>(row_count_) <= per_page) {
        if (top_row_ != 0 || animating_ || reset_animating_ || y_offset_ != 0) mark_dirty();
        top_row_ = 0;
        animating_ = false;
        reset_animating_ = false;
        y_offset_ = 0;
        return U8G2GL_IDLE;
    }

    const int old_top = top_row_;
    const int old_offset = y_offset_;
    const bool old_animating = animating_ || reset_animating_;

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

    // --- Step 4: Redraw on any visible change; report the next deadline ---
    if (top_row_ != old_top || y_offset_ != old_offset || (animating_ || reset_animating_) != old_animating) {
        mark_dirty();
    }
    if (animating_ || reset_animating_) return 0;
    uint32_t held = now_ms - last_dwell_start_;
    return held >= static_cast<uint32_t>(dwell_ms_) ? 0 : static_cast<uint32_t>(dwell_ms_) - held;
}

// wd_service_list::draw_row
// serviceListWidget::drawRow(): each cell in its column, truncated with "..." when
// wider than it; the clip height is the widget's, not the row's.
void wd_service_list::draw_row(U8G2& display, int row_y, size_t row) {
    db_legacy_font(display, font_);
    int current_x = get_x();
    const int h = box_h() > 0 ? box_h() : 64;
    const uint32_t stored = rows_.repeat(0);
    for (size_t i = 0; i < column_count_; ++i) {
        const int col_w = columns_[i].width;
        const char* text = i < stored ? rows_.get_string(row, 0, static_cast<uint32_t>(i)) : nullptr;
        if (text != nullptr) {
            db_legacy_text(display, text, current_x, row_y, col_w, h, columns_[i].align, true);
        }
        current_x += col_w;
    }
}

// wd_service_list::render
// serviceListWidget::render(): the page, offset by the scroll, clipped to the box
// (to x + w - 1, as the legacy widget writes it).
void wd_service_list::render(U8G2& display) {
    if (row_count_ == 0) return;
    const int x = get_x();
    const int y = get_y();
    const int per_page = box_h() > 0 ? rows_per_page() : 3;
    const int to_draw = animating_ ? per_page + 1 : per_page;
    int row_y = y - y_offset_;

    db_legacy_state saver(display);
    const int w = get_w() > 0 ? get_w() : DB_LEGACY_SCREEN_WIDTH;
    const int h = box_h() > 0 ? box_h() : 64;
    display.setClipWindow(x, y, x + w - 1, y + h - 1);
    for (int i = 0; i < to_draw; ++i) {
        const int idx = top_row_ + i;
        if (idx < static_cast<int>(row_count_)) draw_row(display, row_y, static_cast<size_t>(idx));
        row_y += row_pitch_;
    }
}
