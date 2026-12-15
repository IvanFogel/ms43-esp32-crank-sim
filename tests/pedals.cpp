// SPDX-License-Identifier: GPL-3.0-only
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include "../Crank60_2/PedalPattern.h"

#ifdef NDEBUG
#error "Run the checks with assertions enabled"
#endif

int main() {
    using namespace PedalBench;
    for (unsigned peak : {85u, 164u, 243u, 255u}) {
        unsigned last = 0, highest = 0;
        for (unsigned t = 0; t <= 4000; ++t) {
            const auto v = sample(Mode::Gas, peak, t);
            assert(!v.brake && v.wiper <= peak);
            assert(v.done == (t >= 4000));
            assert(v.wiper <= last + 1 && last <= v.wiper + 1u);
            if (t <= 1300) assert(v.wiper >= last);
            if (t >= 1300 && t <= 2700) assert(v.wiper == peak);
            if (t >= 2700) assert(v.wiper <= last);
            if (v.wiper > highest) highest = v.wiper;
            last = v.wiper;
        }
        assert(highest == peak && last == 0);
    }
    unsigned pressEdges = 0, brakeEdges = 0;
    bool pressed = false, brake = false;
    for (unsigned t = 0; t <= 9700; ++t) {
        const auto b = sample(Mode::Brake, 0, t);
        assert(!b.wiper && b.brake == (t < 5500) && b.done == (t >= 5500));
        const auto s = sample(Mode::Step, 0, t);
        assert(s.brake == (t < 5300 || (t >= 9000 && t < 9400)));
        assert(s.done == (t >= 9700));
        assert(s.wiper <= 164 && (!s.brake || !s.wiper));
        if (s.wiper >= 100 && !pressed) ++pressEdges;
        if (s.brake && !brake) ++brakeEdges;
        pressed = s.wiper >= 100;
        brake = s.brake;
    }
    assert(brakeEdges == 2 && pressEdges == 1 && !brake && !pressed);
    for (auto mode : {Mode::Gas, Mode::Brake, Mode::Step, Mode::Idle}) {
        const auto v = sample(mode, 255, UINT32_MAX);
        assert(v.done && !v.wiper && !v.brake);
    }
    std::puts("PASS throttle ramps, brake duration, one full stationary sequence and end states");
}
