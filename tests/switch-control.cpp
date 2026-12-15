// SPDX-License-Identifier: GPL-3.0-only
#define MS43_SWITCH_BENCH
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
    assert(!busy() && !gpio[21] && !gpio[22]);
    assert(!active && !attached && !looping && output_level == LOW);
    for (auto &pin : camPins) assert(!pin.attached && !pin.running && pin.output == LOW);
}

static uint32_t begin(const char *cmd) {
    feed(cmd);
    assert(busy() && !active && !attached && !looping);
    return nowms - 1;
}

int main() {
    setup();
    idle();
    assert(isOutput[21] && isOutput[22]);
    for (auto text : {"GAS50\n", "TAP \n", "step\n", "\1STEP\n", "BRAKE1\n", "STEP1\r", "POTTEST\n", "CYCLE850\n"}) {
        feed(text);
        idle();
    }
    for (unsigned n = 0; n < 2; ++n) {
        nowms = n ? UINT32_MAX - 1000 : 5000;
        auto at = begin("STEP\n");
        assert(gpio[21] && !gpio[22]);
        for (unsigned i = 1; i < 8100; ++i) {
            assert(nowms - at == i);
            loop();
            assert(busy() && !active);
            assert(gpio[21] == (i < 5300 || (i >= 7200 && i < 7600)));
            assert(gpio[22] == (i >= 5800 && i < 6600));
        }
        loop();
        idle();
    }
    for (auto cmd : {"BRAKE\n", "TAP\n", "CONFIRM\n"}) {
        auto at = begin(cmd);
        const bool tap = cmd[0] == 'T';
        const unsigned duration = tap ? 800 : cmd[0] == 'B' ? 5500 : 400;
        while (nowms - at < duration) {
            assert(busy() && gpio[22] == tap && gpio[21] == !tap);
            loop();
        }
        loop();
        idle();
    }
    for (auto ms : {0, 5450, 5950, 6910, 7350, 7850}) {
        auto at = begin("STEP\r");
        while (nowms - at < unsigned(ms)) loop();
        feed("STOP\r\n");
        idle();
    }
    begin("STEP\n");
    nowms += 5800; // A stalled loop must not catch up by pressing the gas.
    loop();
    idle();
    begin("STEP\n");
    feed("CAM850\n");
    idle();
    feed("CAM1000\n");
    assert(active && !gpio[21] && !gpio[22]);
    feed("STEP\n");
    idle();
    auto at = begin("TAP\n");
    while (nowms - at < 797) loop();
    feed("STEP\n");
    idle();
    std::cout << "PASS switch timings, interlock, cancel at each stage, late loop, wrap and partial line\n";
}
