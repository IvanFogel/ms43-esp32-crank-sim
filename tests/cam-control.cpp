// SPDX-License-Identifier: GPL-3.0-only
#define MS43_EXPERIMENTAL_CAMS
#include "Arduino.h"
#include "../Crank60_2/Crank60_2.ino"
#include <iostream>

#ifdef NDEBUG
#error "Run these tests with assertions enabled"
#endif

static void feed(const char *text) {
    for (; *text; ++text) Serial.rx.push_back(*text);
    while (Serial.available()) loop();
}

static void idle() {
    assert(!active && !attached && !looping && output_level == LOW);
    for (const auto &pin : camPins) assert(!pin.attached && !pin.running && pin.output == LOW);
}

int main() {
    setup();
    idle();
    for (auto text : {"CAM850 \n", "CAM8500\n", "CAM100\r", "CAM1000x\n", "\1CAM850\n"}) {
        feed(text);
        idle();
    }
    feed("CAM850\r\n");
    assert(active && looping && cycle_us == 70588);
    for (const auto &pin : camPins) assert(pin.running && pin.period == 141176);
    feed("STOP\n");
    idle();
    feed("BENCH1000\n");
    assert(active && looping);
    for (const auto &pin : camPins) assert(!pin.attached);
    feed("CAM850\n");
    idle();
    nowms = UINT32_MAX - 1000;
    fakeMicros = UINT32_MAX - 8;
    feed("CAM1000\n");
    assert(active && looping && cycle_us == 60000);
    for (const auto &pin : camPins) assert(pin.running && pin.period == 120000);
    nowms = started + 14999;
    loop();
    assert(active);
    loop();
    idle();
    for (int badPin : {26, 23, 25}) {
        for (auto fail : {Fail::Init, Fail::Eot, Fail::Start}) {
            failPin = badPin;
            failure = fail;
            feed("CAM1000\n");
            idle();
        }
        failure = Fail::Stop;
        feed("CAM1000\n");
        assert(active);
        feed("STOP\n");
        idle();
        assert(Serial.tx.back().find("RMT stop error") == 0);
    }
    failure = Fail::None;
    startCost = 101;
    feed("CAM850\n");
    idle();
    startCost = 4;
    for (unsigned i = 0; i < 1000; ++i) {
        feed(i % 2 ? "CAM850\n" : "CAM1000\n");
        assert(active && looping && camPins[0].running && camPins[1].running);
        feed("STOP\n");
        idle();
    }
    std::cout << "PASS cam commands, cancellation, timeout, skew guard, failure cleanup and 1000 cycles\n";
}
