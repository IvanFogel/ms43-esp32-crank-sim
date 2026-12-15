// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Arduino.h"
#if defined(MS43_EXPERIMENTAL_CAMS) || defined(MS43_SWITCH_BENCH)
#include "soc/gpio_struct.h"
#include "soc/rmt_periph.h"
#endif
constexpr int RMT_TX_MODE = 1, RMT_MEM_NUM_BLOCKS_2 = 2, RMT_MEM_NUM_BLOCKS_1 = 1;
struct rmt_data_t {
    unsigned duration0, level0, duration1, level1;
};
enum class Fail { None, Init, Eot, Start, Stop };
Fail failure = Fail::None;
int failPin = 25;
bool fails(int pin, Fail when) { return pin == failPin && failure == when; }
bool attached = false, looping = false;
int starts = 0;
unsigned cycle_us = 0;
bool rmtInit(int pin, int mode, int mem, int hz) {
#if defined(MS43_EXPERIMENTAL_CAMS) || defined(MS43_SWITCH_BENCH)
    const int channel = (pin == 25 ? 0 : (pin == 26 ? 2 : 3));
    rmt_periph_signals.groups[0].channels[channel].tx_sig = 87 + channel;
    GPIO.func_out_sel_cfg[pin].func_sel = 87 + channel;
    RMTMEM[channel * 64] = 0xFEDCBA98;
#endif
    if (pin == 26 || pin == 23) {
        auto &cam = camPins[pin == 26 ? 0 : 1];
        assert(mode == RMT_TX_MODE && mem == RMT_MEM_NUM_BLOCKS_1 && hz == 1000000 && !cam.attached);
        cam.attached = !fails(pin, Fail::Init);
        return cam.attached;
    }
    assert(pin == 25 && mode == RMT_TX_MODE && mem == RMT_MEM_NUM_BLOCKS_2 && hz == 1000000 &&
           !attached);
    attached = (!fails(pin, Fail::Init));
    return attached;
}
bool rmtSetEOT(int pin, int level) {
    assert(pin == 25 ? attached : camPins[pin == 26 ? 0 : 1].attached);
    // The looping driver appends a zero-duration end symbol at this
    // level. Keep it equal to the last output to avoid a spurious edge.
    assert(level == (pin == 25 ? LOW : HIGH));
    return !fails(pin, Fail::Eot);
}
bool rmtWriteLooping(int pin, rmt_data_t *cycle, size_t count) {
#if defined(MS43_EXPERIMENTAL_CAMS) || defined(MS43_SWITCH_BENCH)
    if (cycle) assert(RMTMEM[(pin == 25 ? 0 : (pin == 26 ? 2 : 3)) * 64] == 0);
#endif
    if (cycle) fakeMicros += startCost;
    if (pin == 26 || pin == 23) {
        auto &cam = camPins[pin == 26 ? 0 : 1];
        assert(cam.attached);
        if (!cycle) {
            assert(cam.running && count == 0);
            cam.running = false;
            return !fails(pin, Fail::Stop);
        }
        assert(!cam.running && count == 4);
        cam.period = 0;
        for (size_t i = 0; i < count; ++i)
            cam.period += cycle[i].duration0 + cycle[i].duration1;
        const unsigned rise = cycle[0].duration0 + cycle[0].duration1;
        assert(rise == (pin == 26 ? (cam.period == 141176 ? 47867u : 40688u)
                                  : (cam.period == 141176 ? 19706u : 16750u)));
        cam.running = !fails(pin, Fail::Start);
        return cam.running;
    }
    assert(attached && pin == 25);
    if (!cycle) {
        assert(looping && !count);
        looping = false;
        return !fails(pin, Fail::Stop);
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
    if (fails(pin, Fail::Start))
        return false;
    ++starts;
    looping = true;
    return true;
}
bool rmtDeinit(int pin) {
    if (pin == 26 || pin == 23) {
        auto &cam = camPins[pin == 26 ? 0 : 1];
        assert(cam.attached);
        cam.running = cam.attached = false;
        return true;
    }
    assert(pin == 25 && attached);
    attached = false;
    looping = false;
    return true;
}
