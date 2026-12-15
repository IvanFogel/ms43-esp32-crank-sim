// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ToothPattern.h"

// Fixed rest positions from MS43Sim EngineShaft. These are logic-level targets
// at the processor. The external input stages still need scope verification.
namespace CamBench {
constexpr unsigned symbols = 4;
template<uint32_t speed, class Symbol>
void makeCycle(Symbol (&cycle)[symbols], bool intake) {
    static_assert(speed == 850 || speed == 1000, "Only the two crank references are supported");
    // Match two *rounded* crank periods exactly, or the phase drifts every cycle.
    constexpr uint32_t turn = CrankBench::halfSlotUs(120, speed);
    constexpr uint32_t period = 2 * turn;
    static_assert(turn < 4 * 32768, "RMT duration overflow");
    // The first falling tooth is 6 degrees into the simulator's frame. Express
    // (250.125 - 6) and (106.5 - 6) in eighths of a degree from that edge.
    const uint32_t angle = intake ? 1953 : 804;
    const uint32_t rise = (period * angle + 2880) / 5760;
    const uint32_t tail = turn - rise;
    // The external NPNs invert the pins. Split each interval so no RMT
    // half-symbol exceeds 15 bits, with no change in level at a split.
    const uint32_t lengths[] = {rise, turn / 2, turn - turn / 2, tail};
    for (unsigned i = 0; i < symbols; ++i) {
        cycle[i].level0 = (i == 0 || i == symbols - 1);
        cycle[i].level1 = cycle[i].level0;
        cycle[i].duration0 = lengths[i] / 2;
        cycle[i].duration1 = lengths[i] - lengths[i] / 2;
    }
}
}
