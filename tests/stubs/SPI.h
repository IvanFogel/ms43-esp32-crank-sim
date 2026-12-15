// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Arduino.h"

constexpr int MSBFIRST = 1, SPI_MODE0 = 0;
struct SPISettings {
    SPISettings(int rate, int order, int mode) {
        assert(rate > 0 && rate <= 1000000 && order == MSBFIRST && mode == SPI_MODE0);
    }
};

enum class SpiFault { None, StuckLow, StuckHigh, BadValue, Reject, IgnoreWrite };
struct FakeSPI {
    bool ready = false, inTransaction = false;
    uint8_t value = 128, opcode = 0;
    unsigned count = 0, reads = 0, writes = 0;
    SpiFault fault = SpiFault::None;
    void begin(int clock, int miso, int mosi, int cs) {
        assert(clock == 18 && miso == 19 && mosi == 13 && cs == -1);
        assert(gpio[33] == LOW && gpio[21] == LOW);
        ready = true;
    }
    void beginTransaction(SPISettings) {
        assert(ready && !inTransaction && gpio[32] == HIGH);
        count = 0;
        inTransaction = true;
    }
    uint8_t transfer(uint8_t byte) {
        assert(inTransaction && gpio[32] == LOW && count < 2);
        if (!count++) {
            assert(byte == 0 || byte == 0x0C);
            opcode = byte;
            if (fault == SpiFault::StuckLow) return 0;
            if (fault == SpiFault::Reject) return 0xFC;
            return 0xFF;
        }
        if (opcode == 0) {
            if (fault != SpiFault::IgnoreWrite) value = byte;
            ++writes;
            return 0xFF;
        }
        ++reads;
        if (fault == SpiFault::StuckLow) return 0;
        if (fault == SpiFault::StuckHigh) return 255;
        if (fault == SpiFault::BadValue) return value ^ 1;
        return value;
    }
    void endTransaction() {
        assert(inTransaction && count == 2 && gpio[32] == HIGH);
        inTransaction = false;
    }
} SPI;
