/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_location_filters/wd_location_filters.hpp
 * Description: The header's location and filters, ported from the legacy
 *              locationAndFiltersWidget. The name takes its measured width + 4 px, at most
 *              60% of the box, truncated with "..."; the filters fill the rest, and scroll when
 *              wider: a 3 s hold, then a pixel per step, wrapping from 20 px past their end
 *              back to the right edge. It is C++ rather than a <view> of two labels because
 *              the split depends on the name's measured width at run time.
 *
 * Exported Functions/Classes:
 * - wd_location_filters: the widget
 *   - set_font(), set_location(), set_filters(), set_max_location_pct(),
 *     set_initial_delay_ms(), set_scroll_step_ms(): the props
 *   - bind_location(), bind_filters(): the bindings
 *   - tick(), render(): the lifecycle
 */
#ifndef WD_LOCATION_FILTERS_HPP
#define WD_LOCATION_FILTERS_HPP

#include <cstdint>
#include "u8g2gl/u8g2gl_obj.h"
#include "u8g2gl/u8g2gl_subject.h"
#include "db_legacy_draw.hpp"

class U8G2;

class wd_location_filters : public u8g2gl_obj {
public:
    wd_location_filters() = default;
    ~wd_location_filters() override = default;

    void set_font(const uint8_t* font);
    void set_location(const char* text);
    void set_filters(const char* text);
    void set_max_location_pct(int32_t pct);
    void set_initial_delay_ms(int32_t ms);
    void set_scroll_step_ms(int32_t ms);
    bool bind_location(u8g2gl_subject_string_base* subject);
    bool bind_filters(u8g2gl_subject_string_base* subject);

    uint32_t tick(uint32_t now_ms) override;
    void render(U8G2& display) override;

private:
    static void on_location_changed(void* binding);
    static void on_filters_changed(void* binding);

    const uint8_t* font_{nullptr};
    char location_[128]{};
    char filters_[512]{};
    int32_t max_location_pct_{60};
    int32_t initial_delay_ms_{3000};
    int32_t step_ms_{40};
    int location_width_{0};
    int filters_width_{0};
    int scroll_x_{0};
    uint32_t last_scroll_ms_{0};
    bool needs_layout_{true};
    bool needs_scroll_{false};
};

#endif  // WD_LOCATION_FILTERS_HPP
