# Optional pedal sweep experiment

This is a separate USB and dummy-load experiment. For HRT use the [two-position switch profile](switch-bench.md). The installed switch sketch has no SPI requirement. This alternate profile has been compiled and exercised with a software SPI model. No real pot, buffer, relay or DME was attached.

Compile the classic ESP32 sketch with `-DMS43_EXPERIMENTAL_PEDALS` in place of `-DMS43_SWITCH_BENCH`. Optionally add `-DMS43_EXPERIMENTAL_CAMS` for the two combined tests. Keep all wiring disconnected when changing profiles. The SPI output is **GPIO13**, leaving GPIO23 for the exhaust cam. The wheel commands are unavailable in this profile.

- `POTTEST` checks SPI command status and a wiper readback with shutdown asserted. It cannot verify the analog circuit.
- `GAS25`, `GAS50` and `GAS75` run four-second ramps with approximate B25 targets. The wiper codes are 85, 164 and 243. These codes describe fractions of the modeled resistor span.
- `BRAKE` still uses GPIO21. This profile's `STEP` takes 9.7 s because the gas tap is ramped.
- `CYCLE850` and `CYCLE1000` combine crank, both fixed cams, a 25% ramp and a later brake pulse for 9.5 s. They require the cam flag.
- `STOP` deasserts the brake and pulls SHDN low. A readback fault also terminates the run.

## Proposed dummy circuit

One [MCP41HV51-104E/ST](https://ww1.microchip.com/downloads/en/DeviceDoc/20005207B.pdf#page=21) is a single 100 kΩ digital potentiometer. A separate [MCP6002](https://www.microchip.com/en-us/product/MCP6002) dual op-amp would let each output drive a load without appreciably changing the wiper ratio. These details apply to the stated TSSOP-14 pot, not arbitrary modules.

| Pot pins | Local connection |
|---|---|
| 1 VL, 8 DGND | 3.3 V logic and ground |
| 2 SCK, 3 CS, 4 SDI, 5 SDO | GPIO18, GPIO32, **GPIO13**, GPIO19 respectively. 10 kΩ from CS to 3.3 V |
| 6 WLAT, 7 SHDN | Ground, GPIO33. Add 10 kΩ from SHDN to ground |
| 9 NC, 10 V− | No internal connection, analog ground |
| 11 P0B, 12 P0W, 13 P0A | Low endpoint, wiper, high endpoint |
| 14 V+ | Regulated 12 V for this IC's analog supply only. Its specified analog span is 10–36 V |

Use a common local reference and a separate regulated 5 V rail for the endpoint dividers and buffer. Bypass each supply at its device with 100 nF. Never connect the analog 12 V supply to an ESP pin, the buffer, a pedal signal or the DME.

- P0A is the tap of a 1 kΩ upper and 3 kΩ lower divider across 5 V. P0B uses a 6 kΩ upper and 1 kΩ lower divider. A 6 kΩ equivalent is 1 kΩ in series with two parallel 10 kΩ resistors.
- On the DIP-8 MCP6002, use 5 V at pin 8 and ground at 4. Feed the wiper into 3 and join output 1 to 2. Use that output as track 1. Divide it with two matched 10 kΩ parts, feed their midpoint into 5 and join output 7 to 6. Pin 7 is track 2.
- Check low and high endpoints, tracking, loading, shutdown, supply sequencing and disconnected SPI behavior on dummy loads. The software model assumes a nominal 100 kΩ track and ideal followers. It cannot confirm these analog behaviors.
