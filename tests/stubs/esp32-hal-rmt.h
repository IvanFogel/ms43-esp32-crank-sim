// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Arduino.h"
constexpr int RMT_TX_MODE = 1, RMT_MEM_NUM_BLOCKS_2 = 2;
struct rmt_data_t {
    unsigned duration0, level0, duration1, level1;
};
enum class Fail { None, Init, Eot, Start, Stop };
Fail failure = Fail::None;
bool attached = false, looping = false;
int starts = 0;
unsigned cycle_us = 0;
bool rmtInit(int pin, int mode, int mem, int hz) {
    assert(pin == 25 && mode == RMT_TX_MODE && mem == RMT_MEM_NUM_BLOCKS_2 && hz == 1000000 &&
           !attached);
    attached = (failure != Fail::Init);
    return attached;
}
bool rmtSetEOT(int pin, int level) {
    assert(attached && pin == 25 && !level);
    return failure != Fail::Eot;
}
bool rmtWriteLooping(int pin, rmt_data_t *cycle, size_t count) {
    assert(attached && pin == 25);
    if (!cycle) {
        assert(looping && !count);
        looping = false;
        return failure != Fail::Stop;
    }
    assert(count == 58 && !looping);
    unsigned total = 0;
    for (unsigned i = 0; i < 58; ++i) {
        auto v = cycle[i];
        assert(v.level0 == 1 && v.level1 == 0);
        total += v.duration0 + v.duration1;
    }
    assert(total == 70588 || total == 60000);
    cycle_us = total;
    if (failure == Fail::Start)
        return false;
    ++starts;
    looping = true;
    return true;
}
bool rmtDeinit(int pin) {
    assert(pin == 25 && attached);
    attached = false;
    looping = false;
    return true;
}
