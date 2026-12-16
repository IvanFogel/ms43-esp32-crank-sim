# Steering wheel on a bench MS43

[Bench guide](switch-bench.md) · [Measured slot changes](wheel-results.csv) · [Physical and software results](verification.md)

On 16 December 2026 an ESP32 simulated the steering-wheel buttons on an isolated 8 KiB MS43. The physical DME ran the M54B25 [FW04 map-switch bench variant](https://github.com/raph559/MS43X001_CUSTOM/pull/2) with `--map-switch live --bench-select`. All six slot changes passed at 0 RPM. The host used K-line to observe the DME. No diagnostic slot selection, calibration edits or flash writes were sent during the test.

The tested image had SHA-256 `d2ead922a89752d3fe7229299b77a4b97b38444fc02c22d6604380fdbcbd8883`. The three profiles had identical calibration values. This test checked the decoded input and the actual slot selection in RAM. Different map values were checked in software.

**Bench only.** Disconnect the engine, actuators, sensors, real steering wheel and vehicle harness. Use a fused, current-limited supply. Power off and unplug USB before changing connections. The transistor circuit shares a reference with the DME and provides no electrical isolation. Never send 12 V to an ESP32 pin.

## What to build

![GPIO27 drives a BC337 base through 2 kΩ. A 10 kΩ resistor links base to emitter. The collector goes to X60004 pin 27. Two parallel 10 kΩ pull-ups link pin 27 to the fused pin 26 ignition feed.](wheel-input.svg)

1. Verify the [BC337-25 pinout for the actual part](https://www.onsemi.com/pdf/datasheet/bc337-fsc-d.pdf). Check the driver with the DME disconnected using the [dummy load test](wiring.md#check-the-driver-without-the-ecu) and substitute GPIO27 for GPIO25. Remove all temporary collector loads and 3.3 V leads afterward.
2. On the [40-pin X60004 connector](https://etk.club/eba_docs/284en.pdf#page=7), pin 27 takes the wheel signal. The [MS43 pin table](https://www.ms4x.net/wiki/Siemens_MS43_Pinout) identifies pin 26 as the ignition feed. Check the molded numbers carefully. The ECU and harness views mirror one another.
3. For this bench only, the pull-up was **5 kΩ total** between the fused ignition feed and the collector. Each of the two 10 kΩ resistors spans the same two points. Never bridge the pins with a plain wire. The 10 kΩ resistor between base and emitter is a third, separate part.
4. Use a verified common signal reference for the ESP ground and emitter. Check the ground difference first, including any path through USB. The specific return used on the bench was not independently measured. Avoid adding jumpers between sensor returns. Keep wheel pull-ups away from the crank and cam lines.

At 11.97 V on the ignition feed, pin 27 measured 0 V unloaded, 7.78 V with a 10 kΩ pull-up and 9.47 V with a 5 kΩ pull-up. A simple divider model gives 18.6–18.9 kΩ of effective pull-down. These are DC readings on one unit. No scope measurement of input thresholds, rise time or noise margin was made.

## Startup matters

The first test started with the DME already powered and the wheel learned. Its capture register returned 35 distinct values during neutral transmission. The received byte alternated between `FE` and `FF` across 53 samples, but the decoded button stayed at 0 and P1567 was present. A learned wheel can time out when its messages stop.

We kept sending neutral frames while the DME was power-cycled. After startup the DME reported 7 for released and the wheel fault records were clear. Start the wheel **before** switching on the DME, keep sending through the test, then turn the DME off before ending the wheel signal. Simply sending another isolated command after a long pause may leave the decoder inactive.

## Repeating the zero-RPM test

Use the [classic ESP32 switch profile](switch-bench.md#build-the-switch-profile). Leave the crank, cam and pedal outputs idle. Use the ESP serial port at 115200 baud with one newline per command. Use a separate diagnostic reader to observe the DME.

1. With the DME off, power the ESP over USB. Check that `HELP` lists GPIO27 for the wheel. Send `WHEEL` for neutral, then power up the DME.
2. Keep the stream going. Our host waited for `Stopped` at the end of each 9.37 s burst and immediately sent the next command. Use `WHEEL` between requests. A command sent during a burst cancels it.
3. Check that cruise is off, the throttle is released, RPM is zero and the overlay is empty. Wait for the DME to report button 7. Drop back to the startup check if the value stays at 0.
4. Send `NEXT` for each forward step and `PREV` for each reverse step. Read the menu, preview and selected slot from the DME separately. The ESP reports transmission completion only.
5. Keep neutral frames running until the DME is off. Send `STOP` to the ESP and confirm it returns to idle. If communication fails, switch off bench power.

## What the DME reported

| Request | Confirmed slots | Decoded button sequence |
|---|---|---|
| Three NEXT commands | 1 → 2 → 3 → 1 | 7, 2, 4, 7, 2, 7, 2, 4, 7 |
| Three PREV commands | 1 → 3 → 2 → 1 | 7, 2, 4, 7, 3, 7, 2, 4, 7 |

The DME reported 7 for released, 2 for plus, 4 for a held plus and 3 for minus. All six previews matched the subsequent selection. The final connected check showed slot 1, closed menu, zero RPM, 1,264 bytes free and no active session. The three wheel fault records were clear while neutral was still running. Fault memory was not read after shutdown. The bench had a crank circuit fitted, but the crank and cam outputs stayed idle for every physical wheel test.
