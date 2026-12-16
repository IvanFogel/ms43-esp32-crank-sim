# ESP simulator verification

[Pin guide](switch-bench.md) · [Raw GPIO examples](../tests/capture/examples) · [Reproduction steps](../tests/README.md)

## Physical MS43 test

The [earlier crank-only test](signal.md#physical-check) used a classic ESP32-D0WD-V3, one transistor interface and one unloaded MS43. The DME reported 850 and 1,000 RPM, sync state 2 and zero RPM after stopping.

On 16 December 2026 the [wheel-only test](wheel-input.md) used the expanded GPIO27 profile and one FW04 H4SW bench DME (D2EAD922). Its 5 kΩ pull-up gave 9.47 V on pin 27 with the driver disconnected. With neutral frames running at startup the DME decoded release, plus, hold and minus. It previewed and confirmed **1 → 2 → 3 → 1 → 3 → 2 → 1** at 0 RPM. All 896 K-line exchanges in that run passed checksum and command checks. They comprised 893 reads and three status queries. The [six recorded changes](wheel-results.csv) include eight RPM samples per action. No diagnostic slot selection was issued during this test.

The three calibration profiles were identical. This test verified the input, menu and selected slot in RAM. It did not measure different engine outputs or exercise a factory steering wheel.

### Cam input measurements

On 16 December 2026 both [X60003 cam inputs](switch-bench.md#pin-guide) measured 4.93 V with the sensors and simulator outputs disconnected. Each reading used its own sensor return on the 52-pin connector.

| Input | Signal (red) | Return (black) | Unloaded | With 10 kΩ from signal to return |
|---|---|---|---|---|
| Intake | 5 | 18 | 4.93 V | Unmeasured |
| Exhaust | 2 | 15 | 4.93 V | 3.95 V |

On the exhaust input, a simple voltage divider gives an effective pull-up of
`10 kΩ × (4.93 / 3.95 − 1) ≈ 2.48 kΩ`. This predicts about 2 mA when the driver
pulls the signal close to ground. The intake design assumes similar bias. Its
loaded voltage and current are still unknown.

The 10 kΩ resistor across pins 2 and 15 was a temporary meter load. Remove it
with power off. Each [BC337 stage](cam-inputs.svg) keeps its own 10 kΩ resistor
between base and emitter and 2 kΩ in series with the GPIO. Leave the wheel
circuit’s 5 kΩ pull-up off both cam inputs.

The same DME later received each signal separately through one working BC337 stage. The [nine physical test runs](cam-results.md) include crank-only controls, a crossed signal, the corrected intake connection and an exhaust test with intake disconnected. Both cam inputs captured the expected timing individually. The raw exhaust field stayed unchanged at 850 RPM.

## What remains unverified

These are open hardware checks. Keep the new DME leads disconnected until their electrical requirements are established.

- [ ] **Crank.** Measure collector voltage and edge timing on a scope. The original DME readings establish recognition at the two reference speeds.
- [ ] **Cams.** Verify both working stages at once, check fresh raw exhaust updates at 850 RPM and measure collector levels, polarity and phase over a full 720° cycle. Check both sensor faults with both signals active.
- [ ] **Wheel.** Scope the line after the driver, characterize timing margins, and check other firmware variants and hardware. Recheck fault memory after shutdown.
- [ ] **Accelerator.** Measure both divider outputs at rest and pressed, under the intended load. Check contact bounce and pedal plausibility with both tracks active.
- [ ] **Brake.** Resolve the brake-test input voltage for the exact harness. Check the isolated relay contacts and both DME brake states. Verify the complete pedal menu sequence only after those checks.
- [ ] **Combined operation.** Capture wheel, crank and both cams simultaneously after their interface stages. Check that the DME stays synchronized during selection, cancellation and stop.
- [ ] **Optional SPI build.** Verify the real potentiometer, buffer, startup, shutdown and disconnected-SPI behavior on dummy loads.
- [ ] **Other boards.** Validate the crank-only build on ESP32-S3 and ESP32-C3 hardware. Both are compile-only targets so far.

No running engine or road tests were performed. See the [pin guide](switch-bench.md) for individual interface limits.

## Physical ESP32 tests with USB only

A classic ESP32-D0WD revision 1.0 on USB was used with Arduino-ESP32 3.3.8. No other leads were attached. The test application was written and read back with a matching digest. It reported the final pin map through `HELP` and was left idle. The serial port was closed.

| Check | Result |
|---|---|
| Crank and cams | 6 first runs after reset plus 16 alternating runs passed. Each speed had 11 captures. |
| 850 RPM | Largest crank edge deviation 8 µs. Intake led the target by 42–51 µs and exhaust by 22–27 µs. |
| 1,000 RPM | Largest crank edge deviation 4 µs. Intake led by 40–48 µs and exhaust by 18–26 µs. |
| GPIO27 wheel | `NEXT` and `PREV` each captured 10,332 transitions, 574 frames, and finished low. Zero pulses were 168–170 µs, one pulses 334–338 µs. |
| GPIO21 and GPIO22 | `STEP` sampled at 0, 5,300, 5,800, 6,600, 7,200, 7,600 and 8,100 ms. Both outputs ended low. Manual commands and cancellation passed. |
| Combined execution | `NEXT850` and `PREV1000` each completed in about 9.38 s by host timing. Seven early stops and a neutral run also returned idle. |

The onboard captures read the GPIO input register or an interrupt on the output pad. They share the ESP clock. They do not measure analog voltage, transistor delay, relay contacts or the DME side of a cable. Combined-command timing was checked on the board. The detailed shaft and wheel traces were recorded separately and combined in software.

Two issues seen during development were a short cam glitch at a loop boundary and a bad first symbol after reset. The final implementation keeps the RMT end level equal to the cam loop boundary and clears the first symbol on each allocated channel before launch. The 22 captures above use this implementation and the final assignments in [BenchPins.h](../Crank60_2/BenchPins.h).

## What the simulator sends

Each crank revolution is 58 pulses on a 60-position grid. One full cam cycle spans two rounded revolutions. The target rising edges **after inversion** are 244.125° for intake and 100.5° for exhaust from the first falling crank edge after the gap. These are fixed phases derived from the [emulator shaft model](https://github.com/raph559/MS43_EMULATOR/blob/aa4736dbe86b5334662fe4f966905f082df6fb49/src/Ms43Sim.Core/Engine/EngineShaft.cs).

The wheel generator uses 16,320 µs frames, a 336 µs sync low, eight 672 µs bit cells and a 10,608 µs high interval. A data high occupies 168 or 336 µs. After external inversion the base bytes are FE for released, B6 for plus and FC for minus. Bit 0 flips every 60 frames. These are candidate wheel-line inputs, distinct from HRT's decoded button numbers. Compare the [wheel capture reference](https://www.bmw-rudel.de/index.php/bmw-e31/projekte/mfl-einstieg/mfl-modul?catid=12%3Ae31&id=94%3Ae31-mfl-modul-tempomat&view=article) with the [simulator receiver timing](https://github.com/raph559/MS43_EMULATOR/blob/aa4736dbe86b5334662fe4f966905f082df6fb49/src/Ms43Sim.Core/Vehicle/SteeringWheelLine.cs). The simulator's built-in neutral sender uses a different, slower cadence.

## Software-only receiver tests

The [replay harness](../tests/replay/SwitchInputs.cs) drives normal board inputs in [MS43_EMULATOR](https://github.com/raph559/MS43_EMULATOR/tree/aa4736dbe86b5334662fe4f966905f082df6fb49) with a B25 MS43X001 image. It observes decoded state, slot and menu output. It does not write those values. These tests use the stock setup parameters from [HRT Performance R1.2](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/tree/R1.2).

| Image and inputs | Observed behavior |
|---|---|
| HRT Pedal, engine stopped | Replaying the measured `STEP` GPIO timing three times gave 1 → 2 → 3 → 1. A weak tap or 2 s brake hold left the slot unchanged. |
| HRT Live, cruise off | `NEXT` gave 1 → 2 → 3 → 1. `PREV` gave 1 → 3 → 2 → 1. The checks passed with the shaft stopped, at 850 and at 1,000 RPM. |
| Separate combined test images | The earlier bench image decoded the buttons but failed the selection sequence. The later steering-fix Live and Bench images passed the same six changes at all three speeds. The pedal fixture also passed. |
| Shaft replay | The six-turn windows were repeated to let the model settle. Both speeds synchronized, with raw intake 159 and exhaust 121 on the settled samples. RPM returned to zero on stop. Separate synthetic phase offsets changed the expected cam reading. |

In the longer wheel and shaft replay, the model reported 850 RPM and 999–1,000 RPM. A measured 60,008 µs turn corresponds to 999.87 RPM. The test allows one RPM of rounding and independently requires synchronization state 2 throughout the settled checks. Timing variation in the capture does not establish oscillator accuracy.

For the pedal test, the emulator translated the measured GPIO timing into **ideal** 0.714/0.357 V and 2.500/1.250 V levels and the two logical brake inputs. The pedal high byte went from 0x00 to 0x61 and back, crossing the default 0x3C press and 0x10 release thresholds. The test does not model actual contact bounce, divider loading or the brake input circuitry.

The [optional SPI profile](spi-pedal.md) was compiled and tested with a software SPI model. No real potentiometer, op-amp, relay coil or switch contact was measured. ESP32-S3 and ESP32-C3 checks ended after compilation of the crank-only profile.

This package contains no DME software, calibration image, device identity or private serial logs.
