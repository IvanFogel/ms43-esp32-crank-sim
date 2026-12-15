// Isolated bench, logic output only. Test with a scope first.
// Keep all engine loads disconnected. Never connect an ESP GPIO to a DME pin.
// Both reference speeds start only on a complete serial command while idle.
#include <Arduino.h>
#include <esp32-hal-rmt.h>
#include "ToothPattern.h"

#if CONFIG_IDF_TARGET_ESP32
constexpr int logicPin = 25;
#elif CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32C3
constexpr int logicPin = 4;
#else
#error "Choose the ESP32, ESP32-S3 or ESP32-C3 development module target."
#endif

constexpr uint32_t maxRunMs = 15000;
constexpr char armText[] = "BENCH850";
constexpr char armHigh[] = "BENCH1000";
static rmt_data_t cycleBuffer[CrankBench::teeth] = {};
static char line[20];
static size_t used = 0;
static bool discardLine = false;
static bool active = false;
static uint32_t started = 0;

static void quiet() {
    pinMode(logicPin, OUTPUT);
    digitalWrite(logicPin, LOW);
}

static void stopSignal() {
    const bool stopOk = rmtWriteLooping(logicPin, nullptr, 0);
    const bool offOk = rmtDeinit(logicPin);
    active = false;
    quiet();
    Serial.println(stopOk && offOk ? "Stopped" : "RMT stop error. Disconnect interface and check output.");
}

static void startSignal(bool highSpeed) {
    if (active) return;
    if (highSpeed) CrankBench::makeCycle<1000>(cycleBuffer);
    else CrankBench::makeCycle<850>(cycleBuffer);
    if (!rmtInit(logicPin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, CrankBench::hz)) {
        quiet();
        Serial.println("RMT unavailable");
        return;
    }
    if (!rmtSetEOT(logicPin, LOW) ||
        !rmtWriteLooping(logicPin, cycleBuffer, CrankBench::teeth)) {
        rmtDeinit(logicPin);
        quiet();
        Serial.println("RMT start failed");
        return;
    }
    started = millis();
    active = true;
    Serial.println(highSpeed ? "1000 RPM reference for up to 15 seconds. Send STOP to end."
                             : "850 RPM reference for up to 15 seconds. Send STOP to end.");
}

void setup() {
    quiet();
    Serial.begin(115200);
    Serial.println("Bench reference idle. Send BENCH850 or BENCH1000 and newline to start.");
}

void loop() {
    if (active && uint32_t(millis() - started) >= maxRunMs) stopSignal();
    if (Serial.available() > 0) {
        int c = Serial.read();
        if (c == '\r' || c == '\n') {
            line[used] = 0;
            if (used || discardLine) {
                if (active) stopSignal();
                else if (!discardLine && used == sizeof(armText)-1 && !memcmp(line,armText,used)) startSignal(false);
                else if (!discardLine && used == sizeof(armHigh)-1 && !memcmp(line,armHigh,used)) startSignal(true);
                else Serial.println("Idle");
            }
            used = 0;
            discardLine = false;
        } else if (c >= 32 && c <= 126 && used + 1 < sizeof(line)) {
            line[used++] = char(c);
        } else discardLine = true;
    }
    delay(1);
}
