/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_service_list/wd_service_list.hpp
 * Description: The class of the layout + C++ widget <wd_service_list> (DB-2 WO5b). Its <view>
 *              (wd_service_list.xml) is a fixed pool of three row slots, each a container of
 *              five built-in labels that draw the cells. This class holds the columns (<column>
 *              static children) and the rows (<data name="rows">, filled through
 *              begin()/add_row()/commit()), and only places the view's elements: in
 *              on_view_ready() each cell at its column's x, width and alignment; then each
 *              slot at its row's y with that row's texts. Only the slot moves; its cells
 *              follow it, as a container's contents do in U8G2GL (A13). When there are more rows than fit
 *              (height / row_pitch), it holds each page for the dwell, scrolls the next row in
 *              over the duration, and after the last page sweeps the first page back in, as
 *              serviceListWidget::tick() does. The tree clips the slots to the list's box
 *              (quirk 4, fixed). No drawing code.
 *
 *              The legacy skipRows/maxRows are not ported: an instance holds exactly the rows
 *              it shows, and the application splits the board's services between row 0 and
 *              the paged list (docs/INTERFACES.md).
 *
 * Exported Functions/Classes:
 * - wd_service_list: the widget
 *   - set_row_pitch(), set_scroll_dwell_ms(), set_scroll_duration_ms(): the props
 *   - add_column(): the <column> children
 *   - begin(), add_row(), commit(): ingestion (design_spec §9.2)
 *   - attach_rows(), on_view_ready(), tick(): the lifecycle
 */
#ifndef WD_SERVICE_LIST_HPP
#define WD_SERVICE_LIST_HPP

#include <cstddef>
#include <cstdint>
#include "u8g2gl/u8g2gl_rows.h"
#include "wd_service_list_view.hpp"

class wd_service_list : public wd_service_list_view {
public:
    /** The view's row slots: two rows a page and the row scrolling in. */
    static constexpr size_t SLOTS = 3;
    /** The view's cells per slot, so the most columns shown. */
    static constexpr size_t COLUMNS = 5;

    // --- Props ---
    void set_row_pitch(int32_t pitch);
    void set_scroll_dwell_ms(int32_t ms);
    void set_scroll_duration_ms(int32_t ms);

    /** @brief One <column>: its width in pixels and its alignment. Past COLUMNS, ignored. */
    void add_column(int16_t width, u8g2gl_align_t align);

    // --- Ingestion (§9.2) ---
    void begin();
    /** @brief Stages one row; false when the storage is full or not attached. */
    bool add_row(const char* const* cells, size_t n);
    /** @brief Publishes the staged rows and restarts paging, as the legacy clearRows() did. */
    void commit();
    size_t row_count() const { return row_count_; }

    // --- Lifecycle ---
    void attach_rows(uint8_t data_index, const u8g2gl_rows& rows) override;
    void on_view_ready() override;
    uint32_t tick(uint32_t now_ms) override;

private:
    struct column { int16_t width; u8g2gl_align_t align; };

    void reset_paging();
    int rows_per_page() const;
    u8g2gl_obj* slot(size_t s) const;
    u8g2gl_label* cell(size_t s, size_t c) const;
    void place_rows();
    void fill_slot(size_t s, size_t row);

    int16_t row_pitch_{13};
    int32_t dwell_ms_{5000};
    int32_t duration_ms_{1000};
    column columns_[COLUMNS]{};
    size_t column_count_{0};

    u8g2gl_rows rows_{};
    size_t staged_{0};
    size_t row_count_{0};

    bool ready_{false};                 // on_view_ready() has run: the elements may be placed
    bool refill_{false};                // a commit rewrote the rows in place: every slot re-reads
    int shown_row_[SLOTS]{-1, -1, -1};  // the row each slot shows, -1 for none

    // Paging state, named as in serviceListWidget.
    int top_row_{0};
    bool animating_{false};
    bool reset_animating_{false};
    uint32_t animation_start_ms_{0};
    uint32_t last_dwell_start_{0};
    int y_offset_{0};
};

#endif  // WD_SERVICE_LIST_HPP
