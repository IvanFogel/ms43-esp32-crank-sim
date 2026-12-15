// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "BenchPins.h"
#include <soc/gpio_struct.h>
#include <soc/rmt_periph.h>

#if !CONFIG_IDF_TARGET_ESP32
#error "RMT first-symbol handling is only for the classic ESP32"
#endif

// The classic ESP32 linker exposes the RMT hardware RAM as RMTMEM. The
// driver resets the read pointer before encoding, and clears memory when
// it stops a loop. Start the very first loop with that same zero sentinel.
// Only call this after rmtInit, before the channel has started transmitting.
extern "C" volatile uint32_t RMTMEM[];

namespace RmtFirst {
inline bool clear(int pin) {
    if (pin != BenchPins::wheel && pin != BenchPins::crank &&
        pin != BenchPins::intake && pin != BenchPins::exhaust) return false;
    const int signal = GPIO.func_out_sel_cfg[pin].func_sel;
    for (int channel = 0; channel < SOC_RMT_CHANNELS_PER_GROUP; ++channel) {
        if (rmt_periph_signals.groups[0].channels[channel].tx_sig != signal) continue;
        volatile uint32_t &first = RMTMEM[channel * SOC_RMT_MEM_WORDS_PER_CHANNEL];
        first = 0;
        return first == 0;
    }
    return false;
}
}
