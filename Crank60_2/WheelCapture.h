// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "BenchPins.h"
#include <soc/gpio_reg.h>
#include <soc/soc.h>
#include <driver/gpio.h>
#include "WheelPattern.h"

// Input loopback at the physical GPIO pad. Compress each timestamp delta
// to 15 bits. Every valid edge is less than 11 ms from its predecessor.
namespace WheelCapture {
constexpr unsigned limit = Wheel::symbols * 2;
static volatile uint16_t samples[limit];
static volatile unsigned count = 0;
static volatile uint32_t previous = 0;
static volatile bool overflow = false;

static void ARDUINO_ISR_ATTR edge() {
    const auto now = micros();
    const unsigned i = count;
    const uint32_t delta = i ? uint32_t(now - previous) : 0;
    previous = now;
    if (delta > 32767 || i >= limit) { overflow = true; return; }
    const auto high = BenchPins::wheelLevel(REG_READ(GPIO_IN_REG));
    samples[i] = uint16_t(delta | (high << 15));
    count = i + 1;
}

inline void start() {
    count = 0;
    overflow = false;
    attachInterrupt(BenchPins::wheel, edge, CHANGE);
}

inline void stop() { detachInterrupt(BenchPins::wheel); }

inline void report(Wheel::Action action) {
    const unsigned n = count;
    const bool ok = !overflow && n == limit &&
                    gpio_input_enable(static_cast<gpio_num_t>(BenchPins::wheel)) == ESP_OK;
    const unsigned level = ok ? gpio_get_level(static_cast<gpio_num_t>(BenchPins::wheel)) : 2;
    Serial.printf("WHEEL %s %u\n", action == Wheel::Action::Next ? "NEXT" : "PREV", n);
    uint32_t t = 0;
    for (unsigned i = 0; i < n; ++i) {
        const auto v = samples[i];
        t += v & 32767;
        Serial.printf("%u %u\n", unsigned(t), unsigned(v >> 15));
    }
    Serial.printf("END %u\n", level);
}
}
