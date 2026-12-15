// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>

// Bench input only. Fixed MFL frames based on a published scope capture.
// The high and low durations here are ESP pad levels, before the one NPN.
// See docs/switch-bench.md for the source, model and physical boundaries.
namespace Wheel {
enum class Action { Neutral, Next, Prev };
constexpr unsigned frames = 574, symbols = 9 * frames;
constexpr uint32_t frameUs = 16320, totalUs = frames * frameUs;

constexpr uint8_t buttons(Action action, unsigned frame) {
    if (action == Action::Neutral) return 0xfe;
    // Leave time for the firmware to recognize the wheel. Both long
    // presses are plus. Minus is limited to the brief selection tap.
    if ((frame >= 190 && frame < 335) || (frame >= 421 && frame < 499)) return 0xb6;
    if (frame >= 369 && frame < 387) return action == Action::Next ? 0xb6 : 0xfc;
    return 0xfe;
}

template<class Symbol>
void generate(Action action, Symbol (&out)[symbols]) {
    for (unsigned frame = 0; frame < frames; ++frame) {
        const auto value = buttons(action, frame) | ((frame / 60) & 1);
        // Link each high time to the following low so pad transitions
        // alternate continuously. The initial low on the wire is sync.
        unsigned low = 336;
        for (unsigned i = 0; i < 9; ++i) {
            auto &s = out[9 * frame + i];
            const unsigned high = i == 8 ? 10608 : ((value & (128u >> i)) ? 336 : 168);
            s.level0 = 1;
            s.duration0 = low;
            s.level1 = 0;
            s.duration1 = high;
            if (i < 8) low = 672 - high;
        }
    }
}
}
