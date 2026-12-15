// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "BenchPins.h"
#include "CamPattern.h"
#include "RmtFirst.h"

#if !CONFIG_IDF_TARGET_ESP32
#error "Experimental cam output requires the classic ESP32 Dev Module"
#endif

namespace CamBench {
struct Channel {
    const int pin;
    rmt_data_t data[symbols] = {};
    bool attached = false;
    bool running = false;
};

static Channel channels[] = {{BenchPins::intake}, {BenchPins::exhaust}};

inline void quiet() {
    for (auto &ch : channels) {
        pinMode(ch.pin, OUTPUT);
        digitalWrite(ch.pin, LOW);
    }
}

inline bool stop() {
    bool ok = true;
    for (auto &ch : channels) {
        if (ch.running && !rmtWriteLooping(ch.pin, nullptr, 0)) ok = false;
        if (ch.attached && !rmtDeinit(ch.pin)) ok = false;
        ch.running = ch.attached = false;
    }
    quiet();
    return ok;
}

// Configure everything before starting a channel. The classic ESP32 has no
// hardware TX synchronizer. Start the crank last and bound software dispatch
// time. Only a three-channel capture can establish actual phase and polarity.
inline bool prepare(bool fast) {
    for (auto &ch : channels) {
        if (fast) makeCycle<1000>(ch.data, ch.pin == BenchPins::intake);
        else makeCycle<850>(ch.data, ch.pin == BenchPins::intake);
        ch.attached = rmtInit(ch.pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, CrankBench::hz);
        // Both ends of the cam pattern are HIGH. Match the end marker to
        // prevent a narrow low pulse on wrap. stop() still drives LOW.
        if (!ch.attached || !RmtFirst::clear(ch.pin) || !rmtSetEOT(ch.pin, HIGH)) return false;
    }
    return true;
}

inline bool start(int crank, rmt_data_t (&teeth)[CrankBench::teeth]) {
    const uint32_t first = micros();
    for (auto &ch : channels) {
        ch.running = rmtWriteLooping(ch.pin, ch.data, symbols);
        if (!ch.running) return false;
    }
    if (uint32_t(micros() - first) > 100) return false;
    if (!rmtWriteLooping(crank, teeth, CrankBench::teeth)) return false;
    if (uint32_t(micros() - first) <= 100) return true;
    rmtWriteLooping(crank, nullptr, 0);
    return false;
}
}
