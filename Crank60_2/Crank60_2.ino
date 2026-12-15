// Isolated bench, logic output only. Test with a scope first.
// Keep all engine loads disconnected. Never connect an ESP GPIO to a DME pin.
// Both reference speeds start only on a complete serial command while idle.
#include "BenchPins.h"
#include <Arduino.h>
#include <esp32-hal-rmt.h>
#include "ToothPattern.h"
#ifdef MS43_SWITCH_BENCH
#include "SwitchBench.h"
#include "WheelOutput.h"
#endif
#ifdef MS43_EXPERIMENTAL_PEDALS
#include "PedalOutput.h"
#endif
#ifdef MS43_EXPERIMENTAL_CAMS
#include "CamOutput.h"
#endif
#ifdef MS43_PAD_CAPTURE
#include "PadCapture.h"
#endif

#if CONFIG_IDF_TARGET_ESP32
constexpr int logicPin = BenchPins::crank;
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
#ifdef MS43_EXPERIMENTAL_CAMS
    CamBench::quiet();
#endif
}

static void stopSignal() {
#ifdef MS43_PAD_CAPTURE
    PadCapture::collecting = false;
#endif
    const bool stopOk = rmtWriteLooping(logicPin, nullptr, 0);
    bool offOk = rmtDeinit(logicPin);
#ifdef MS43_EXPERIMENTAL_CAMS
    if (!CamBench::stop()) offOk = false;
#endif
    active = false;
    quiet();
    Serial.println(stopOk && offOk ? "Stopped" : "RMT stop error. Disconnect interface and check output.");
}

static void startSignal(bool highSpeed, bool cams) {
    if (active) return;
    if (highSpeed) CrankBench::makeCycle<1000>(cycleBuffer);
    else CrankBench::makeCycle<850>(cycleBuffer);
    if (!rmtInit(logicPin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, CrankBench::hz)) {
        quiet();
        Serial.println("RMT unavailable");
        return;
    }
    bool ok = rmtSetEOT(logicPin, LOW);
#ifdef MS43_EXPERIMENTAL_CAMS
    if (ok) ok = RmtFirst::clear(logicPin);
    if (ok && cams) ok = CamBench::prepare(highSpeed) && CamBench::start(logicPin, cycleBuffer);
#endif
    if (ok && !cams) ok = rmtWriteLooping(logicPin, cycleBuffer, CrankBench::teeth);
    if (!ok) {
        rmtDeinit(logicPin);
#ifdef MS43_EXPERIMENTAL_CAMS
        CamBench::stop();
#endif
        quiet();
        Serial.println("RMT start failed");
        return;
    }
    started = millis();
    active = true;
    if (cams) Serial.println("Experimental fixed cams enabled");
    Serial.println(highSpeed ? "1000 RPM reference for up to 15 seconds. Send STOP to end."
                             : "850 RPM reference for up to 15 seconds. Send STOP to end.");
}

#ifdef MS43_PAD_CAPTURE
static void captureSignal(bool fast) {
    startSignal(fast, true);
    if (active && !PadCapture::begin(fast)) {
        stopSignal();
        Serial.println("Pad readback unavailable");
    }
}
#endif

static bool busy() {
#ifdef MS43_SWITCH_BENCH
    if (SwitchBench::busy() || Wheel::busy()) return true;
#endif
#ifdef MS43_EXPERIMENTAL_PEDALS
    if (PedalBench::busy()) return true;
#endif
    return active;
}

static void stopAll() {
#ifdef MS43_SWITCH_BENCH
    if (SwitchBench::busy()) SwitchBench::stop();
    if (Wheel::busy()) {
        if (!Wheel::release()) Serial.println("MFL stop error. Disconnect interface.");
        else if (!active) Serial.println("Stopped");
    }
#endif
#ifdef MS43_EXPERIMENTAL_PEDALS
    if (PedalBench::busy()) {
        if (active) PedalBench::release();
        else PedalBench::stop();
    }
#endif
    if (active) stopSignal();
}

#if defined(MS43_EXPERIMENTAL_PEDALS) && defined(MS43_EXPERIMENTAL_CAMS)
static void startCycle(bool fast) {
    if (!PedalBench::probe()) return;
    startSignal(fast, true);
    if (active) PedalBench::begin(PedalBench::Mode::Cycle, 0);
}
#endif

#ifdef MS43_SWITCH_BENCH
static bool wheelCommand(const char *text) {
    auto action = Wheel::Action::Neutral;
    bool rpm = false, fast = false, capture = false;
    if (!strcmp(text, "NEXT")) action = Wheel::Action::Next;
    else if (!strcmp(text, "PREV")) action = Wheel::Action::Prev;
#ifdef MS43_PAD_CAPTURE
    else if (!strcmp(text, "READNEXT") || !strcmp(text, "READPREV")) {
        capture = true;
        action = text[4] == 'N' ? Wheel::Action::Next : Wheel::Action::Prev;
    }
#endif
#ifdef MS43_EXPERIMENTAL_CAMS
    else if (!strcmp(text, "NEXT850") || !strcmp(text, "NEXT1000") ||
             !strcmp(text, "PREV850") || !strcmp(text, "PREV1000")) {
        rpm = true;
        fast = text[4] == '1';
        action = text[0] == 'N' ? Wheel::Action::Next : Wheel::Action::Prev;
    }
#endif
    else if (strcmp(text, "WHEEL")) return false;
    if (rpm) {
        startSignal(fast, true);
        if (!active) return true;
    }
    if (!Wheel::begin(action, capture) && active) stopSignal();
    return true;
}
#endif

static void help() {
    Serial.println("Send one uppercase command and newline. STOP cancels any test.");
    Serial.println("BENCH850 BENCH1000  crank only, 15 seconds");
#ifdef MS43_EXPERIMENTAL_CAMS
    Serial.println("GPIO25 crank X60003/8 | GPIO26 intake X60003/5 | GPIO23 exhaust X60003/2");
    Serial.println("CAM850 CAM1000  crank and two fixed cams, 15 seconds");
#endif
#ifdef MS43_PAD_CAPTURE
    Serial.println("CAPTURE850 CAPTURE1000  USB-only pin capture");
#endif
#ifdef MS43_SWITCH_BENCH
    Serial.println("GPIO27 MFL X60004/27 | GPIO22 gas relay | GPIO21 brake relay");
    Serial.println("Use interface stages. Never connect GPIO directly to the DME.");
    Serial.println("WHEEL  neutral    NEXT PREV  wheel sequences, 9.37 seconds");
#ifdef MS43_EXPERIMENTAL_CAMS
    Serial.println("NEXT850 PREV850 NEXT1000 PREV1000  wheel plus crank and fixed cams");
#endif
#ifdef MS43_PAD_CAPTURE
    Serial.println("READNEXT READPREV  USB-only wheel pin capture");
#endif
    Serial.println("STEP  stationary brake, pedal tap and confirmation, 8.1 seconds");
    Serial.println("BRAKE  5.5 seconds    TAP  0.8 seconds    CONFIRM  0.4 seconds");
#endif
#ifdef MS43_EXPERIMENTAL_PEDALS
    Serial.println("POTTEST  check the digital pot while held at the idle reference");
    Serial.println("GAS25 GAS50 GAS75  stationary sweep, nominal B25 target, 4 seconds");
    Serial.println("BRAKE  5.5 seconds    STEP  stationary pedal sequence, 9.7 seconds");
#ifdef MS43_EXPERIMENTAL_CAMS
    Serial.println("CYCLE850 CYCLE1000  crank, cams, GAS25 and a brake pulse, 9.5 seconds");
#endif
#endif
}

static void command() {
    if (busy()) { stopAll(); return; }
    if (!discardLine) {
        if (!strcmp(line, "HELP")) { help(); return; }
        if (!strcmp(line, armText)) { startSignal(false, false); return; }
        if (!strcmp(line, armHigh)) { startSignal(true, false); return; }
#ifdef MS43_EXPERIMENTAL_CAMS
        if (!strcmp(line, "CAM850")) { startSignal(false, true); return; }
        if (!strcmp(line, "CAM1000")) { startSignal(true, true); return; }
#ifdef MS43_EXPERIMENTAL_PEDALS
        if (!strcmp(line, "CYCLE850")) { startCycle(false); return; }
        if (!strcmp(line, "CYCLE1000")) { startCycle(true); return; }
#endif
#endif
#ifdef MS43_PAD_CAPTURE
        if (!strcmp(line, "CAPTURE850")) { captureSignal(false); return; }
        if (!strcmp(line, "CAPTURE1000")) { captureSignal(true); return; }
#endif
#ifdef MS43_SWITCH_BENCH
        if (SwitchBench::command(line) || wheelCommand(line)) return;
#endif
#ifdef MS43_EXPERIMENTAL_PEDALS
        if (PedalBench::command(line)) return;
#endif
    }
    Serial.println("Idle");
}

void setup() {
    quiet();
#ifdef MS43_SWITCH_BENCH
    SwitchBench::setupPins();
    Wheel::quiet();
#endif
#ifdef MS43_EXPERIMENTAL_PEDALS
    PedalBench::setupPins();
#endif
    Serial.begin(115200);
#ifdef MS43_PAD_CAPTURE
    Serial.println("MS43 bench pad capture v5");
#endif
    Serial.println("Bench reference idle. Send HELP and newline for commands.");
}

void loop() {
#ifdef MS43_PAD_CAPTURE
    if (PadCapture::collecting) {
        if (PadCapture::finished()) {
            stopSignal();
            if (used) discardLine = true;
            PadCapture::report();
            return;
        }
        if (!Serial.available()) return;
    }
#endif
    const bool wasBusy = busy();
    if (active && uint32_t(millis() - started) >= maxRunMs) stopAll();
#ifdef MS43_SWITCH_BENCH
    SwitchBench::tick(millis());
    if (Wheel::finished()) {
#ifdef MS43_PAD_CAPTURE
        const bool dump = Wheel::measuring;
#endif
        stopAll();
#ifdef MS43_PAD_CAPTURE
        if (dump) {
            WheelCapture::report(Wheel::action);
            // Do not execute anything queued during the long USB transfer.
            Serial.flush();
            while (Serial.available()) Serial.read();
            used = 0;
            discardLine = false;
            return;
        }
#endif
    }
#endif
#ifdef MS43_EXPERIMENTAL_PEDALS
    const bool cycling = PedalBench::mode == PedalBench::Mode::Cycle;
    PedalBench::tick(millis());
    if (cycling && !PedalBench::busy() && active) stopSignal();
#endif
    // A line started during a test can cancel it but cannot arm another test,
    // even if the automatic stop occurs before its terminating newline.
    if (wasBusy && !busy() && used) discardLine = true;
    if (Serial.available() > 0) {
        int c = Serial.read();
        if (c == '\r' || c == '\n') {
            line[used] = 0;
            if (used || discardLine) command();
            used = 0;
            discardLine = false;
        } else if (c >= 32 && c <= 126 && used + 1 < sizeof(line)) {
            if (wasBusy) discardLine = true;
            line[used++] = char(c);
        } else discardLine = true;
    }
#ifdef MS43_PAD_CAPTURE
    if (PadCapture::collecting) return;
#endif
    delay(1);
}
