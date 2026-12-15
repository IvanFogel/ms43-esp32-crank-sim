#pragma once
#include <stdint.h>

// Logic reference for an isolated MS43 bench. One RMT tick is 1 microsecond.
// A high signal at the ESP32 drives an external inverting transistor stage.
// Its ECU-side low-going edges are 6 crank degrees apart except across the gap.
namespace CrankBench {
constexpr uint32_t rpm = 850;  // Default reference for legacy callers.
constexpr uint32_t teeth = 58;
constexpr uint32_t hz = 1000000;
constexpr uint32_t halfSlotUs(uint32_t n, uint32_t speed = rpm) {
    return (n * 500000u + speed / 2u) / speed;
}
template<uint32_t speed = rpm, class Symbol>
void makeCycle(Symbol (&cycle)[teeth]) {
    static_assert(speed == 850 || speed == 1000, "Board supports two fixed references");
    for (uint32_t k = 0; k < teeth; ++k) {
        const auto start = halfSlotUs(2 * k, speed);
        const auto release = halfSlotUs(2 * k + 1, speed);
        const auto next = halfSlotUs(k + 1 == teeth ? 120 : 2 * k + 2, speed);
        cycle[k].level0 = 1;
        cycle[k].duration0 = release - start;
        cycle[k].level1 = 0;
        cycle[k].duration1 = next - release;
    }
}
static_assert(halfSlotUs(120, 1000) == 60000, "Expected 1000 rpm timing");
static_assert(halfSlotUs(120) == 70588, "Expected 850 rpm timing");
static_assert(halfSlotUs(120) - halfSlotUs(115) < 32768, "RMT duration overflow");
}
