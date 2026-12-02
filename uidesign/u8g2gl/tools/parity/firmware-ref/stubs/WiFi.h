/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/tools/parity/firmware-ref/stubs/WiFi.h
 * Description: IPAddress, which the wizard board stores, and a WiFi object, which the wifi
 *              widget's header names. Takes layoutsim's guard (MOCK_WIFI_H).
 */
#ifndef MOCK_WIFI_H
#define MOCK_WIFI_H

#include <stdint.h>
#include "Arduino.h"

class IPAddress {
public:
    IPAddress() : b_{0, 0, 0, 0} {}
    IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) : b_{a, b, c, d} {}
    uint8_t operator[](int i) const { return b_[i]; }
    uint8_t& operator[](int i) { return b_[i]; }
private:
    uint8_t b_[4];
};

enum wl_status_t { WL_IDLE_STATUS, WL_NO_SSID_AVAIL, WL_SCAN_COMPLETED, WL_CONNECTED, WL_CONNECT_FAILED, WL_CONNECTION_LOST, WL_DISCONNECTED };
class MockWiFi {
public:
    wl_status_t status() { return WL_CONNECTED; }
    int8_t RSSI() { return -50; }
    const char* SSID() { return ""; }
};
extern MockWiFi WiFi;

#endif
