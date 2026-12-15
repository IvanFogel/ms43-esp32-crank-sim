// SPDX-License-Identifier: GPL-3.0-only
#include "Arduino.h"
#include "../Crank60_2/Crank60_2.ino"
#include <iostream>
#include <cmath>

#ifdef NDEBUG
#error "Run these tests with assertions enabled"
#endif

// Check times against the ideal tooth grid, independently of halfSlotUs().
template <unsigned speed> static void checkTiming() {
    rmt_data_t pattern[58] = {};
    CrankBench::makeCycle<speed>(pattern);
    const double slot = 1'000'000.0 / speed;
    unsigned elapsed = 0;
    for (unsigned index = 0; index < 58; ++index) {
        const auto &tooth = pattern[index];
        assert(tooth.level0 == 1 && tooth.level1 == 0);
        assert(tooth.duration0 > 0 && tooth.duration0 < 32768);
        assert(tooth.duration1 > 0 && tooth.duration1 < 32768);
        assert(std::abs(elapsed - index * slot) <= 0.50001);
        elapsed += tooth.duration0;
        assert(std::abs(elapsed - (index + 0.5) * slot) <= 0.50001);
        elapsed += tooth.duration1;
        const double next = (index == 57 ? 60 : index + 1) * slot;
        assert(std::abs(elapsed - next) <= 0.50001);
    }
    assert(elapsed == (speed == 850 ? 70588 : 60000));
    std::cout << "PASS " << speed << " RPM, 58 pulses, " << elapsed << " us per revolution\n";
}
static void feed(const std::string &data) {
    for (unsigned char c : data)
        Serial.rx.push_back(c);
    while (Serial.available())
        loop();
}
static void idle() {
    assert(!active && output_level == LOW && !attached && !looping);
}
static void running() {
    assert(active && attached && looping);
}
int main() {
    checkTiming<850>();
    checkTiming<1000>();
    setup();
    idle();
    for (auto invalid : {"NEXT\n", "PREV\n", "NEXT850\n", "WHEEL\n", "STEP\n", "TAP\n", "CONFIRM\n", "BRAKE\n", "CAM850\n", "CAM1000\r", "\n\r", "BENCH85\r", "000BENCH850\n", "bench850\n", "BENCH850 \n",
                         " BENCH850\n", "foo\n", "STOP\n", "\1BENCH850\n", "BENCH850\t\n",
                         "BENCH8500000000000000000000000000000000000\n"}) {
        feed(invalid);
        idle();
        assert(starts == 0);
    }
    feed(std::string("BENCH850\0\n", 10));
    idle();
    assert(!starts);
    feed("BENCH850");
    idle();
    assert(!starts);
    feed("\r\n");
    running();
    assert(starts == 1 && cycle_us == 70588);
    feed("STOP\r\n");
    idle();
    assert(Serial.tx.back() == "Stopped");
    std::cout << "PASS boot idle, malformed input, exact command, CRLF and manual stop\n";
    feed("BENCH1000\n");
    running();
    assert(cycle_us == 60000);
    nowms = started + 14999u;
    loop();
    running();
    loop();
    idle();
    feed("BENCH1000\r\n");
    running();
    feed("BENCH850\n");
    idle();
    feed("BENCH850\n");
    running();
    assert(cycle_us == 70588);
    feed("STOP\n");
    idle();
    feed("BENCH10000\n");
    idle();
    feed("BENCH1000 \n");
    idle();
    feed("BENCH100\n");
    idle();
    std::cout << "PASS 1000 rpm command, duration, timeout, malformed input, active repeat "
                 "and return to 850\n";
    for (uint32_t t : {uint32_t(1), uint32_t(UINT32_MAX - 40), uint32_t(UINT32_MAX - 2500)}) {
        nowms = t;
        feed("BENCH850\n");
        running();
        nowms = started + 14999u;
        loop();
        running();
        loop();
        idle();
        assert(Serial.tx.back() == "Stopped");
    }
    std::cout << "PASS 15000 ms software timeout before and across uint32 wrap\n";
    feed("BENCH850\n");
    running();
    feed("BENCH850\n");
    idle();
    feed("BENCH850\n");
    running();
    feed("other\n");
    idle();
    std::cout << "PASS extra nonempty command stops active output\n";
    for (auto failureMode : {Fail::Init, Fail::Eot, Fail::Start}) {
        failure = failureMode;
        feed("BENCH850\n");
        idle();
        assert(Serial.tx.back() ==
               (failure == Fail::Init ? "RMT unavailable" : "RMT start failed"));
    }
    failure = Fail::Stop;
    feed("BENCH850\n");
    running();
    feed("STOP\n");
    idle();
    assert(Serial.tx.back().find("RMT stop error") == 0);
    std::cout << "PASS simulated RMT init, start and stop error handling\n";
    failure = Fail::None;
    for (int k = 0; k < 1000; ++k) {
        feed("BENCH850\n");
        running();
        feed("STOP\n");
        idle();
    }
    std::cout << "PASS 1000 software start and stop cycles (mock GPIO and RMT)\n";
}
