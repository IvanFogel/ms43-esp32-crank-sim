# MS43 ESP32 bench simulator

A USB-powered ESP32 generates a 60−2 crankshaft signal for an unloaded Siemens MS43. The default sketch starts idle and produces 850 or 1,000 RPM for up to 15 seconds. An experimental build adds fixed cam signals and controls for [HRT R1.2](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/tree/R1.2#switching-slots-in-the-car).

**Physical MS43 results.** Crank-only tests synchronized at 850 and 1,000 RPM. In a separate [steering-wheel test](docs/wheel-input.md), an ESP32 drove the steering-wheel input of one physical MS43 at **0 RPM**. The DME confirmed **1 → 2 → 3 → 1** and **1 → 3 → 2 → 1**. The DME also captured [intake and exhaust pulses separately](docs/cam-results.md) at both speeds. The raw exhaust value changed only at 1,000 RPM.

> [!WARNING]
> Use only a standalone, fused bench ECU. Disconnect all engine loads, including coils, injectors, pump, throttle, idle valve and VANOS. The ECU can drive its outputs as soon as it sees RPM. Never use this circuit in a vehicle. Never connect an ESP32 GPIO directly to the MS43.

## What has been tested

| Feature | Evidence so far | Still to verify |
|---|---|---|
| Crank only, classic ESP32 | **Physical MS43** at 850 and 1,000 RPM, sync state 2, manual stop and return to zero | Scope the collector waveform and check any different board or DME |
| Intake and exhaust cams | **Physical MS43**, one cam at a time with crank. [Edge timing](docs/cam-results.md) matched the assigned input at 850 and 1,000 RPM. Intake raw 158–159, exhaust 121–122 at 1,000 | Two working drivers together, fresh exhaust updates at 850, voltage and polarity on a scope |
| HRT Live steering-wheel controls | **Physical MS43** on FW04 H4SW D2EAD922 at 0 RPM. All six changes and previews verified | Scope the collector and check other builds, boards and combined operation |
| HRT Pedal accelerator and brake | **ESP32 pins** checked for command timing. Divider voltages, brake logic and slot changes tested in software only | Build the drivers, measure both pedal tracks under load and verify both brake contacts and input levels |
| Wheel with crank and cams | **ESP32 commands** timed for `NEXT850` and `PREV1000`. Separate traces combined in software | Simultaneous scope capture, real DME synchronization and slot selection |
| Optional SPI pedal sweeps | **Software only**, using a simulated digital pot and ideal buffers | Real SPI readback, both analog outputs, shutdown and fault behavior |
| ESP32-S3 and ESP32-C3 | **Compile only**, crank profile | Board operation and physical crank interface |

[Cam results and wiring (PDF)](docs/cam-bench.pdf) · [Detailed evidence and open checks](docs/verification.md) · [Original crank test](docs/signal.md#physical-check) · [Reproduce the tests](tests/README.md)

## Experimental cam and HRT controls

[**Printable bench guide**](docs/switch-bench.pdf) · [Assembly and commands](docs/switch-bench.md) · [Compile the switch profile](docs/switch-bench.md#build-the-switch-profile)

Use a classic ESP32 with the switch profile for the commands below. The sketch sends a sequence without reading the ECU. A `Stopped` message confirms that the generator finished. Check the selected slot separately.

| Goal | Send at 115200 baud with newline | Output |
|---|---|---|
| Check the installed profile | `HELP` | Available commands and extra GPIOs |
| Start HRT Live wheel communication before key-on | `WHEEL` | Neutral frames for 9.37 s. Repeat immediately after `Stopped` to maintain the signal |
| Request a slot change with HRT Live | `NEXT` or `PREV` | GPIO27 wheel signal, no RPM |
| Request a slot change with HRT Pedal | `STEP` | GPIO21 brake and GPIO22 gas driver signals, no RPM |
| Generate crank and both fixed cams | `CAM850` or `CAM1000` | GPIO25 crank, GPIO26 intake, GPIO23 exhaust |
| Stop the current test | `STOP` | Outputs return low |

**GPIO27 drives an interface to X60004 pin 27.** See the [5 kΩ wheel pull-up and neutral startup procedure](docs/wheel-input.md). A learned wheel can time out if the signal starts late or goes silent. X60003 pin 27 is oil temperature and stays unused. [MS43 pin table](https://www.ms4x.net/wiki/Siemens_MS43_Pinout)

## Crank-only hardware

- ESP32 development board with USB data cable
- One BC337-25 NPN transistor with verified pinout
- **2 kΩ total** between the ESP32 output and the transistor base
- **10 kΩ** between the transistor base and emitter
- Multimeter, jumpers and a 52-pin X60003 breakout or harness

One 2 kΩ resistor is enough for the base connection. We used two 1 kΩ resistors in series because that’s what we had on hand.

[Wiring and meter checks](docs/wiring.md) · [Print the diagram](docs/wiring.pdf) · [Arduino sketch](Crank60_2/Crank60_2.ino)

![GPIO25 connects to the BC337-25 base through 2 kΩ total. A separate 10 kΩ resistor connects base to emitter. The collector goes to MS43 X60003 pin 8 and ground to pin 21.](docs/wiring.svg)

## Install

1. Leave the ECU disconnected. Open [Crank60_2.ino](Crank60_2/Crank60_2.ino) in Arduino IDE with all its header files in the same folder.
2. Install **esp32 by Espressif Systems** in Boards Manager. The tested core is **3.3.8**. Choose the board and its USB serial port. If you also use a K-line adapter, keep it separate.
3. Upload the sketch. This replaces the application on the ESP32. Open Serial Monitor at **115200 baud** with **Newline** or **Both NL & CR**. Send `STOP` and check for `Idle`.
4. With power off, build the [transistor interface](docs/wiring.md) and check it separately before connecting it to the ECU.

| Arduino board | Output | Verification |
|---|---|---|
| ESP32 Dev Module | GPIO25 | Physical MS43 and ESP32-D0WD-V3 |
| ESP32S3 Dev Module | GPIO4 | Compile only |
| ESP32C3 Dev Module | GPIO4 | Compile only |

## Serial commands

Send one uppercase command per line, with no spaces. Start a test only when the board is idle.

| Command | Result |
|---|---|
| `BENCH1000` | Generate 1,000 RPM for up to 15 seconds |
| `BENCH850` | Generate 850 RPM for up to 15 seconds |
| `STOP` | Stop early, or reply `Idle` if already stopped |

The ESP32 prints `Stopped` after a normal stop. Any nonempty line during a run cancels it. To switch speeds, stop first and wait for confirmation. The timeout is software-controlled. If the board reports an error or you lose control, remove bench power.

Use a separate diagnostic reader to confirm the RPM and return to zero. The default build generates the crank signal only. All profiles operate without K-line access or ECU commands.

## Development

[Build and run the offline tests](tests/README.md) · [GPL-3.0-only](LICENSE)
