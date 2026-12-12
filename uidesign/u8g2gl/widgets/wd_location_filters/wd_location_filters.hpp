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
 * Description: The class of the layout + C++ widget <wd_location_filters> (DB-2 WO4b). Its
 *              <view> (wd_location_filters.xml) holds the two labels that draw: the name, with
 *              dots, and the filters, a circular marquee. This class only measures: the name
 *              takes its width + 4 px, at most max_location_pct of the box, and the filters
 *              take the rest. It measures in its own render(), where the display is available,
 *              and the labels, drawn after it, use the new boxes on the same frame. The
 *              bindings of `location` and `filters` are generated (prop= on <bind>), so the
 *              class declares none.
 *
 * Exported Functions/Classes:
 * - wd_location_filters: the widget
 *   - set_location(), set_filters(), set_max_location_pct(): the props
 *   - render(): the measurement
 */
#ifndef WD_LOCATION_FILTERS_HPP
#define WD_LOCATION_FILTERS_HPP

#include <cstdint>
#include "wd_location_filters_view.hpp"

class U8G2;

class wd_location_filters : public wd_location_filters_view {
public:
    void set_location(const char* text);
    void set_filters(const char* text);
    void set_max_location_pct(int32_t pct);

    void render(U8G2& display) override;

protected:
    void on_size_changed() override { needs_split_ = true; }

private:
    int32_t max_location_pct_{60};
    bool needs_split_{true};  // the name or the box changed: measure at the next render
};

#endif  // WD_LOCATION_FILTERS_HPP
