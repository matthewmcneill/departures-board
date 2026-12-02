/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/tools/parity/firmware-ref/stubs/otaUpdater.hpp
 * Description: FwUpdateState, which the firmware update board switches on, copied from
 *              lib/otaUpdater/otaUpdater.hpp (the updater itself needs TLS and LittleFS, which
 *              the reference does not draw).
 */
#ifndef OTA_UPDATER_HPP
#define OTA_UPDATER_HPP
enum class FwUpdateState {
    WARNING,
    DOWNLOADING,
    SUCCESS,
    FAILED,
    NO_UPDATES
};
#endif
