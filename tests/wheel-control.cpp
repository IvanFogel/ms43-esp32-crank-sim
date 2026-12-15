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
    assert(!busy() && !gpio[21] && !gpio[22] && !gpio[27]);
    assert(!active && !attached && !looping && output_level == LOW);
    assert(!mockTx::allocated && !mockTx::encoder && !mockTx::enabled);
    for (auto &pin : camPins) assert(!pin.attached && !pin.running && pin.output == LOW);
}

int main() {
    setup();
    idle();
    assert(isOutput[27]);
    feed("HELP\n");
    bool wheelPin = false, exhaustPin = false;
    for (auto &row : Serial.tx) {
        wheelPin |= row.find("GPIO27 MFL X60004/27") != std::string::npos;
        exhaustPin |= row.find("GPIO23 exhaust X60003/2") != std::string::npos;
    }
    assert(wheelPin && exhaustPin);
    for (auto text : {"NEXT+\n", "PREV 850\n", "PREV2000\n", "next\n", "WHEEL+\n", "READNEXT\n",
                      "READPREV\n", "MFL\n", "MINUS\n", "IO\n", "NEXT\x01\n"}) {
        feed(text);
        idle();
    }
    for (auto text : {"NEXT\n", "PREV\n", "WHEEL\r", "NEXT850\n", "PREV1000\n", "PREV850\n", "NEXT1000\n"}) {
        nowms = UINT32_MAX-4000;
        feed(text);
        const bool rpm = strlen(text) > 6;
        assert(busy() && mockTx::enabled && active == rpm && !gpio[21] && !gpio[22]);
        assert(mockTx::bytes == Wheel::symbols * sizeof(rmt_symbol_word_t));
        assert(camPins[0].running == rpm && camPins[1].running == rpm);
        if (rpm) assert(cycle_us == (strstr(text, "850") ? 70588u : 60000u));
        nowms += 9365;
        loop();
        assert(busy());
        assert(!mockTx::callback.on_trans_done(&mockTx::fail, nullptr, nullptr));
        loop();
        idle();
    }
    for (auto text : {"STOP\n", "TAP\n", "NEXT\n", "BENCH1000\n", "CAM850\n"}) {
        feed("NEXT850\n");
        assert(busy() && active);
        feed(text);
        idle();
    }
    feed("PREV\n");
    nowms += 10000;
    loop();
    idle();
    for (int failurePoint : {1,2,3,4,5}) {
        mockTx::fail = failurePoint;
        feed("NEXT850\n");
        loop();
        idle();
    }
    mockTx::fail = 0;
    for (unsigned i = 0; i < 100; ++i) {
        feed("NEXT\n");
        assert(busy() && !active);
        feed("STOP\n");
        idle();
    }
    std::cout << "PASS MFL controls, RPM combinations, cancellation, timeout, failures and repeatability\n";
}
