# MS43 ESP32 bench simulator

Generate a **60−2 crankshaft signal** for a Siemens MS43 on an unloaded bench. A USB-powered ESP32 drives one NPN transistor. The board starts idle and produces either 850 or 1,000 RPM for up to 15 seconds per command.

A physical MS43 reported **850 and 1,000 RPM** from the two commands and returned to zero when the signal stopped. Both speeds synchronized with the crank input alone. [Signal timing and verification](docs/signal.md)

> [!WARNING]
> Use only a standalone, fused bench ECU. Disconnect all engine loads, including coils, injectors, pump, throttle, idle valve and VANOS. The ECU can drive its outputs as soon as it sees RPM. Never use this circuit in a vehicle. Never connect an ESP32 GPIO directly to the MS43.

## HRT switch and cam simulator

[**Printable two-page pin guide**](docs/switch-bench.pdf) · [Parts, assembly and commands](docs/switch-bench.md) · [Test results](docs/verification.md)

On a classic ESP32, the optional switch build adds fixed intake and exhaust cams, steering-wheel signals for [HRT Live](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/tree/R1.2#switching-slots-in-the-car) and two relay outputs for HRT Pedal. It starts idle. The new outputs have USB-only GPIO and offline emulator tests. Their electrical interfaces still need bench measurements.

| Goal | Send at 115200 baud with newline | Output |
|---|---|---|
| Check the installed profile | `HELP` | Available commands and extra GPIOs |
| Change one slot with HRT Live | `NEXT` or `PREV` | GPIO27 wheel signal, no RPM |
| Change one slot with HRT Pedal | `STEP` | GPIO21 brake relay and GPIO22 gas relay, no RPM |
| Generate crank and both fixed cams | `CAM850` or `CAM1000` | GPIO25 crank, GPIO26 intake, GPIO23 exhaust |
| Stop the current test | `STOP` | Outputs return low |

**GPIO27 corresponds to X60004 pin 27 through a verified interface.** X60003 pin 27 is oil temperature. Leave it unused.

The standard build below is crank-only. To compile the switch build use the [profile instructions](docs/switch-bench.md#build-the-switch-profile).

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
