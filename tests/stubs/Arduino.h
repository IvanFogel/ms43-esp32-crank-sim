// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cassert>
#include <cstdint>
#include <cstring>
#include <deque>
#include <string>
#include <vector>
#define CONFIG_IDF_TARGET_ESP32 1
constexpr int OUTPUT = 1, LOW = 0, HIGH = 1;
struct Port {
    std::deque<int> rx;
    std::vector<std::string> tx;
    int available() { return rx.size(); }
    int read() {
        auto c = rx.front();
        rx.pop_front();
        return c;
    }
    void begin(int rate) { assert(rate == 115200); }
    void println(const char *x) { tx.emplace_back(x); }
} Serial;
uint32_t nowms = 0;
uint32_t millis() {
    return nowms;
}
void delay(unsigned wait) {
    nowms += wait;
}
int output_level = -1;
struct Output {
    bool attached = false, running = false;
    int output = -1;
    unsigned period = 0;
} camPins[2];
uint32_t fakeMicros = 0, startCost = 4;
uint32_t micros() { return fakeMicros; }
int gpio[40]{};
bool isOutput[40]{};
void pinMode(int pin, int mode) {
#ifdef MS43_SWITCH_BENCH
    if (pin == 21 || pin == 22 || pin == 27) {
        assert(mode == OUTPUT);
        isOutput[pin] = true;
        return;
    }
#endif
#ifdef MS43_EXPERIMENTAL_PEDALS
    if (pin == 32 || pin == 33 || pin == 21) {
        assert(mode == OUTPUT);
        isOutput[pin] = true;
        return;
    }
#endif
    assert((pin == 25 || pin == 26 || pin == 23) && mode == OUTPUT);
}
void digitalWrite(int pin, int level) {
#ifdef MS43_SWITCH_BENCH
    if (pin == 21 || pin == 22 || pin == 27) {
        assert(isOutput[pin] && (level == LOW || level == HIGH));
        gpio[pin] = level;
        assert(!(gpio[21] && gpio[22]));
        return;
    }
#endif
#ifdef MS43_EXPERIMENTAL_PEDALS
    if (pin == 32 || pin == 33 || pin == 21) {
        assert(isOutput[pin] && (level == LOW || level == HIGH));
        gpio[pin] = level;
        assert(!(gpio[21] && gpio[33]));
        return;
    }
#endif
    assert((pin == 25 || pin == 26 || pin == 23) && level == LOW);
    if (pin != 25) {
        camPins[pin == 26 ? 0 : 1].output = level;
        return;
    }
    output_level = level;
}
