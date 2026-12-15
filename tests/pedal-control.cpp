// SPDX-License-Identifier: GPL-3.0-only
#define MS43_EXPERIMENTAL_PEDALS
#define MS43_EXPERIMENTAL_CAMS
#include "Arduino.h"
#include "SPI.h"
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
    assert(!gpio[21] && !gpio[33] && gpio[32] && !SPI.inTransaction);
}

static void runFor(unsigned ms) {
    while (ms--) loop();
}

int main() {
    setup();
    idle();
    assert(isOutput[21] && isOutput[32] && isOutput[33]);
    for (auto malformed : {"GAS0\n", "GAS100\n", "GAS101\n", "GAS50 \n", "STEPjunk\n", "BReAK\n",
                           " BRAKE\n", "STEP\t\n", "GAS50GAS50GAS50GAS50GAS50\r"}) {
        feed(malformed);
        idle();
    }
    assert(!SPI.writes);
    feed("POTTEST\n");
    idle();
    assert(SPI.value == 0 && SPI.writes >= 3 && SPI.reads >= 3);
    const auto count = SPI.writes;
    feed("BRAKE\n");
    assert(gpio[21] && !gpio[33]);
    runFor(5499);
    assert(gpio[21]);
    runFor(1);
    idle();
    assert(SPI.writes == count);
    feed("GAS50\r\n");
    runFor(1510);
    assert(gpio[33] && SPI.value == 164 && !gpio[21] && !looping);
    feed("STOP\n");
    idle();
    feed("GAS75\n");
    runFor(1610);
    assert(gpio[33] && SPI.value == 243);
    feed("CAM850\n");
    idle();
    feed("CAM1000\n");
    assert(looping && !gpio[21] && !gpio[33]);
    feed("STEP\n");
    idle();
    for (auto fault : {SpiFault::StuckLow, SpiFault::StuckHigh, SpiFault::BadValue,
                       SpiFault::Reject, SpiFault::IgnoreWrite}) {
        SPI.fault = fault;
        feed("STEP\n");
        idle();
        assert(Serial.tx.back().find("Pedal fault") == 0);
        SPI.fault = SpiFault::None;
    }
    feed("GAS50\n");
    runFor(550);
    assert(gpio[33] && SPI.value > 0);
    SPI.fault = SpiFault::StuckLow;
    runFor(20);
    idle();
    SPI.fault = SpiFault::None;
    feed("GAS25\n");
    runFor(1410);
    assert(gpio[33] && SPI.value == 85);
    runFor(2600);
    idle();
    nowms = UINT32_MAX - 900;
    feed("STEP\n");
    runFor(4800);
    assert(gpio[21] && !gpio[33]);
    runFor(800);
    idle();
    runFor(1500);
    assert(!gpio[21] && gpio[33] && SPI.value == 164);
    runFor(2010);
    assert(gpio[21] && !gpio[33]);
    runFor(600);
    idle();
    // An input that straddles the automatic stop must never arm a second run.
    feed("BRAKE\n");
    runFor(5490);
    feed("CAM8");
    runFor(20);
    feed("50\n");
    idle();
    feed("GAS50\n");
    runFor(350);
    nowms += 500;
    loop();
    idle();
    feed("CYCLE850\n");
    assert(active && looping && cycle_us == 70588 && camPins[0].running && camPins[1].running);
    runFor(2950);
    assert(!gpio[21] && !gpio[33] && SPI.value == 0);
    runFor(1600);
    assert(gpio[33] && !gpio[21] && SPI.value == 85);
    runFor(2550);
    assert(!gpio[33] && !gpio[21] && active);
    runFor(700);
    assert(gpio[21] && !gpio[33] && active);
    runFor(1700);
    idle();
    assert(!busy());
    feed("CYCLE1000\n");
    assert(active && cycle_us == 60000);
    runFor(3800);
    feed("STOP\n");
    idle();
    assert(!busy());
    feed("CYCLE1000\n");
    runFor(4000);
    SPI.fault = SpiFault::Reject;
    runFor(15);
    idle();
    assert(!busy());
    const int oldStarts = starts;
    feed("CYCLE850\n");
    idle();
    assert(starts == oldStarts && !busy());
    SPI.fault = SpiFault::None;
    failure = Fail::Init;
    failPin = 26;
    feed("CYCLE850\n");
    idle();
    assert(!busy());
    failure = Fail::None;
    std::cout << "PASS combined timing, stop, SPI and cam start failures\n";
    std::cout << "PASS pedal I/O, SPI faults, command isolation, timeout, lag, wrap and STOP\n";
}
