// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "BenchPins.h"
#include <SPI.h>
#include "PedalPattern.h"

#if !CONFIG_IDF_TARGET_ESP32
#error "Experimental pedal output requires the classic ESP32 Dev Module"
#endif

namespace PedalBench {
constexpr int chipSelect = 32, shutdownPin = 33, brakePin = BenchPins::brake;
static Mode mode = Mode::Idle;
static uint8_t peak = 0;
static uint32_t startMs = 0, lastMs = 0;

inline bool busy() { return mode != Mode::Idle; }

inline void release() {
    // Hardware SHDN low selects terminal B even if SPI is disconnected.
    digitalWrite(shutdownPin, LOW);
    digitalWrite(brakePin, LOW);
    mode = Mode::Idle;
}

inline void setupPins() {
    pinMode(shutdownPin, OUTPUT);
    pinMode(brakePin, OUTPUT);
    release();
    pinMode(chipSelect, OUTPUT);
    digitalWrite(chipSelect, HIGH);
    SPI.begin(18, 19, BenchPins::potMosi, -1);
}

// MCP41HV51, DS20005207B table 7-2. The seventh bit shifted out by the
// part is 1 on an accepted command. Read the actual wiper register as well.
inline bool transfer(uint8_t command, uint8_t value, uint8_t &reply) {
    SPI.beginTransaction(SPISettings(500000, MSBFIRST, SPI_MODE0));
    digitalWrite(chipSelect, LOW);
    const uint8_t status = SPI.transfer(command);
    reply = SPI.transfer(value);
    digitalWrite(chipSelect, HIGH);
    SPI.endTransaction();
    return (status & 2u) != 0;
}

inline bool writeChecked(uint8_t value) {
    uint8_t reply;
    return transfer(0x00, value, reply) && transfer(0x0C, 0, reply) && reply == value;
}

inline void fault() {
    release();
    Serial.println("Pedal fault. Outputs released. Check timing, SPI and both supplies.");
}

inline bool probe() {
    release();
    // Require two distinct values and a return to zero with SHDN still low.
    // A disconnected data line cannot pass by returning all 00 or all FF.
    if (writeChecked(0x55) && writeChecked(0xAA) && writeChecked(0)) return true;
    fault();
    return false;
}

inline void stop() {
    release();
    Serial.println("Stopped");
}

inline void tick(uint32_t now) {
    if (!busy()) return;
    const uint32_t elapsed = now - startMs;
    const auto point = sample(mode, peak, elapsed);
    if (point.done) {
        if (mode == Mode::Cycle) release(); // crank controller reports the stop
        else stop();
        return;
    }
    // Stop if the main loop stalls instead of jumping to a new pedal level.
    const uint32_t gap = now - lastMs;
    if (gap > 100) { fault(); return; }
    if (gap < 10) return;
    lastMs = now;
    if (!point.wiper) {
        digitalWrite(shutdownPin, LOW);
        digitalWrite(brakePin, point.brake ? HIGH : LOW);
        return;
    }
    digitalWrite(brakePin, LOW);
    if (!writeChecked(point.wiper)) { fault(); return; }
    digitalWrite(shutdownPin, HIGH);
}

inline void begin(Mode requested, uint8_t value) {
    mode = requested;
    peak = value;
    startMs = millis();
    lastMs = startMs - 10;
    tick(startMs);
    if (busy()) Serial.println("Pedal test running. Send STOP to end.");
}

// Called only from the idle parser. No raw GPIO, arbitrary SPI or hold mode.
inline bool command(const char *text) {
    Mode requested;
    uint8_t value = 0;
    if (!strcmp(text, "POTTEST")) {
        if (probe()) Serial.println("Wiper SPI OK. SHDN held low. Check analog levels separately.");
        return true;
    }
    if (!strcmp(text, "BRAKE")) requested = Mode::Brake;
    else if (!strcmp(text, "STEP")) requested = Mode::Step;
    else {
        requested = Mode::Gas;
        if (!strcmp(text, "GAS25")) value = gas25;
        else if (!strcmp(text, "GAS50")) value = gas50;
        else if (!strcmp(text, "GAS75")) value = gas75;
        else return false;
    }
    if (requested != Mode::Brake && !probe()) return true;
    begin(requested, value);
    return true;
}
}
