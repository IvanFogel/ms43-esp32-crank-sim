// SPDX-License-Identifier: GPL-3.0-only
#include "Arduino.h"
#include "../Crank60_2/RmtFirst.h"
#include <iostream>

int main() {
    // Every combination of chosen pin and current RMT allocation. Never
    // assume a fixed channel number or change an unrelated channel.
    for (int id = 0; id < 8; ++id) rmt_periph_signals.groups[0].channels[id].tx_sig = 87 + id;
    for (int pin : {23, 25, 26, 27}) {
        for (int id = -1; id < 8; ++id) {
            for (auto &v : RMTMEM) v = 0x805003CC;
            GPIO.func_out_sel_cfg[pin].func_sel = 87 + id;
            assert(RmtFirst::clear(pin) == (id >= 0));
            for (int j = 0; j < 8*64; ++j)
                assert(RMTMEM[j] == (j == id * 64 ? 0u : 0x805003CCu));
        }
    }
    std::cout << "PASS first symbol is cleared only in the allocated channel\n";
}
