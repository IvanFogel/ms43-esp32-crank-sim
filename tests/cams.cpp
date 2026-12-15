// SPDX-License-Identifier: GPL-3.0-only
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../Crank60_2/ToothPattern.h"
#include "../Crank60_2/CamPattern.h"

struct Symbol {
    unsigned duration0, level0, duration1, level1;
};

template<unsigned rpm> void pattern(bool intake) {
    Symbol pulse[CamBench::symbols] = {};
    CamBench::makeCycle<rpm>(pulse, intake);
    const unsigned period = 2 * CrankBench::halfSlotUs(120, rpm);
    const double highAt = (intake ? 250.125 : 106.5) - 6.0;
    const unsigned rise = std::lround(highAt * period / 720.0);
    unsigned elapsed = 0;
    unsigned transitions = 0;
    unsigned previous = 1;
    auto append = [&](unsigned level, unsigned length) {
        assert(length && length < 32768);
        if (previous != level) {
            assert(elapsed == (transitions == 0 ? rise : rise + period / 2));
            ++transitions;
        }
        // The external NPN stage inverts the GPIO, so the high half-turn at
        // the ECU corresponds to a low level at the ESP32.
        for (unsigned t = elapsed; t < elapsed + length; ++t)
            assert(level == unsigned(t < rise || t >= rise + period / 2));
        elapsed += length;
        previous = level;
    };
    for (auto v : pulse) {
        append(v.level0, v.duration0);
        append(v.level1, v.duration1);
    }
    assert(transitions == 2 && elapsed == period && previous == 1);
    std::printf("PASS %u rpm %s cam rises at %u us, falls at %u us, repeats after %u us\n",
                rpm, intake ? "intake" : "exhaust", rise, rise + period / 2, elapsed);
}
int main() {
    pattern<850>(true);
    pattern<850>(false);
    pattern<1000>(true);
    pattern<1000>(false);
}
