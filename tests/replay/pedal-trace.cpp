// SPDX-License-Identifier: GPL-3.0-only
// Exercise the real serial parser and output code against the simulated
// SPI register and pins. No hardware connection is opened.
#define MS43_EXPERIMENTAL_PEDALS
#define MS43_EXPERIMENTAL_CAMS
#include "Arduino.h"
#include "SPI.h"
#include "../../Crank60_2/Crank60_2.ino"
#include <iostream>

#ifdef NDEBUG
#error "Run the checks with assertions enabled"
#endif

int main(int argc, char **argv) {
    setup();
    std::vector<std::string> plan = {"BRAKE", "GAS25", "GAS50", "GAS75", "STEP"};
    const bool cycling = argc == 2;
    if (cycling) {
        const std::string rpm(argv[1]);
        if (rpm != "850" && rpm != "1000") return 2;
        plan = {"CYCLE" + rpm};
    } else if (argc != 1) return 2;
    for (const auto &cmd : plan) {
        for (auto c : std::string(cmd)+"\n") Serial.rx.push_back(c);
        while (Serial.available()) loop();
        assert(PedalBench::busy() && active == cycling);
        for (unsigned ms = 0; ms <= 11000; ms += 10) {
            assert(!PedalBench::busy() || (active == cycling && looping == cycling));
            std::cout << cmd << ' ' << ms << ' ' << unsigned(SPI.value)
                      << ' ' << gpio[33] << ' ' << gpio[21] << '\n';
            if (!PedalBench::busy()) break;
            for (int j = 0; j < 10; ++j) loop();
        }
        assert(!busy() && !gpio[33] && !gpio[21]);
    }
}
