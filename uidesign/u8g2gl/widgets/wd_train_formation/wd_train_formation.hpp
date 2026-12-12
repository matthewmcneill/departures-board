/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/widgets/wd_train_formation/wd_train_formation.hpp
 * Description: The train formation, ported from the legacy trainFormationWidget. Three modes
 *              in turn, every interval: coach numbers, loading gauges, facility icons (each
 *              coach's icons in turn, every 1.5 s); a marquee when the coaches would be
 *              narrower than 15 px. C++ only: a variable count of coaches, a mode machine and
 *              pixel arithmetic (design_spec §6.5), drawn with U8G2 directly.
 *
 * Exported Functions/Classes:
 * - wd_train_formation: the widget
 *   - set_font(), set_icon_font(), set_max_coaches(), set_interval_ms(), set_marquee_step_ms()
 *   - begin(), add_coach(), commit(): ingestion (design_spec §9.2)
 *   - attach_rows(), tick(), render(): the lifecycle
 */
#ifndef WD_TRAIN_FORMATION_HPP
#define WD_TRAIN_FORMATION_HPP

#include <cstddef>
#include <cstdint>
#include "u8g2gl/u8g2gl_obj.h"
#include "u8g2gl/u8g2gl_rows.h"

class U8G2;

class wd_train_formation : public u8g2gl_obj {
public:
    wd_train_formation() = default;
    ~wd_train_formation() override = default;

    void set_font(const uint8_t* font);
    void set_icon_font(const uint8_t* font);
    void set_max_coaches(int16_t n);   ///< Sizes the generated storage; no run-time effect
    void set_interval_ms(int32_t ms) { interval_ms_ = ms; }
    void set_marquee_step_ms(int32_t ms) { step_ms_ = ms; }

    void begin();
    bool add_coach(int32_t number, const char* class_type, bool wheelchair, bool bike, int32_t loading_pct);
    void commit();

    void attach_rows(uint8_t data_index, const u8g2gl_rows& rows) override;
    uint32_t tick(uint32_t now_ms) override;
    void render(U8G2& display) override;

private:
    /** The legacy Mode enum, in its declaration order: the cycle is (mode + 1) % 3. */
    enum mode : uint8_t { MODE_FACILITIES = 0, MODE_NUMBER = 1, MODE_LOADING = 2 };

    bool is_marquee() const;
    int total_w() const;
    void draw_centred(U8G2& display, const uint8_t* font, const char* text, int x, int y, int y_offset) const;

    const uint8_t* font_{nullptr};
    const uint8_t* icon_font_{nullptr};
    int32_t interval_ms_{3000};
    int32_t step_ms_{50};

    u8g2gl_rows rows_{};
    size_t staged_{0};
    size_t count_{0};

    mode mode_{MODE_NUMBER};
    uint32_t last_animation_ms_{0};
    uint32_t icon_step_{0};   ///< Which of a coach's icons shows: the time / 1.5 s (quirk 11, fixed)
    int scroll_offset_{0};
};

#endif  // WD_TRAIN_FORMATION_HPP
