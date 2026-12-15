// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#define SOC_RMT_MEM_WORDS_PER_CHANNEL 64
#define SOC_RMT_CHANNELS_PER_GROUP 8
struct MockRmt {
    struct Group {
        struct Channel { int tx_sig; } channels[8];
    } groups[1];
} rmt_periph_signals;
extern "C" {
volatile uint32_t RMTMEM[8*64]{};
}
