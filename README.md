# MS43 ESP32 bench simulator

Simulate a 60−2 crankshaft, both camshafts and steering-wheel buttons on a standalone Siemens MS43. The classic ESP32 supports **850 and 1,000 RPM**. The default sketch generates crank only. The switch profile adds the fixed cams and [HRT Live](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/tree/R1.2) controls.

[**Printable bench guide**](docs/switch-bench.pdf) · [Wiring](docs/wiring.md) · [Wheel startup](docs/wheel-input.md#startup-matters) · [Test results](docs/verification.md)

> [!WARNING]
> Use only an isolated, fused, current-limited bench. Disconnect the engine, all loads, actuators, sensors and the vehicle harness. Switch off DME power and unplug USB before wiring. Never connect GPIO directly to the MS43.

## Connections

| Signal | Classic ESP32 | MS43 input |
|---|---|---|
| Crank | GPIO25 | X60003 pin 8 |
| Intake cam | GPIO26 | X60003 pin 5 |
| Exhaust cam | GPIO23 | X60003 pin 2 |
| Steering wheel | GPIO27 | **X60004 pin 27** |

Each signal uses one BC337-25, **2 kΩ total** from GPIO to base and **10 kΩ** from base to emitter. The bench used two 1 kΩ resistors in series because those were on hand. One 2 kΩ resistor works too. The common return is X60003 pin 21.

**Wheel only** — add a 5 kΩ pull-up between X60004 pins 26 and 27. X60003 pin 27 is oil temperature. [Shaft circuits](docs/shaft-bench.svg) · [Connector map](docs/shaft-pins.svg) · [Wheel circuit](docs/wheel-input.svg)

## Quick start

1. With only USB connected, open [Crank60_2.ino](Crank60_2/Crank60_2.ino) in Arduino IDE with its headers. Select **ESP32 Dev Module** and Arduino-ESP32 **3.3.8**.
2. Keep the default for crank only, or [enable the switch profile](docs/switch-bench.md#build-the-switch-profile) for cams and wheel controls. Upload to the ESP serial port.
3. At **115200 baud**, use uppercase commands with a newline. Send `HELP` to check the build and `STOP` to confirm `Idle`.
4. Power down, fit the [interface circuits](docs/wiring.md) and reconnect USB. For wheel tests, [start neutral frames before switching on the DME](docs/wheel-input.md#startup-matters).
5. Verify the selected slot and RPM using a separate diagnostic reader. Wait for `Stopped` between commands. Remove bench power if control is lost.

| Command | Output |
|---|---|
| `BENCH850`, `BENCH1000` | Crank for up to 15 s |
| `CAM850`, `CAM1000` | Crank and both fixed cams for up to 15 s |
| `WHEEL` | Neutral wheel frames for 9.37 s |
| `NEXT`, `PREV` | Forward or reverse map selection at 0 RPM |
| `NEXT850`, `PREV850`, `NEXT1000`, `PREV1000` | Map selection with crank and both cams |
| `STOP` | Cancel an active burst. Repeat after `Stopped` to confirm `Idle` |

## Verification

| Feature | Evidence |
|---|---|
| Crank and both cams | **Physical MS43** at 850 and 1,000 RPM. [Timing measurements](docs/cam-results.md) |
| Wheel selection | **Physical MS43** at 0, 850 and 1,000 RPM. All 18 previews and selections matched. [Results](docs/wheel-input.md#commands-and-results) |
| Early stop | **Physical MS43** after a restart. Both [cancellations](docs/wheel-stop.csv) returned to 0 RPM in slot 1 |
| Accelerator and brake | ESP GPIO timing and [software replay](docs/switch-bench.md#two-position-gas-and-brake). Relay and DME circuits unverified |
| [SPI pedal sweeps](docs/spi-pedal.md) | Software model only |
| ESP32-S3 and ESP32-C3 | Compile only, crank on GPIO4 |

The physical tests used one unloaded M54B25 MS43 with identical calibration profiles. No engine or road testing. [Verification details](docs/verification.md) · [Offline tests](tests/README.md) · [GPL-3.0-only](LICENSE)
