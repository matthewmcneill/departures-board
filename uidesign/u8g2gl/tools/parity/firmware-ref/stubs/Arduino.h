/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/tools/parity/firmware-ref/stubs/Arduino.h
 * Description: The Arduino surface the legacy system boards and their widgets reach, for the
 *              DB-1 firmware reference. It takes layoutsim's guard (ARDUINO_COMPAT_H) so that
 *              layoutsim's own Arduino.h, reached through its Print.h, is skipped; unlike it,
 *              millis() is the reference's frame time in milliseconds (layoutsim's is the
 *              host clock in whole seconds), and random() is a fixed sequence.
 */
#ifndef ARDUINO_COMPAT_H
#define ARDUINO_COMPAT_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <string>
#include "Print.h"

class String : public std::string {
public:
    String() : std::string() {}
    String(const char* s) : std::string(s ? s : "") {}
    String(const std::string& s) : std::string(s) {}
    String(int num) : std::string(std::to_string(num)) {}
    String(unsigned int num) : std::string(std::to_string(num)) {}
    String(long num) : std::string(std::to_string(num)) {}
    String(unsigned long num) : std::string(std::to_string(num)) {}
    String(float num) : std::string(std::to_string(num)) {}
    String(double num) : std::string(std::to_string(num)) {}
};

class Printable {
public:
    virtual size_t printTo(Print& p) const = 0;
};

#define PROGMEM
#define PSTR(s) (s)
#define F(s) (s)
class __FlashStringHelper;
#define strcpy_P(dest, src) strcpy(dest, (const char*)(src))
#define pgm_read_byte(addr) (*(const uint8_t*)(addr))

/** The reference's frame time, set before each tick and render (ref_main.cpp). */
uint32_t millis();
/** A fixed sequence (ref_main.cpp), so a bounce is the same on every run. */
long random(long max);
long random(long min, long max);

#define yield() (void)0
#define pinMode(pin, mode) (void)0
#define digitalWrite(pin, val) (void)0
#define digitalRead(pin) 0
#define delay(ms) (void)0
#define delayMicroseconds(us) (void)0

#define SPI_MODE0 0
#define SPI_MODE1 1
#define SPI_MODE2 2
#define SPI_MODE3 3
#define MSBFIRST 0
#define SPI_CLOCK_DIV2 2
#define SPI_CLOCK_DIV4 4
#define SPI_CLOCK_DIV8 8
class MockSPI {
public:
    void begin() {}
    void end() {}
    void beginTransaction(void*) {}
    void endTransaction() {}
    uint8_t transfer(uint8_t) { return 0; }
    void transfer(void*, size_t) {}
    void setBitOrder(uint8_t) {}
    void setDataMode(uint8_t) {}
    void setClockDivider(uint8_t) {}
    void setClock(uint32_t) {}
};
extern MockSPI SPI;
class MockWire {
public:
    void begin() {}
    void beginTransmission(uint8_t) {}
    uint8_t endTransmission() { return 0; }
    size_t write(uint8_t) { return 1; }
    size_t write(const uint8_t*, size_t) { return 0; }
};
extern MockWire Wire;

#endif  // ARDUINO_COMPAT_H
