# Verification

[Bench guide](switch-bench.md) · [Cam timing](cam-results.md) · [Wheel selection](wheel-input.md) · [Reproduce the software checks](../tests/README.md)

## Physical MS43

16 December 2026 · classic ESP32 · unloaded 8 KiB Siemens MS43 · M54B25 FW04 H4SW. The three profiles had identical calibration values. Each wheel test used the physical X60004 pin 27 input with independent K-line readback.

| Check | Result | Record |
|---|---|---|
| Crank only | 850 and 1,000 RPM, sync state 2, manual and automatic stop | [Timing](signal.md#physical-check) |
| Crank with both cams | 850 → 1,000 → 850 RPM, 92 windows with both cam captures changing, no shaft sensor faults | [CSV](cam-timing.csv) |
| Wheel at zero RPM | 6 of 6 previews and slots matched at 0 RPM | [CSV](wheel-results.csv) |
| Wheel with crank and both cams | 12 of 12 previews and slots matched. All 72 running samples matched the requested RPM and sync state 2 | [CSV](wheel-combined.csv) |
| Restart and early stop | After a power cycle, both commands stopped before the first button press. Each returned to 0 RPM in slot 1 with no active crank, cam or wheel faults | [CSV](wheel-stop.csv) |

At **each speed**, forward selection followed **1 → 2 → 3 → 1** and reverse followed **1 → 3 → 2 → 1**. Each combined action ended at zero RPM. The final state was slot 1, menu closed and 1,264 overlay bytes free. The 2,339 diagnostic replies for these 12 actions and their neutral checks passed length and checksum validation. No diagnostic slot selection or calibration writes were used.

The DME reported −48 °C for coolant and intake air with sensors disconnected. For a live raw exhaust reading use 1,000 RPM. At 850 RPM the capture register updated while the raw angle retained its previous value. [Physical timing and software comparison](cam-results.md)

Test image SHA-256 `d2ead922a89752d3fe7229299b77a4b97b38444fc02c22d6604380fdbcbd8883`.

### Cam input measurements

DC readings with the input stages disconnected. Values are specific to this DME. Remove temporary test loads before wiring.

| Input | Signal / meter reference | Open | With 10 kΩ to reference |
|---|---|---:|---:|
| Crank | X60003 8 / 21 | 4.94 V | 3.95 V |
| Intake | X60003 5 / 18 | 4.93 V | Unmeasured |
| Exhaust | X60003 2 / 15 | 4.93 V | 3.95 V |

With the driver disconnected, the [wheel input](wheel-input.md) measured 9.47 V with the 5 kΩ pull-up to the 11.97 V ignition feed. [Cam test points](cam-inputs.svg)

## ESP32 GPIO checks

- 22 crank and cam captures, 11 at each speed. Maximum measured crank timing error was 8 µs at 850 RPM and 4 µs at 1,000 RPM.
- Each `NEXT` and `PREV` trace contained 574 frames and 10,332 transitions. [MFL reference](https://www.bmw-rudel.de/index.php/bmw-e31/projekte/mfl-einstieg/mfl-modul?catid=12%3Ae31&id=94%3Ae31-mfl-modul-tempomat&view=article)
- `STEP` on GPIO21 and GPIO22 finished with both pins low in 8.1 seconds. [Sample traces](../tests/capture/examples)

## Software only

The [replay tests](../tests/replay) use [MS43_EMULATOR](https://github.com/raph559/MS43_EMULATOR/tree/aa4736dbe86b5334662fe4f966905f082df6fb49) and the [HRT R1.2](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/tree/R1.2) defaults.

| Mode | Coverage |
|---|---|
| HRT Pedal | Three selections plus weak-tap and short-brake controls using simulated pedal tracks |
| SPI pedal | Digital pot readback, sweeps, brake sequence and crank/cam cycles at both speeds with ideal loads |
| Temperature | Six modeled sensor conditions, three stages each, including a temporary exhaust phase shift. [CSV](temperature-replay.csv) |
| ESP32-S3 and ESP32-C3 | Crank-only builds, GPIO4, compile only |

## What remains unverified

- Relay contacts, loaded accelerator tracks, brake input voltages and physical pedal switching.
- Real SPI potentiometer, analog outputs, buffer and shutdown behavior.
- Oscilloscope measurements of voltage, polarity, edge timing and full 720° phase at the DME.
- Other hardware and firmware combinations, distinct calibration effects, VANOS motion and running engines.
