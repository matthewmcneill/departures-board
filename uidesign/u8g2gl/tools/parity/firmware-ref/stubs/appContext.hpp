/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/tools/parity/firmware-ref/stubs/appContext.hpp
 * Description: The application context the system boards reach, reduced to what they call:
 *              - getTimeManager(): the reference clock (timeManager.hpp);
 *              - getWifiManager().getSSID(): the wizard's SSID, set by the reference's state;
 *              - getBuildTime(): the loading/firmware boards' build stamp, set likewise;
 *              - getDisplayManager(): declared for the sleeping board's setPowerSave(), which
 *                runs only with oledOff configured, which the reference never configures.
 */
#ifndef APP_CONTEXT_STUB_HPP
#define APP_CONTEXT_STUB_HPP

#include <Arduino.h>
#include "timeManager.hpp"

class DisplayManager;

class RefWifiManager {
public:
    const char* getSSID() const { return ssid_.c_str(); }
    void setSSID(const char* s) { ssid_ = s ? s : ""; }
private:
    std::string ssid_;
};

class appContext {
public:
    TimeManager& getTimeManager() { return time_; }
    RefWifiManager& getWifiManager() { return wifi_; }
    String getBuildTime() { return String(build_time_); }
    void setBuildTime(const char* s) { build_time_ = s ? s : ""; }
    DisplayManager& getDisplayManager();
private:
    TimeManager time_;
    RefWifiManager wifi_;
    std::string build_time_;
};

#endif
