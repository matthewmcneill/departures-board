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
 * Description: The departures table, ported from the legacy serviceListWidget
 *              (modules/displayManager/widgets/serviceListWidget.cpp). Columns are <column>
 *              static children; rows are the instance's generated storage (<data name="rows">),
 *              filled through begin()/add_row()/commit(). When there are more rows than fit
 *              (height / row_pitch), it holds each page for the dwell, scrolls the next row
 *              in over the duration, and after the last page sweeps the first page back in.
 *
 *              The legacy skipRows/maxRows are not ported: an instance holds exactly the rows
 *              it shows, and the application splits the board's services between row 0 and
 *              the paged list (WO2-REPORT.md, "Row 0").
 *
 * Exported Functions/Classes:
 * - wd_service_list: the widget
 *   - set_font(), set_max_rows/cols/cell_chars(), set_row_pitch(), set_scroll_dwell_ms(),
 *     set_scroll_duration_ms(): the props
 *   - add_column(): the <column> children
 *   - begin(), add_row(), commit(): ingestion (design_spec §9.2)
 *   - attach_rows(), tick(), render(): the lifecycle
 */
#ifndef WD_SERVICE_LIST_HPP
#define WD_SERVICE_LIST_HPP

#include <cstddef>
#include <cstdint>
#include "u8g2gl/u8g2gl_obj.h"
#include "u8g2gl/u8g2gl_rows.h"
#include "db_legacy_draw.hpp"

class U8G2;

class wd_service_list : public u8g2gl_obj {
public:
    /** The legacy MAX_SERVICE_COLUMNS. */
    static constexpr size_t MAX_COLUMNS = 6;

    wd_service_list() = default;
    ~wd_service_list() override = default;

    // --- Props ---
    void set_font(const uint8_t* font);
    void set_max_rows(int16_t rows);          ///< Sizes the generated storage; no run-time effect
    void set_max_cols(int16_t cols);          ///< Sizes the generated storage; no run-time effect
    void set_max_cell_chars(int16_t chars);   ///< Sizes the generated storage; no run-time effect
    void set_row_pitch(int16_t pitch);
    /** @brief The legacy box height when the box runs off the panel; 0 uses the height. */
    void set_box_height(int16_t height);
    void set_scroll_dwell_ms(int32_t ms);
    void set_scroll_duration_ms(int32_t ms);

    /** @brief One <column>: its width in pixels and its alignment. */
    void add_column(int16_t width, db_legacy_align align);

    // --- Ingestion (§9.2) ---
    void begin();
    /** @brief Stages one row; false when the storage is full or not attached. */
    bool add_row(const char* const* cells, size_t n);
    /** @brief Publishes the staged rows and restarts paging, as the legacy clearRows() did. */
    void commit();
    size_t row_count() const { return row_count_; }

    // --- Lifecycle ---
    void attach_rows(uint8_t data_index, const u8g2gl_rows& rows) override;
    uint32_t tick(uint32_t now_ms) override;
    void render(U8G2& display) override;

private:
    struct column { int16_t width; db_legacy_align align; };

    void reset_paging();
    int rows_per_page() const;
    int box_h() const { return box_height_ > 0 ? box_height_ : get_h(); }
    void draw_row(U8G2& display, int row_y, size_t row);

    const uint8_t* font_{nullptr};
    int16_t row_pitch_{13};
    int16_t box_height_{0};
    int32_t dwell_ms_{5000};
    int32_t duration_ms_{1000};
    column columns_[MAX_COLUMNS]{};
    size_t column_count_{0};

    u8g2gl_rows rows_{};
    size_t staged_{0};
    size_t row_count_{0};

    // Paging state, named as in serviceListWidget.
    int top_row_{0};
    bool animating_{false};
    bool reset_animating_{false};
    uint32_t animation_start_ms_{0};
    uint32_t last_dwell_start_{0};
    int y_offset_{0};
};

#endif  // WD_SERVICE_LIST_HPP
