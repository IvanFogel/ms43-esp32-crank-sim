// SPDX-License-Identifier: GPL-3.0-only
#include "../../Crank60_2/WheelPattern.h"
#include <iostream>
#include <string>
struct Symbol { unsigned duration0, level0, duration1, level1; };
int main(int argc, char **argv) {
    if (argc != 2) return 1;
    std::string cmd = argv[1];
    if (cmd != "NEXT" && cmd != "PREV" && cmd != "WHEEL") return 2;
    Symbol data[Wheel::symbols]{};
    auto action = cmd == "NEXT" ? Wheel::Action::Next :
                  cmd == "PREV" ? Wheel::Action::Prev : Wheel::Action::Neutral;
    Wheel::generate(action, data);
    std::cout << "WHEEL " << cmd << " " << Wheel::symbols*2 << "\n";
    unsigned t = 0;
    for (const auto &s : data) {
        std::cout << t << " " << s.level0 << "\n";
        t += s.duration0;
        std::cout << t << " " << s.level1 << "\n";
        t += s.duration1;
    }
    std::cout << "END 0\n";
}
