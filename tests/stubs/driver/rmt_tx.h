// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <esp32-hal-rmt.h>
using rmt_symbol_word_t = rmt_data_t;
using rmt_channel_handle_t = int*;
using rmt_encoder_handle_t = int*;
using gpio_num_t = int;
constexpr int RMT_CLK_SRC_DEFAULT = 0, ESP_OK = 0;
#define ARDUINO_ISR_ATTR
struct rmt_tx_done_event_data_t {};
struct rmt_tx_event_callbacks_t {
    bool (*on_trans_done)(rmt_channel_handle_t, const rmt_tx_done_event_data_t *, void *);
};
struct rmt_tx_channel_config_t {
    int gpio_num, clk_src, resolution_hz, mem_block_symbols, trans_queue_depth;
    struct { unsigned io_loop_back; } flags;
};
struct rmt_transmit_config_t {
    struct { unsigned eot_level; } flags;
};
struct rmt_copy_encoder_config_t {};
namespace mockTx {
    int fail = 0;
    bool allocated = false, encoder = false, enabled = false;
    rmt_tx_event_callbacks_t callback{};
    size_t bytes = 0;
}
int rmt_new_tx_channel(const rmt_tx_channel_config_t *c, rmt_channel_handle_t *ch) {
    assert(!mockTx::allocated && c->gpio_num == 27 && c->resolution_hz == 1000000);
    if (mockTx::fail == 1) return -1;
    const int slot = attached ? 4 : 0;
    rmt_periph_signals.groups[0].channels[slot].tx_sig = 87 + slot;
    GPIO.func_out_sel_cfg[27].func_sel = 87 + slot;
    mockTx::allocated = true;
    *ch = &mockTx::fail;
    return ESP_OK;
}
int rmt_new_copy_encoder(const rmt_copy_encoder_config_t *, rmt_encoder_handle_t *enc) {
    assert(mockTx::allocated && !mockTx::encoder);
    if (mockTx::fail == 2) return -1;
    *enc = &mockTx::fail;
    mockTx::encoder = true;
    return ESP_OK;
}
int rmt_enable(rmt_channel_handle_t ch) {
    assert(ch && mockTx::allocated && !mockTx::enabled);
    if (mockTx::fail == 3) return -1;
    mockTx::enabled = true;
    return ESP_OK;
}
int rmt_transmit(rmt_channel_handle_t ch, rmt_encoder_handle_t enc, const void *buf, size_t n,
                 const rmt_transmit_config_t *conf) {
    assert(ch && enc && mockTx::enabled && buf && !conf->flags.eot_level);
    if (mockTx::fail == 4) return -1;
    assert(mockTx::callback.on_trans_done);
    mockTx::bytes = n;
    return ESP_OK;
}
int rmt_tx_register_event_callbacks(rmt_channel_handle_t ch, const rmt_tx_event_callbacks_t *cb, void *) {
    assert(ch && mockTx::allocated && !mockTx::enabled);
    if (mockTx::fail == 5) return -1;
    mockTx::callback = *cb;
    return ESP_OK;
}
int rmt_disable(rmt_channel_handle_t ch) {
    assert(ch && mockTx::enabled);
    mockTx::enabled = false;
    return ESP_OK;
}
int rmt_del_encoder(rmt_encoder_handle_t enc) {
    assert(enc && mockTx::encoder && !mockTx::enabled);
    mockTx::encoder = false;
    return ESP_OK;
}
int rmt_del_channel(rmt_channel_handle_t ch) {
    assert(ch && mockTx::allocated && !mockTx::enabled);
    mockTx::allocated = false;
    return ESP_OK;
}
