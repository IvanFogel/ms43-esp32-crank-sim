# Cam timing on a physical MS43

[Printable results and wiring](cam-bench.pdf) · [241 sample windows](cam-timing.csv) · [Electrical measurements](verification.md#cam-input-measurements)

**Both inputs captured the expected signal when tested separately with crank.** One working BC337-25 stage served first the intake and then the exhaust. The bench did not demonstrate both cam inputs together. The exhaust reading updated at 1,000 RPM and stayed at its previous value at 850 RPM.

## Physical results

On 16 December 2026 a classic ESP32 drove one unloaded 8 KiB M54B25 MS43 running the [FW04 H4SW bench build](wheel-input.md). Each speed check used the same fixed phases as the [ESP sketch](../Crank60_2/CamPattern.h). The table shows median edge timing in crank degrees after the first falling crank edge following the 60−2 gap. The targets are 244.125° for intake and 100.5° for exhaust.

| Run | Connected cam | Crank RPM | Measured period per cam turn | Median edge | Usable estimates | Raw DME value |
|---|---|---:|---:|---:|---:|---|
| 5 | Intake | 850 | 141.17 ms | 243.75° | 26 | 158–159 |
| 6 | Intake | 1,000 | 120.00 ms | 243.57° | 25 | 158–159 |
| 7 | Exhaust | 850 | 141.17 ms | 100.30° | 23 | 0 throughout |
| 8 | Exhaust | 1,000 | 120.00 ms | 100.24° | 26 | 0, 121, 121, 122, 121, 122 |
| 9 | Exhaust | 850 | 141.17 ms | 100.31° | 23 | 122 before, during and after |

Each input toggled at half crank speed. The DME reported sync state 2 and the requested crank RPM on every running speed sample. This is crank synchronization. The run 9 reading of 122 was already present before starting. Neither 850 RPM run established a fresh exhaust angle update. The cause remains open.

The active cam had no sensor fault in runs 5–9. The inactive channel could log P0341 for intake or P0365 for exhaust. P0010 and P0013 were present with the VANOS solenoids unplugged, along with P1567 from the absent wheel stream. The test did not clear faults. No VANOS motion, running engine or road use was tested.

## Why the timing check matters

Runs 1 and 2 had crossed leads and only one functioning signal. The exhaust input toggled at the expected **rate** but measured 243.73° at 1,000 RPM and 243.78° at 850 RPM. That identified the intake waveform. The raw exhaust field settled at 255 and 0 respectively. Routing just the intake waveform into the exhaust input in the emulator reproduced both values. Neither crank-only control (runs 3 and 4) produced any cam edges.

After the leads were corrected, the intake input worked and the exhaust capture remained fixed. Even then the raw exhaust field could show 120. Moving the working stage to the exhaust output and input produced the expected timing in runs 7–9. This isolated a problem in the other assembly or its leads. No individual component was identified as faulty.

## Wiring on the test bench

Use a fused, current-limited, standalone bench with every engine load and actuator disconnected. Remove USB and bench power before wiring. Never connect an ESP32 GPIO directly to the DME.

| Function | ESP32 output | BC337 collector | Meter reference |
|---|---|---|---|
| Crank | GPIO25 | X60003 pin 8 | Pin 21 |
| Intake | GPIO26 | X60003 pin 5 | Pin 18 |
| Exhaust | GPIO23 | X60003 pin 2 | Pin 15 |

Each signal uses its own transistor, 2 kΩ in series with the base and 10 kΩ from base to emitter. The tested stages shared the ESP ground and existing crank return on pin 21. Pins 15 and 18 were used as separate meter references. Check the actual ground potentials before connecting USB and the DME together. Leave the wheel pull-up off all three signals.

See the [two connector views](shaft-pins.svg), [three-stage circuit](shaft-bench.svg) and [isolated transistor check](transistor-test.svg). The three-stage drawing shows the intended combined wiring. Use the molded pin numbers and check the [connector drawing](https://charm.li/images/IMP40Q313/euro82/520245145/) and [MS43 pin assignments](https://www.ms4x.net/wiki/Siemens_MS43_Pinout) for the actual harness.

## Reading the CSV

The nine runs produced 1,473 read replies and 18 status replies on K-line. All passed frame, length and checksum checks. There were no diagnostic writes, fault resets or slot selections. Each run ended at zero RPM in slot 1 with all 1,264 overlay bytes free and the ESP idle.

- Each CSV row is a sampling window. Lowercase `t0`, `t1` and `t2` are seconds on the host before the first read, between reads and after the second read. RPM, pin states and raw values were sampled separately at lower rates. Blank cells mean no measurement.
- `tooth` and `tick` are the DME T0 tooth counter and T1 timer. The next read returned CC13 (exhaust), CC14 (intake) and CC15 (crank). The [C167 timer modes](https://www.keil.com/dd/docs/datashts/infineon/c167cr_um.pdf) and [emulator model](https://github.com/raph559/MS43_EMULATOR/blob/aa4736dbe86b5334662fe4f966905f082df6fb49/src/Ms43Sim.Core/Peripherals/Capcom.cs) give a nominal T1 rate of 187,500 ticks/s with a 24 MHz CPU and a divide-by-128 prescaler.
- To estimate phase, advance the first tooth count to the CC15 edge using the elapsed ticks from T1 to CC15 and the six-degree tooth pitch. Subtract the time from the last cam edge to CC15, expressed in crank degrees. Account for 16-bit timer rollover. The cam channels capture both edges, so results are modulo 360°. Run 7 sampled the T0 run bit clear once despite changing tooth counts. The independent 850 RPM repeat with the bit set agreed within 0.02°.
- The quality columns mark accepted estimates as `ok`. Exclusions include fixed captures (`static`), counts near missing teeth (`gap`, `gap2`), timing too close to a tooth boundary (`boundary`) and ambiguous read or edge timing (`lag`, `age`). These checks do not filter by the expected cam angle.

Timing is inferred from sampled ECU registers. A scope at the connector is still needed for signal voltage, rise time, polarity and an independent 720° waveform check. The displayed precision is computational. The absolute accuracy has not been calibrated.
