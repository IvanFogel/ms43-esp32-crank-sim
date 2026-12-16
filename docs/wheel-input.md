# Steering-wheel input

[Wiring diagram](wheel-input.svg) · [Switch profile](switch-bench.md#build-the-switch-profile) · [Stationary results](wheel-results.csv) · [Combined results](wheel-combined.csv)

Use the HRT Live variant or a compatible FW04 H4SW build. The ESP sends MFL frames on GPIO27. Read the selected slot separately over K-line.

## Connections

Power off the isolated DME and unplug USB before wiring. Disconnect engine loads, actuators and the vehicle harness.

| Connection | Value |
|---|---|
| GPIO27 to BC337-25 base | 2 kΩ total |
| Base to emitter | 10 kΩ |
| Emitter | ESP GND and verified common return |
| Collector | **X60004 pin 27** on the 40-pin connector |
| X60004 pin 26 to pin 27 | **5 kΩ total** to fused ignition power, using two 10 kΩ resistors in parallel |

**Never bridge pins 26 and 27 with a wire.** Keep ignition voltage away from ESP pins and the crank and cam inputs. X60003 pin 27 is oil temperature. Check the [MS43 pin assignments](https://www.ms4x.net/wiki/Siemens_MS43_Pinout).

![GPIO27 interface and pull-up on the 40-pin X60004 connector](wheel-input.svg)

## Startup matters

1. Start the ESP with the DME off. Verify the [switch profile](switch-bench.md#build-the-switch-profile) with `HELP` at 115200 baud.
2. Send `WHEEL`, then power the DME. Have the host send the next burst immediately after each `Stopped` reply. Use `WHEEL` between selections. A new command during a burst cancels it.
3. Check for 0 RPM, released button code 7, cruise off, throttle released and an empty overlay. A learned wheel can log P1567 if the neutral stream is absent.
4. Send one command from the table. Confirm the preview and selected slot using a separate reader. For combined commands, wait for zero RPM during the following neutral burst.
5. Keep neutral frames active until the DME is off. Send `STOP` to cancel the burst. After `Stopped`, send `STOP` again to confirm `Idle`.

## Commands and results

| Crank RPM | Forward | Reverse | Additional outputs |
|---:|---|---|---|
| 0 | `NEXT` | `PREV` | None |
| 850 | `NEXT850` | `PREV850` | Crank and both cams |
| 1,000 | `NEXT1000` | `PREV1000` | Crank and both cams |

Each command takes 9.37 seconds. At each speed the DME confirmed **1 → 2 → 3 → 1** forward and **1 → 3 → 2 → 1** reverse. All 18 final previews matched their selected slots. The three profiles held identical calibrations. These tests verify selection in RAM.

After a power cycle, sending `STOP` before the first button press cancelled `NEXT850` at 1.88 s and `PREV1000` at 1.92 s. Both returned to 0 RPM in slot 1. [Early-stop results](wheel-stop.csv)

The DME button values were 7 released, 2 plus, 4 held plus and 3 minus. Each sequence used a long plus press to open the menu, a direction tap and a long plus press to confirm. [HRT Live controls](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/tree/R1.2#switching-slots-in-the-car) · [Frame timing](../Crank60_2/WheelPattern.h)
