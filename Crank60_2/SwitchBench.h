// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "BenchPins.h"
#include <Arduino.h>
#ifdef MS43_PAD_CAPTURE
#include <driver/gpio.h>
#endif

#if !CONFIG_IDF_TARGET_ESP32 || defined(MS43_EXPERIMENTAL_PEDALS)
#error "Use the switch profile alone on a classic ESP32. The SPI pedal profile shares GPIO21."
#endif

// Two independent active-high relay drivers. GPIOs never go to the ECU.
// No command latches an output. STOP releases both, including between pulses.
namespace SwitchBench {
constexpr int brakePin = BenchPins::brake, gasPin = BenchPins::gas;
enum class Mode { Idle, Brake, Tap, Confirm, Step };
enum class State { Off, Brake, Gas, End };

constexpr State sample(Mode m, uint32_t t) {
    switch (m) {
    case Mode::Brake: return t < 5500 ? State::Brake : State::End;
    case Mode::Tap: return t < 800 ? State::Gas : State::End;
    case Mode::Confirm: return t < 400 ? State::Brake : State::End;
    case Mode::Step:
        if (t < 5300) return State::Brake;
        if (t < 5800) return State::Off;
        if (t < 6600) return State::Gas;
        if (t < 7200) return State::Off;
        if (t < 7600) return State::Brake;
        return t < 8100 ? State::Off : State::End;
    default: return State::End;
    }
}

static Mode mode = Mode::Idle;
static State state = State::Off;
static uint32_t start = 0, last = 0;
static bool ready = true;

inline bool busy() { return mode != Mode::Idle; }

inline void release() {
    digitalWrite(brakePin, LOW);
    digitalWrite(gasPin, LOW);
    state = State::Off;
}

inline void setupPins() {
    pinMode(brakePin, OUTPUT);
    pinMode(gasPin, OUTPUT);
    release();
#ifdef MS43_PAD_CAPTURE
    ready = gpio_input_enable(static_cast<gpio_num_t>(brakePin)) == ESP_OK &&
            gpio_input_enable(static_cast<gpio_num_t>(gasPin)) == ESP_OK;
#endif
}

inline void record() {
#ifdef MS43_PAD_CAPTURE
    delayMicroseconds(2);
    const int gas = gpio_get_level(static_cast<gpio_num_t>(gasPin));
    const int brake = gpio_get_level(static_cast<gpio_num_t>(brakePin));
    if (gas != int(state == State::Gas) || brake != int(state == State::Brake)) {
        release();
        mode = Mode::Idle;
        ready = false;
        Serial.println("Pin readback failed. Disconnect drivers and reset.");
        return;
    }
    Serial.printf("SW %u %d %d\n", unsigned(millis() - start), gas, brake);
#endif
}

inline void stop() {
    release();
    mode = Mode::Idle;
    record();
    Serial.println("Stopped");
}

inline void tick(uint32_t now) {
    if (!busy()) return;
    if (uint32_t(now - last) > 100) {
        stop();
        Serial.println("Timing overrun");
        return;
    }
    last = now;
    const auto next = sample(mode, now - start);
    if (next == State::End) { stop(); return; }
    if (next == state) return;
    release();
    if (next == State::Brake) digitalWrite(brakePin, HIGH);
    if (next == State::Gas) digitalWrite(gasPin, HIGH);
    state = next;
    record();
}

inline bool command(const char *text) {
    if (!strcmp(text, "BRAKE")) mode = Mode::Brake;
    else if (!strcmp(text, "TAP")) mode = Mode::Tap;
    else if (!strcmp(text, "CONFIRM")) mode = Mode::Confirm;
    else if (!strcmp(text, "STEP")) mode = Mode::Step;
    else return false;
    if (!ready) {
        mode = Mode::Idle;
        Serial.println("Switch pin readback unavailable");
        return true;
    }
    start = last = millis();
    tick(start);
    if (busy()) Serial.println("Stationary switch test. Send STOP to cancel.");
    return true;
}
}
