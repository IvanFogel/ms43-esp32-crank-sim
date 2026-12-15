// SPDX-License-Identifier: GPL-3.0-only
// Dump the actual symbols from the sketch. One turn of crank, two turns for
// each cam. The emulator test repeats and inverts each channel independently.
#include "../../Crank60_2/CamPattern.h"
#include <iostream>
#include <string>

struct Symbol {
    unsigned duration0, level0, duration1, level1;
};

template<unsigned n> void dump(unsigned pin, const Symbol (&symbols)[n]) {
    for (const auto &s : symbols) {
        std::cout << pin << ' ' << s.level0 << ' ' << s.duration0 << '\n';
        std::cout << pin << ' ' << s.level1 << ' ' << s.duration1 << '\n';
    }
}

template<unsigned rpm> void generate() {
    Symbol crank[CrankBench::teeth]{};
    Symbol cam[CamBench::symbols]{};
    CrankBench::makeCycle<rpm>(crank);
    dump(25, crank);
    CamBench::makeCycle<rpm>(cam, true);
    dump(26, cam);
    CamBench::makeCycle<rpm>(cam, false);
    dump(23, cam);
}

int main(int argc, char **argv) {
    if (argc != 2) return 1;
    const std::string rpm(argv[1]);
    if (rpm == "850") generate<850>();
    else if (rpm == "1000") generate<1000>();
    else return 1;
}
