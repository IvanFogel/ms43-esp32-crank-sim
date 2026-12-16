# Crank and cam wiring

[Crank schematic](wiring.pdf) · [Crank and cams](shaft-bench.svg) · [X60003 connector views](shaft-pins.svg) · [Wheel](wheel-input.md)

> [!WARNING]
> Use a standalone MS43 on a fused, current-limited supply. Disconnect the engine, loads, actuators, sensors and vehicle harness. Switch off bench power and unplug USB before changing connections. Never connect GPIO directly to the DME.

## Classic ESP32

Use one BC337-25 per signal. Check terminal markings against the [part datasheet](https://www.onsemi.com/pdf/datasheet/bc337-fsc-d.pdf) and connector numbers against the [MS43 pin table](https://www.ms4x.net/wiki/Siemens_MS43_Pinout).

| Signal | GPIO through 2 kΩ to base | Collector on X60003 | Meter reference |
|---|---|---|---|
| Crank | GPIO25 | Pin 8 | Pin 21 |
| Intake cam | GPIO26 | Pin 5 | Pin 18 |
| Exhaust cam | GPIO23 | Pin 2 | Pin 15 |

- Use **2 kΩ total** in each GPIO lead. One 2 kΩ resistor or two 1 kΩ resistors in series give the same total.
- Fit **10 kΩ** between the base and emitter of each BC337-25.
- Connect the emitters to ESP GND and the common return on X60003 pin 21. Check the ground difference first, including the USB host.
- Keep pins 15 and 18 separate as meter references. No external pull-up or 12 V feed goes on a crank or cam input.

![Three independent stages with a shared return at pin 21](shaft-bench.svg)

## Check the driver without the ECU

Disconnect the DME and GPIO lead. Use [the temporary 3.3 V test circuit](transistor-test.svg) with a 1 kΩ load on the collector. Change each connection with USB unplugged.

| Free end of the 2 kΩ lead | Expected collector voltage against ESP GND |
|---|---|
| GND | About 3.3 V |
| 3V3 | Near 0 V |

Remove the temporary resistor and all 3V3 jumpers before connecting the DME. Check [input voltages](verification.md#cam-input-measurements) with insulated probes on DC volts, leads in COM and V. Fit or move the probes with bench power off.

## Run

Power the ESP over USB. At 115200 baud send `STOP` and confirm `Idle`. Power the DME and verify zero RPM. Send `BENCH850` for crank alone or `CAM850` for crank and both cams in the [switch profile](switch-bench.md#build-the-switch-profile). Verify RPM independently, send `STOP` and confirm zero RPM. Follow the [wheel startup sequence](wheel-input.md#startup-matters) when using GPIO27.
