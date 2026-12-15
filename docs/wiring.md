# Wiring and meter checks

[Project overview](../README.md) · [Schematic](wiring.svg) · [Printable PDF](wiring.pdf)

Use a standalone MS43 on a fused, current-limited bench supply. Keep the ECU out of a vehicle and disconnect every actuator, engine load and actual crank sensor. Turn off the ECU supply and unplug USB before changing connections. The transistor circuit shares ground and provides no galvanic isolation or automotive transient protection.

## Identify the terminals

Check the molded numbers on the 52-pin X60003 connector. Harness and ECU faces are mirror images. Check the [MS43 pin table](https://harnesspro.es/pinout-bmw-siemens-continental-ms43-e39-from0109.en.html) against the wiring documentation for the specific ECU.

For the illustrated [onsemi BC337-25](https://www.onsemi.com/pdf/datasheet/bc337-fsc-d.pdf), hold the flat face toward you with the leads pointing down. From left to right the legs are **collector, base, emitter**. Verify the manufacturer and part marking. Other three-legged components can use a different order. A basic diode check does not reliably distinguish collector from emitter.

Use **2 kΩ total** between the GPIO and the base. A single 2 kΩ resistor works. We had 1 kΩ resistors on hand, so the diagram shows two in series (1 kΩ + 1 kΩ = 2 kΩ). The **10 kΩ** resistor goes between the base and emitter in either case.

| Terminal | Connection in the completed circuit |
|---|---|
| ESP32 output | GPIO25 on a classic board, through 2 kΩ total to the base |
| Base (B) | One end of the 2 kΩ resistor or series pair and one end of the 10 kΩ resistor |
| Emitter (E) | Other end of the 10 kΩ resistor, ESP32 GND and X60003 pin 21 |
| Collector (C) | X60003 pin 8, the crank signal |
| ESP32 power | USB only |

The base controls the switch. When the GPIO goes high, the transistor pulls pin 8 low. When it turns off, the ECU input returns high through its own pull-up. The 10 kΩ resistor between base and emitter helps hold the transistor off while the ESP32 resets.

## Check the driver without the ECU

1. Leave both MS43 leads and the GPIO disconnected. Build the resistor and transistor circuit. Use a spare 10 kΩ resistor between collector and ESP32 3V3 as a temporary pull-up. A spare 1 kΩ also works for the static check.
2. Connect the free end of the 2 kΩ resistor (or series pair) to GND. Power the board by USB and measure the collector relative to GND in DC volts. Expect close to 3.3 V.
3. Unplug USB. Move that same end from GND to 3V3. Power up and measure again. Expect the collector near ground. Never connect 3V3 directly to the base.
4. Unplug USB. Move the free end to GPIO25 on a classic board. With the temporary pull-up still in place, an oscilloscope or logic analyzer can check the waveform at the collector. A DC meter alone cannot verify the missing teeth.
5. Unplug USB and **remove the temporary pull-up and every 3V3 test connection** before connecting the ECU. Leave the 10 kΩ resistor between base and emitter.

## Check the ECU separately

On the bench used here, pin 8 measured **4.94 V** relative to pin 21 with the input open. A temporary 10 kΩ load between those pins reduced the reading to **3.95 V**. A simple pull-up model gives approximately 2.51 kΩ and a short-circuit current estimate of 1.97 mA. These values describe one input under DC conditions. [Espressif specifies a 3.6 V GPIO limit](https://docs.espressif.com/projects/esp-faq/en/latest/hardware-related/hardware-design.html). Direct connection can damage the board.

With the ESP32 still separate, use insulated probes in the COM and V sockets of a meter set to DC volts. Secure the probes with power off, black on pin 21 and red on pin 8. Power only for the reading. Never use the current range across these pins. Power off before removing probes or any test load.

Check the voltage between the two grounds before joining them. A USB host and bench supply can already share a ground path. If the input bias or ground compatibility is uncertain, stop and check the bench setup before connecting.

## Run a short test

With both supplies off, connect the collector to pin 8 and the shared ground to pin 21. Keep all engine loads disconnected. Power the ESP32 first, confirm `Idle` with `STOP`, then power the bench ECU. Confirm zero RPM before sending `BENCH1000`. Verify the reading with a separate diagnostic reader, then send `STOP` and confirm zero RPM again. Power off before disconnecting.
