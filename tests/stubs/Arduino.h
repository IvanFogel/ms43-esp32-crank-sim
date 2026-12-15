// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cassert>
#include <cstdint>
#include <cstring>
#include <deque>
#include <string>
#include <vector>
#define CONFIG_IDF_TARGET_ESP32 1
constexpr int OUTPUT = 1, LOW = 0;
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
void pinMode(int pin, int mode) {
    assert(pin == 25 && mode == OUTPUT);
}
void digitalWrite(int pin, int level) {
    assert(pin == 25 && level == LOW);
    output_level = level;
}
