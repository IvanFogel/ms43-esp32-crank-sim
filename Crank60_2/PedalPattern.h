// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>

// Fixed, time-bounded test vectors. A code is a fraction of the hardware
// voltage span (255 = P0A), not a percent of throttle or engine load.
namespace PedalBench {
enum class Mode { Idle, Gas, Brake, Step, Cycle };
// Nominal B25 values from replay of the buffered 5 V circuit. Check the
// voltages at the load before trying the sweep. No full-scale command.
constexpr uint8_t gas25 = 85, gas50 = 164, gas75 = 243;
struct Sample {
    uint8_t wiper;
    bool brake;
    bool done;
};
constexpr Sample released{0, false, false}, pressed{0, true, false}, finished{0, false, true};

constexpr uint8_t ramp(uint8_t peak, uint32_t t, uint32_t hold) {
    constexpr uint32_t slope = 1200;
    if (t >= 2 * slope + hold) return 0;
    if (t >= slope && t <= slope + hold) return peak;
    const auto distance = t < slope ? t : 2 * slope + hold - t;
    return (distance * peak + slope / 2) / slope;
}

constexpr Sample sample(Mode mode, uint8_t peak, uint32_t elapsed) {
    switch (mode) {
    case Mode::Gas:
        if (elapsed >= 4000) return finished;
        if (elapsed < 100) return released;
        return {ramp(peak, elapsed - 100, 1400), false, false};
    case Mode::Brake:
        return elapsed < 5500 ? pressed : finished;
    case Mode::Step:
        if (elapsed < 5300) return pressed;
        if (elapsed < 5700) return released;
        if (elapsed < 8500) return {ramp(gas50, elapsed - 5700, 400), false, false};
        if (elapsed < 9000) return released;
        if (elapsed < 9400) return pressed;
        return elapsed < 9700 ? released : finished;
    case Mode::Cycle:
        if (elapsed < 3100) return released;
        if (elapsed < 6900) return {ramp(gas25, elapsed - 3100, 1400), false, false};
        if (elapsed < 7500) return released;
        if (elapsed < 8200) return pressed;
        return elapsed < 9500 ? released : finished;
    default:
        return finished;
    }
}
}
