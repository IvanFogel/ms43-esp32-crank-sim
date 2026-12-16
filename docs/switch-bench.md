# ESP32 bench guide

[Printable guide](switch-bench.pdf) · [Wiring](wiring.md) · [Wheel startup](wheel-input.md#startup-matters) · [Verification](verification.md)

> [!WARNING]
> Use only a standalone MS43 on a fused, current-limited supply. Disconnect the engine, loads, actuators, sensors and vehicle harness. Power off the DME and unplug USB before wiring. Never connect an ESP GPIO directly to the DME.

## Pin guide

| Signal | Classic ESP32 | MS43 connection |
|---|---|---|
| Crank | GPIO25 | X60003 pin 8 |
| Intake cam | GPIO26 | X60003 pin 5 |
| Exhaust cam | GPIO23 | X60003 pin 2 |
| Steering wheel | GPIO27 | **X60004 pin 27** |
| Common return | ESP GND | X60003 pin 21 |

Use **one BC337-25 per signal**, 2 kΩ from GPIO to base and 10 kΩ from base to emitter. Connect each collector to its listed input. Use a verified common ground for the emitters. X60003 pins 15 and 18 are meter references only on this bench.

**Wheel only.** Fit a 5 kΩ pull-up between X60004 pins 26 and 27. Two 10 kΩ resistors in parallel give 5 kΩ. X60003 pin 27 is oil temperature. [Connector drawing](shaft-pins.svg) · [Shaft circuits](shaft-bench.svg) · [Wheel circuit](wheel-input.svg) · [MS43 pin table](https://www.ms4x.net/wiki/Siemens_MS43_Pinout)

## Build the switch profile

Use **ESP32 Dev Module** with Arduino-ESP32 **3.3.8**. Build from the project root.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 \
  --build-property 'compiler.cpp.extra_flags=-DMS43_EXPERIMENTAL_CAMS -DMS43_SWITCH_BENCH' \
  Crank60_2
```

In Arduino IDE, put these lines before the includes in [Crank60_2.ino](../Crank60_2/Crank60_2.ino).

```cpp
#define MS43_EXPERIMENTAL_CAMS
#define MS43_SWITCH_BENCH
```

Upload with only ESP USB connected. Use the ESP serial port at **115200 baud**, one uppercase command per line. Check `HELP` for the expected GPIOs, then `STOP` for `Idle`. The unmodified default is crank-only. The [capture build](../tests/README.md#usb-only-captures) and [SPI pedal build](spi-pedal.md) are separate options.

## Commands

| Command | Output | Duration |
|---|---|---:|
| `BENCH850`, `BENCH1000` | Crank only | ≤ 15 s |
| `CAM850`, `CAM1000` | Crank and fixed intake and exhaust cams | ≤ 15 s |
| `WHEEL` | Neutral MFL frames | 9.37 s |
| `NEXT`, `PREV` | Forward or reverse at zero RPM | 9.37 s |
| `NEXT850`, `PREV850`, `NEXT1000`, `PREV1000` | Wheel, crank and both cams | 9.37 s |
| `HELP`, `STOP` | List commands or cancel | Immediate |

For a wheel test, [start neutral frames before DME power-up](wheel-input.md#startup-matters). Wait for `Stopped` before sending another command. Any nonempty line during a test cancels it. Once stopped, send `STOP` again to confirm `Idle`. Check RPM and selection independently over K-line. Remove bench power if control is lost.

## Two-position gas and brake

**Software model and ESP GPIO timing only.** The relay circuit and DME input levels need hardware verification. Keep the pedal and brake contacts disconnected from the DME. [Relay diagram](pedal-brake.svg) · [HRT Pedal sequence](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/blob/R1.2/build_ms43x.py#L268-L322)

| Switch command | GPIO | Timing |
|---|---|---|
| `STEP` | 21 and 22 | 5.3 s brake, 0.5 s release, 0.8 s accelerator, 0.6 s release, 0.4 s brake, 0.5 s release |
| `BRAKE`, `CONFIRM` | 21 | 5.5 s or 0.4 s |
| `TAP` | 22 | 0.8 s |

### Accelerator

Use two linked, electrically separate normally open contacts. Place one across each 10 kΩ resistor. Keep the track references and returns separate. The voltages are unloaded predictions for a 5 V test supply.

| Track | X60004 supply / signal / return | Upper / lower resistance | Released / pressed |
|---|---|---|---|
| PWG1 | 9 / 8 / 7 | (10 + 2) kΩ / 2 kΩ | 0.714 / 2.500 V |
| PWG2 | 14 / 13 / 12 | (10 + 3) kΩ / 1 kΩ | 0.357 / 1.250 V |

### Relay option

For the [Omron G6K-2P-Y DC5](https://datasheet.lcsc.com/datasheet/pdf/61fb53c6234ed00aa64248b2c58b602c.pdf?productCode=C1525307#page=6), use separate drivers and local 5 V coil power. Never supply a relay coil from GPIO or a DME sensor rail.

- Each BC337-25 uses **1 kΩ** from GPIO to base and 10 kΩ from base to emitter. Emitter to local ground, collector to coil pin 8, +5 V to pin 1. Flyback diode across the coil, stripe to pin 1.
- K1 on GPIO22 uses contacts 3–4 and 6–5 across the two accelerator resistors.
- K2 on GPIO21 uses 3–2 normally closed for BLS and 6–5 normally open for the brake test.

X60004 pins 24 and 28 require harness-specific voltage checks. Do not join the inputs or apply an assumed supply. Verify contact continuity only with power removed.
