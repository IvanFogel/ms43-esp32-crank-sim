// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "BenchPins.h"
#include <driver/gpio.h>
#include <soc/gpio_reg.h>
#include <soc/soc.h>
#include "ToothPattern.h"

#if !CONFIG_IDF_TARGET_ESP32 || !defined(MS43_EXPERIMENTAL_CAMS)
#error "Pad capture requires the classic ESP32 and MS43_EXPERIMENTAL_CAMS"
#endif

// USB-only bench check. Sample all three pads from the same input register.
// No serial prints, dynamic memory or pin remapping during the capture.
namespace PadCapture {
struct Edge { uint32_t us, mask; };
static Edge samples[1060];
static unsigned count = 0;
static uint32_t first = 0, span = 0, rpm = 0;
static bool collecting = false;

inline uint32_t pins() {
    return BenchPins::shaftMask(REG_READ(GPIO_IN_REG));
}

inline bool enableReadback() {
    constexpr int pads[] = {BenchPins::crank, BenchPins::intake, BenchPins::exhaust};
    for (int pin : pads)
        if (gpio_input_enable(static_cast<gpio_num_t>(pin)) != ESP_OK) return false;
    return true;
}

inline bool begin(bool fast) {
    if (!enableReadback()) return false;
    rpm = fast ? 1000 : 850;
    // 8.25 turns provides seven complete turns between observed gaps.
    span = CrankBench::halfSlotUs(120, rpm) * 33 / 4;
    count = 1;
    first = micros();
    samples[0] = {0, pins()};
    collecting = true;
    return true;
}

inline bool finished() {
    const uint32_t t = micros() - first;
    const auto mask = pins();
    if (mask != samples[count - 1].mask) {
        samples[count++] = {t, mask};
        if (count == sizeof(samples) / sizeof(*samples)) return true;
    }
    return t >= span;
}

inline void report() {
    // The RMT outputs have already stopped and the GPIOs have been set low.
    const bool ok = enableReadback() && count < sizeof(samples) / sizeof(*samples);
    const unsigned levels = ok ? pins() : 8;
    Serial.printf("CAPTURE %u %u\n", unsigned(rpm), count);
    for (unsigned i = 0; i < count; ++i)
        Serial.printf("%u %u\n", unsigned(samples[i].us), unsigned(samples[i].mask));
    Serial.printf("END %u\n", levels);
}
}
