// SPDX-License-Identifier: GPL-3.0-only
#include <cassert>
#include <iostream>
#include "../Crank60_2/BenchPins.h"
#ifdef NDEBUG
#error "Run these tests with assertions enabled"
#endif

int main() {
    using namespace BenchPins;
    static_assert(crank == 25 && intake == 26 && exhaust == 23 && wheel == 27);
    static_assert(brake == 21 && gas == 22 && potMosi == 13);
    for (unsigned v = 0; v < 128; ++v) {
        uint32_t ports = (v & 1u) << 25 | ((v >> 1) & 1u) << 26 | ((v >> 2) & 1u) << 23 |
                         ((v >> 3) & 1u) << 27 | ((v >> 4) & 1u) << 21 |
                         ((v >> 5) & 1u) << 22 | ((v >> 6) & 1u) << 13;
        assert(shaftMask(ports) == (v & 7));
        assert(wheelLevel(ports) == ((v >> 3) & 1));
    }
    std::cout << "PASS 128 combinations of shaft, wheel, relay and optional SPI pad levels\n";
}
