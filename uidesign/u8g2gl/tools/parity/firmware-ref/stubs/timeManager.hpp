/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/tools/parity/firmware-ref/stubs/timeManager.hpp
 * Description: The clock the sleeping board reads: the reference's pinned epoch (the sample
 *              set's clock_time) plus the frame time, broken down in UTC. The firmware's
 *              TimeManager gives local time from NTP; the set's clock_time is that local time.
 */
#ifndef MOCK_TIME_MANAGER_HPP
#define MOCK_TIME_MANAGER_HPP

#include <stdint.h>
#include <time.h>

/** Set by ref_main.cpp before each frame. */
extern uint32_t g_ref_epoch;

class TimeManager {
public:
    void updateCurrentTime() {
        time_t now = static_cast<time_t>(g_ref_epoch);
        struct tm* t = gmtime(&now);
        if (t) current_ = *t;
    }
    struct tm& getCurrentTime() { return current_; }
private:
    struct tm current_{};
};

#endif
