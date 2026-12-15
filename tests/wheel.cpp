// SPDX-License-Identifier: GPL-3.0-only
#include <cassert>
#include <cstdint>
#include <iostream>
#include "../Crank60_2/WheelPattern.h"
#ifdef NDEBUG
#error "Run these tests with assertions enabled"
#endif

struct Symbol { unsigned duration0, level0, duration1, level1; };

int main() {
    using namespace Wheel;
    static_assert(frames == 574 && symbols == frames * 9);
    static_assert(totalUs == 9367680);
    Symbol data[symbols]{};
    for (auto action : {Action::Next, Action::Prev, Action::Neutral}) {
        generate(action, data);
        unsigned elapsed = 0;
        for (unsigned f = 0; f < frames; ++f) {
            unsigned wire = 0, on = 0;
            const auto *frame = &data[f * 9];
            for (unsigned i = 0; i < 9; ++i) {
                const auto &s = frame[i];
                assert(s.level0 == 1 && s.level1 == 0); // External NPN inverts.
                assert(s.duration0 == 336 || s.duration0 == 504);
                if (i == 0) assert(s.duration0 == 336);
                else assert(frame[i-1].duration1 + s.duration0 == 672);
                if (i == 8) assert(s.duration1 == 10608);
                else {
                    assert(s.duration1 == 168 || s.duration1 == 336);
                    wire = (wire << 1) | (s.duration1 == 336);
                }
                on += s.duration0 + s.duration1;
            }
            assert(on == 16320);
            elapsed += on;
            const bool held = (f >= 190 && f < 335) || (f >= 421 && f < 499);
            const bool tap = f >= 369 && f < 387;
            unsigned expected = 0xfe;
            if (action != Action::Neutral) {
                if (held) expected = 0xb6;
                if (tap) expected = action == Action::Next ? 0xb6 : 0xfc;
            }
            assert(wire == (expected | ((f / 60) & 1)));
        }
        assert(elapsed == totalUs);
    }
    std::cout << "PASS 3 MFL patterns, all 1722 frames, polarity, fixed bit slots and heartbeat\n";
}
