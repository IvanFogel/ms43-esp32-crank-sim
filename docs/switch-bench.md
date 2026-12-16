# ESP32 bench guide for HRT map switching

[Printable diagrams](switch-bench.pdf) · [Test results](verification.md) · [Sketch](../Crank60_2/Crank60_2.ino) · [Project](../README.md)

**Experimental.** The ESP32 pin timing was captured on an unwired board. A [separate physical wheel test](wheel-input.md) confirmed six slot changes on one FW04 bench DME at 0 RPM. [Physical cam tests](cam-results.md) verified the timing of each input separately. Two working cam stages together, pedal switching and brake interpretation still need hardware verification. [Open hardware checks](verification.md#what-remains-unverified)

For **HRT Live**, start with the wheel output. **HRT Pedal** uses a brake switch and two linked accelerator contacts. Both sequences worked at zero RPM in the emulator. Crank and cams are separate options for running-state tests.

> [!WARNING]
> Use only an isolated bench DME with all engine loads, actuators, sensors and the vehicle harness disconnected. Use fused, current-limited power. Switch off and unplug USB before changing wiring. No GPIO may connect directly to an MS43 pin. **Leave the new DME leads disconnected until the input levels and polarity are confirmed.**

## Pin guide

Pin numbers are molded into the connectors. ECU and harness views mirror one another. Check the [MS43 pin table](https://www.ms4x.net/wiki/Siemens_MS43_Pinout) and the [E46 connector documentation](https://wds.psjr.org/en/e46/Component%20and%20signal%20information/Plug-in%2C%20comb-type%20and%20solder%20connectors/Connectors%20from%20X6.../X60004%20Connector%2C%20control%20unit%2C%20DME) for the actual harness.

| Classic ESP32 | Function | Interface | MS43 reference |
|---|---|---|---|
| GPIO27 | MFL wheel buttons | [NPN and 5 kΩ pull-up on the tested bench](wheel-input.md) | **X60004 / 27**, 40-pin vehicle connector |
| GPIO25 | Crank | One inverting NPN stage | X60003 / 8, return 21 |
| GPIO26 | Intake cam | One inverting NPN stage | X60003 / 5, return 18 |
| GPIO23 | Exhaust cam | One inverting NPN stage | X60003 / 2, return 15 |
| GPIO22 | Accelerator | K1 coil driver and two separate normally open contacts | X60004 / 8 and 13 |
| GPIO21 | Brake | K2 coil driver with one normally closed and one normally open contact | X60004 / 24 and 28 |

**Leave X60003 / 27 alone.** It is the oil-temperature signal on the 52-pin engine connector. GPIO labels are the numbers printed on the board, independent of header position.

## Build the switch profile

Use **ESP32 Dev Module**, Arduino-ESP32 **3.3.8** and the complete sketch folder. Build from the project root.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 \
  --build-property 'compiler.cpp.extra_flags=-DMS43_EXPERIMENTAL_CAMS -DMS43_SWITCH_BENCH' \
  Crank60_2
```

In Arduino IDE the equivalent is to put the following two lines at the top of the sketch, before the includes.

```cpp
#define MS43_EXPERIMENTAL_CAMS
#define MS43_SWITCH_BENCH
```

For USB-only waveform checks add `#define MS43_PAD_CAPTURE`. The unmodified default build stays crank-only. Only the classic ESP32 has been tested with these extra functions. Do not mix the switch profile with the [optional SPI experiment](spi-pedal.md).

Upload only to a positively identified, unwired ESP32. Two boards may have the same USB bridge ID. Identify the physical USB path and verify the correct board. Do not use a diagnostic cable as the upload port. Select **115200 baud** with a newline. Send `HELP` to check the installed pin map, then `STOP` and expect `Idle`.

## Commands

Use one command per line, uppercase. Wait for `Stopped` before starting another test. A nonempty line during an active test cancels it. `STOP` returns the outputs low. Remove bench power if control is lost. No command reads the DME, so confirm slot selection independently.

| Command | Result |
|---|---|
| `NEXT` or `PREV` | HRT Live sequence on GPIO27 only, 9.37 s |
| `WHEEL` | Neutral frames for 9.37 s, with no button presses |
| `NEXT850`, `PREV850`, `NEXT1000`, `PREV1000` | Same wheel sequence with crank and both cams at the specified RPM |
| `STEP` | HRT Pedal brake, tap, release and confirm, 8.1 s |
| `BRAKE`, `TAP`, `CONFIRM` | Separate 5.5 s brake, 0.8 s accelerator, or 0.4 s brake |
| `BENCH850`, `BENCH1000` | Crank only for up to 15 s |
| `CAM850`, `CAM1000` | Crank and two fixed cams for up to 15 s |
| `HELP`, `STOP` | List controls, or cancel the current test |

The [HRT R1.2 instructions](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/tree/R1.2#switching-slots-in-the-car) describe two different firmware variants. Timings here assume the default MS43X001 setup. A changed calibration can require different timing.

## Wheel, crank and cam outputs

See the [wheel connection and startup sequence](wheel-input.md), [X60003 connector views](shaft-pins.svg), [crank and cam wiring](shaft-bench.svg) and [measured cam inputs](verification.md#cam-input-measurements). The circuit below uses a temporary dummy load.

![Crank, cam and MFL pin guide with transistor and dummy load](wheel-cams.svg)

On the tested bench the three emitters shared ESP ground through the existing crank return on X60003 pin 21. Pins 15 and 18 served as meter references. Verify compatible ground potentials with the actual USB host and supply before connecting. Keep the two sensor returns separate. The [cam guide](cam-bench.pdf) includes a [3.3 V static transistor check](transistor-test.svg) with the DME disconnected. Remove every test load before hookup.

For **each** signal use one BC337-25, **2 kΩ total** in series with the base and **10 kΩ** from base to emitter. Two 1 kΩ resistors in series work for the 2 kΩ. The base is the control terminal. Confirm collector, base and emitter from the actual part's [datasheet](https://www.onsemi.com/pdf/datasheet/bc337-fsc-d.pdf). Never infer pin order from a damaged package.

1. With the DME disconnected, build one stage. Connect the emitter to the ESP ground and local test-supply return. Use a separate **10 kΩ** pull-up from collector to an isolated local **5 V** supply as the dummy load. Probe the collector relative to that return.
2. With the ESP idle, the collector should be high. A high ESP output pulls it low. Check pulse polarity and timing with a scope. A multimeter can check DC levels but cannot verify the pulse train.
3. Disconnect the dummy supply and its pull-up. Verify the actual unloaded input, bias, ground compatibility and waveform at the intended connector before designing the final interface. The [crank input](wiring.md) and [wheel input](wheel-input.md) have separate measurements and use different pull-ups. Measure each cam input separately before choosing its interface. A weak, floating, inverted or differently biased line may need another input stage.
4. An NPN is a current sink. It cannot supply an unknown high level, and the emitter shares ground with the ESP. Never attach the local 5 V dummy supply to a DME sensor supply. Do not connect any simulated signal in parallel with a real sensor or steering-wheel module.

With cruise off, the Live sequence sends neutral frames, holds `+` to open, releases, taps the direction, releases, holds `+` to confirm and returns to neutral. It never requests I/O or a long minus press. The [Live code](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/blob/R1.2/build_ms43x_live.py#L358-L465) can defer application until the accelerator is released. Each command finishes after one sequence. Keep neutral frames present across key-on and between requests as described in the [physical test procedure](wheel-input.md#startup-matters). A DME that has learned a wheel can log P1567 after the stream ends, as described in the [emulator hardware notes](https://github.com/raph559/MS43_EMULATOR/blob/aa4736dbe86b5334662fe4f966905f082df6fb49/HARDWARE.md).

The wheel line is its own pulse train. It needs no CAN transceiver. Its timing uses the [published MFL scope traces](https://www.bmw-rudel.de/index.php/bmw-e31/projekte/mfl-einstieg/mfl-modul?catid=12%3Ae31&id=94%3Ae31-mfl-modul-tempomat&view=article) as a reference. The measured vehicle in that article does not establish a safe voltage for this particular MS43. The cam phases are fixed reference positions from [EngineShaft](https://github.com/raph559/MS43_EMULATOR/blob/aa4736dbe86b5334662fe4f966905f082df6fb49/src/Ms43Sim.Core/Engine/EngineShaft.cs). No VANOS motion is simulated.

## Two-position gas and brake

![Two linked gas contacts, two brake contacts and a 5 V relay driver](pedal-brake.svg)

### Start with just a button

The [HRT Pedal logic](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/blob/R1.2/build_ms43x.py#L268-L322) watches for a press followed by release. A smooth sweep is unnecessary. The MS43 still compares the two accelerator tracks. The second voltage should be approximately half the first. [MS43 diagnostic reference](https://bimmerprofs.com/diagnostics-of-ms43/)

For a manual accelerator use **eight 1 kΩ resistors, two 10 kΩ resistors and one momentary button with two linked, normally open poles**. Use one contact across each 10 kΩ resistor. The contacts must move together and remain electrically separate. Never short the supply rails or the output taps. Two 1 kΩ resistors in series give 2 kΩ. Three in series give 3 kΩ.

| Track | From its own +5 V reference to the tap | Tap to its own return | Released | Pressed |
|---|---|---|---|---|
| PWG1 | 10 kΩ + 2 kΩ | 2 kΩ | 0.714 V | 2.500 V |
| PWG2 | 10 kΩ + 3 kΩ | 1 kΩ | 0.357 V | 1.250 V |

These are no-load predictions at 5.000 V. With the DME disconnected, use a regulated 5 V test source and a multimeter. Check both states against each track's return. The X60004 reference, tap and return are **9, 8, 7** for PWG1 and **14, 13, 12** for PWG2. Keep the two DME references separate and remove all external test power before considering them. The real input load, supply tolerances and contact bounce can change the result. Verify the actual pedal readings and plausibility before using a DME.

For the brake, use a matched OEM switch or a separate two-pole changeover switch. The [E46 brake-switch description](https://wds.psjr.org/en/e53/zinfo/HEL0498FB1214_M0BLS.htm) shows BLS closed to earth at rest and open on press. The test contact does the opposite, toward a positive source. **The positive level is unresolved on this bench.** The [MS4X table](https://www.ms4x.net/wiki/Siemens_MS43_Pinout) lists 0–5 V inputs, while the switch description mentions battery positive. Check continuity only on isolated unpowered contacts. Leave the brake leads disconnected from the DME until the correct circuit is established. Never join pins 24 and 28 or apply an assumed supply to them. Two asserted processor flags do not specify physical connector voltages.

### Optional ESP control

Replace the button with K1 and the brake switch with K2. Each relay needs its own driver. Use a regulated local 5 V coil supply, independent of the DME sensor rails. The two sets of dry contacts stay separate from the ESP side.

For the **Omron G6K-2P-Y DC5** non-latching example, the coil is about 21 mA. The following numbers use the **bottom view** on page 6 of the [Omron datasheet](https://datasheet.lcsc.com/datasheet/pdf/61fb53c6234ed00aa64248b2c58b602c.pdf?productCode=C1525307#page=6). Other relays need their own pinout and drive-current checks.

- Each driver uses one BC337-25, **1 kΩ** from the GPIO to its base, **10 kΩ** from base to emitter and one flyback diode, for example a 1N4007. The coil driver uses a different base resistor from the signal circuits on page 1.
- Connect the emitter to the ESP and local supply ground. Connect collector to relay pin 8 and local +5 V to relay pin 1. Place the diode across the coil, stripe to pin 1, other end to pin 8. Never power a coil from a GPIO.
- K1 on GPIO22 uses 3–4 across PWG1's 10 kΩ and 6–5 across PWG2's 10 kΩ. Both pairs close for the tap.
- K2 on GPIO21 uses 3–2 for the normally closed BLS path and 6–5 for the normally open brake-test path. Check both actions with a meter on the loose contacts. Leave the actual brake wiring disconnected pending the electrical checks above.

For HRT Pedal the expected order is both brake flags, release, one accelerator tap, release, then short brake confirmation. `STEP` spends 5.3 s, 0.5 s, 0.8 s, 0.6 s and 0.4 s in these stages, followed by 0.5 s released. With manual switches, hold the brake until the menu appears before doing the tap and confirmation.

## What to verify before connecting a new input

Keep the ESP on USB only during internal captures. With the DME disconnected, check transistor pinout, current, released levels, scope polarity, relay contacts and both divider readings on the bench. Before any DME hookup, separately establish the correct return, unloaded voltage, pull direction and acceptable levels on that input. Never infer these from the emulator's logic levels. Check the [verification record](verification.md) for what has actually been tested.
