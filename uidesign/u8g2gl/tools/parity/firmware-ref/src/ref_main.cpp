/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/tools/parity/firmware-ref/src/ref_main.cpp
 * Description: The DB-1 firmware reference's entry point. It drives the legacy system boards'
 *              own code (modules/displayManager/boards/systemBoard/, compiled unmodified) the
 *              way the firmware does, on a 256x64 1-bit U8G2 buffer, and hands the frame to
 *              the parity harness as RGBA, exactly as layoutsim's renderFrame() does.
 *
 *              - The display is set up as DisplayManager::begin() sets it up
 *                (displayManager.cpp:97-102): draw colour 1, transparent glyphs, the font
 *                reference height over every glyph, top font position, NatRailTall12.
 *              - A board is created as BoardFactory::createSystemBoard() creates it
 *                (boardFactory.cpp:62-105), in zeroed memory, so a member its constructor
 *                leaves unset reads 0, as fresh heap does; then given its context as
 *                DisplayManager::getSystemBoard() does (displayManager.cpp:300-411; the
 *                firmware update board gets none), then activated.
 *              - Each frame: millis() is the frame time, the reference clock is the set's
 *                epoch plus it, then tick(), clearBuffer(), render(): a full redraw, which is
 *                what the firmware's partial renderAnimationUpdate() repaints converge to.
 *
 * Exported Functions (C, for the harness):
 * - refInit(): set up the display
 * - refCall(json): create and configure one board: {"board": ..., "epoch": ..., ...}
 * - refRenderFrame(ms): tick and draw one frame; returns the RGBA buffer
 * - refLastError(): why the last refCall() failed, or ""
 */
#include <emscripten.h>
#include <new>
#include <string>
#include <vector>
#include <ArduinoJson.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <appContext.hpp>
#include <fonts/fonts.hpp>
#include "boards/systemBoard/splashBoard.hpp"
#include "boards/systemBoard/loadingBoard.hpp"
#include "boards/systemBoard/messageBoard.hpp"
#include "boards/systemBoard/sleepingBoard.hpp"
#include "boards/systemBoard/wizardBoard.hpp"
#include "boards/systemBoard/helpBoard.hpp"
#include "boards/systemBoard/firmwareUpdateBoard.hpp"
#include "displayManager.hpp"

// --- The Arduino surface the stubs declare ---

MockSPI SPI;
MockWire Wire;
MockWiFi WiFi;
uint32_t g_ref_epoch = 0;
static uint32_t s_now_ms = 0;

uint32_t millis() { return s_now_ms; }

// random(): a fixed sequence, two thirds of the range, so the sleeping board's bounce
// (random(20), random(10)) lands at 13, 6 every time.
long random(long max) { return max > 0 ? (max * 2) / 3 : 0; }
long random(long min, long max) { return min + random(max - min); }

// The sleeping board reaches getDisplayManager() only to power the panel down, which needs
// oledOff configured; the reference never configures it.
DisplayManager& appContext::getDisplayManager() {
    emscripten_log(EM_LOG_ERROR, "firmware-ref: getDisplayManager() is not available");
    abort();
}
void DisplayManager::setPowerSave(bool) {
    emscripten_log(EM_LOG_ERROR, "firmware-ref: setPowerSave() is not available");
    abort();
}

// --- The boards' factory-only constructors, reached through subclasses ---

struct RefSplash : SplashBoard { RefSplash() : SplashBoard() {} };
struct RefLoading : LoadingBoard { RefLoading() : LoadingBoard() {} };
struct RefMessage : MessageBoard { RefMessage() : MessageBoard() {} };
struct RefWizard : WizardBoard { RefWizard() : WizardBoard() {} };
struct RefHelp : HelpBoard { RefHelp() : HelpBoard() {} };
struct RefFirmware : FirmwareUpdateBoard { RefFirmware() : FirmwareUpdateBoard() {} };

// Constructs T in zeroed memory, as a fresh heap block reads.
template <typename T, typename... A>
static T* create(A... args) {
    void* mem = calloc(1, sizeof(T));
    return new (mem) T(args...);
}

static U8G2_SH1122_256X64_F_4W_SW_SPI* s_u8g2 = nullptr;
static appContext s_context;
static iDisplayBoard* s_board = nullptr;
static uint32_t s_epoch = 0;
static std::string s_error;
static std::vector<std::string> s_help_lines;   // HelpBoard keeps the pointers
static const char* s_help_ptrs[5];
static uint8_t s_rgba[256 * 64 * 4];

static const char* str(JsonVariantConst v, const char* fallback = "") {
    return v.is<const char*>() ? v.as<const char*>() : fallback;
}

extern "C" {

EMSCRIPTEN_KEEPALIVE
void refInit() {
    s_u8g2 = new U8G2_SH1122_256X64_F_4W_SW_SPI(U8G2_R0, 0, 0, 0, 0, 0);
    s_u8g2->begin();
    s_u8g2->setDrawColor(1);
    s_u8g2->setFontMode(1);
    s_u8g2->setFontRefHeightAll();
    s_u8g2->setFontPosTop();
    s_u8g2->setFont(NatRailTall12);
}

EMSCRIPTEN_KEEPALIVE
int refCall(const char* json) {
    s_error.clear();
    JsonDocument doc;
    if (deserializeJson(doc, json)) {
        s_error = "not JSON";
        return 0;
    }
    const std::string board = str(doc["board"]);
    s_epoch = doc["epoch"] | 0u;
    g_ref_epoch = s_epoch;
    s_now_ms = 0;
    s_context.setBuildTime(str(doc["build_time"]));
    s_context.getWifiManager().setSSID(str(doc["ssid"]));

    if (board == "splash") {
        auto* b = create<RefSplash>();
        b->init(&s_context);
        if (doc["notice"].is<const char*>()) b->setNotice(str(doc["notice"]));
        s_board = b;
    } else if (board == "loading") {
        // getSystemBoard(): heading and build time; then the application's setProgress() calls.
        auto* b = create<RefLoading>();
        b->init(&s_context);
        b->setHeading(str(doc["heading"], "Departures Board"));
        b->setBuildTime(str(doc["build_time"]));
        for (JsonObjectConst p : doc["progress"].as<JsonArrayConst>()) {
            b->setProgress(str(p["message"]), p["percent"] | 0, p["duration"] | 0u);
        }
        s_board = b;
    } else if (board == "message") {
        auto* b = create<RefMessage>();
        b->init(&s_context);
        b->setContent(str(doc["header"]), str(doc["title"]), str(doc["line1"]), str(doc["line2"]),
                      str(doc["line3"]), str(doc["line4"]));
        b->setWarningIcon(doc["warning"] | false);
        s_board = b;
    } else if (board == "sleeping") {
        s_board = create<SleepingBoard>(&s_context);
    } else if (board == "wizard") {
        auto* b = create<RefWizard>();
        b->init(&s_context);
        JsonArrayConst ip = doc["ip"].as<JsonArrayConst>();
        b->setWizardIp(ip.size() == 4 ? IPAddress(ip[0], ip[1], ip[2], ip[3]) : IPAddress(0, 0, 0, 0));
        s_board = b;
    } else if (board == "help") {
        auto* b = create<RefHelp>();
        b->init(&s_context);
        s_help_lines.clear();
        for (JsonVariantConst l : doc["lines"].as<JsonArrayConst>()) s_help_lines.push_back(str(l));
        const int n = s_help_lines.size() > 5 ? 5 : static_cast<int>(s_help_lines.size());
        for (int i = 0; i < n; ++i) s_help_ptrs[i] = s_help_lines[i].c_str();
        b->setHelpContent(str(doc["title"]), s_help_ptrs, n);
        s_board = b;
    } else if (board == "firmware") {
        // getSystemBoard() gives this board no context (displayManager.cpp:398-403).
        auto* b = create<RefFirmware>();
        const std::string state = str(doc["state"]);
        b->setUpdateState(state == "DOWNLOADING" ? FwUpdateState::DOWNLOADING
                          : state == "SUCCESS" ? FwUpdateState::SUCCESS
                          : state == "FAILED" ? FwUpdateState::FAILED
                          : state == "NO_UPDATES" ? FwUpdateState::NO_UPDATES
                          : FwUpdateState::WARNING);
        b->setCountdownSeconds(doc["countdown"] | 0);
        b->setDownloadPercent(doc["percent"] | 0);
        b->setReleaseVersion(str(doc["version"]));
        if (doc["error"].is<const char*>()) b->setErrorMessage(str(doc["error"]));
        s_board = b;
    } else {
        s_error = "unknown board '" + board + "'";
        return 0;
    }
    s_board->onActivate();
    return 1;
}

EMSCRIPTEN_KEEPALIVE
uint8_t* refRenderFrame(uint32_t ms) {
    if (s_u8g2 == nullptr || s_board == nullptr) return nullptr;
    s_now_ms = ms;
    g_ref_epoch = s_epoch + ms / 1000;
    s_board->tick(ms);
    s_u8g2->clearBuffer();
    s_board->render(*s_u8g2);

    // The SH1122 buffer: rows of 32 bytes, the leftmost pixel in the high bit (as layoutsim).
    const uint8_t* buf = s_u8g2->getBufferPtr();
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 256; ++x) {
            const bool on = (buf[y * 32 + x / 8] >> (7 - (x % 8))) & 1;
            uint8_t* p = &s_rgba[(y * 256 + x) * 4];
            p[0] = p[1] = p[2] = on ? 255 : 0;
            p[3] = 255;
        }
    }
    return s_rgba;
}

EMSCRIPTEN_KEEPALIVE
const char* refLastError() {
    return s_error.c_str();
}

}  // extern "C"
