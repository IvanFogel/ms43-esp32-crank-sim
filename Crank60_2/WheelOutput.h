// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "BenchPins.h"
#include <Arduino.h>
#include <driver/rmt_tx.h>
#include "RmtFirst.h"
#include "WheelPattern.h"
#ifdef MS43_PAD_CAPTURE
#include "WheelCapture.h"
#endif

namespace Wheel {
constexpr int pin = BenchPins::wheel;
// One non-looping transfer. Disable the channel before releasing the
// encoder on STOP, even if a long transfer is still in progress.
static rmt_symbol_word_t data[symbols]{};
static rmt_channel_handle_t channel = nullptr;
static rmt_encoder_handle_t encoder = nullptr;
static bool enabled = false, measuring = false;
static uint32_t began = 0;
static Action action = Action::Neutral;
static volatile bool sent = false;

static bool ARDUINO_ISR_ATTR done(rmt_channel_handle_t, const rmt_tx_done_event_data_t *, void *) {
    sent = true;
    return false;
}

inline void quiet() {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
}

inline bool busy() { return enabled; }

inline bool release() {
    bool ok = true;
#ifdef MS43_PAD_CAPTURE
    if (measuring) WheelCapture::stop();
#endif
    measuring = false;
    if (enabled && rmt_disable(channel) != ESP_OK) ok = false;
    if (encoder && rmt_del_encoder(encoder) != ESP_OK) ok = false;
    if (channel && rmt_del_channel(channel) != ESP_OK) ok = false;
    channel = nullptr;
    encoder = nullptr;
    enabled = false;
    quiet();
    return ok;
}

inline bool begin(Action target, bool capture) {
    action = target;
    generate(action, data);
    rmt_tx_channel_config_t c{};
    c.gpio_num = static_cast<gpio_num_t>(pin);
    c.clk_src = RMT_CLK_SRC_DEFAULT;
    c.resolution_hz = 1000000;
    c.mem_block_symbols = 64;
    c.trans_queue_depth = 1;
    c.flags.io_loop_back = capture;
    rmt_copy_encoder_config_t copy{};
    sent = false;
    rmt_tx_event_callbacks_t callbacks{};
    callbacks.on_trans_done = done;
    rmt_transmit_config_t tx{};
    tx.flags.eot_level = 0;
    if (rmt_new_tx_channel(&c, &channel) == ESP_OK &&
        rmt_new_copy_encoder(&copy, &encoder) == ESP_OK &&
        rmt_tx_register_event_callbacks(channel, &callbacks, nullptr) == ESP_OK &&
        rmt_enable(channel) == ESP_OK) {
        enabled = true;
        if (RmtFirst::clear(pin)) {
#ifdef MS43_PAD_CAPTURE
            measuring = capture;
            if (measuring) WheelCapture::start();
#endif
            began = millis();
            if (rmt_transmit(channel, encoder, data, sizeof(data), &tx) == ESP_OK) {
                Serial.println("MFL sequence for 9.37 seconds. Send STOP to end.");
                return true;
            }
        }
    }
    release();
    Serial.println("MFL start failed");
    return false;
}

inline bool finished() {
    if (!busy()) return false;
    if (sent) return true;
    if (uint32_t(millis() - began) < 9700) return false;
    Serial.println("MFL transmission error");
    return true;
}
}
