// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>

// Classic ESP32 only. MFL is on X60004 pin 27. X60003 pin 27 is oil
// temperature and never part of this simulator. See docs/switch-bench.pdf.
namespace BenchPins {
constexpr int crank = 25, intake = 26, exhaust = 23, wheel = 27;
constexpr int brake = 21, gas = 22, potMosi = 13;

// Keep the serialized mask order independent of the physical pin order.
constexpr uint32_t shaftMask(uint32_t pads) {
    return ((pads >> crank) & 1u) | (((pads >> intake) & 1u) << 1)
         | (((pads >> exhaust) & 1u) << 2);
}
constexpr uint32_t wheelLevel(uint32_t pads) { return (pads >> wheel) & 1u; }
}
