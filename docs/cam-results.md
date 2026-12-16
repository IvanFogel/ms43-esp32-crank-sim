# Crank and both cams on an MS43

[Printable results and wiring](cam-bench.pdf) · [92 timing samples](cam-timing.csv) · [Wheel results](wheel-input.md) · [Pin map](wiring.md)

Both cams ran together with crank on one unloaded 8 KiB M54B25 MS43, FW04 H4SW build `d2ead922`. A classic ESP32 drove three separate BC337-25 stages. The DME reported the requested RPM and sync state 2 on **24 of 24 speed samples**, with no crank or cam sensor faults. Each run ended at zero RPM.

## Physical measurements

| Run | RPM | Cam period | Intake median | Exhaust median | Raw intake | Raw exhaust |
|---|---:|---:|---:|---:|---:|---|
| 1 | 850 | 141.17 ms | 243.76° | 100.29° | 158–159 | 0 |
| 2 | 1,000 | 120.00 ms | 243.58° | 100.18° | 158–159 | 0 → 121–122 |
| 3 | 850 | 141.17 ms | 243.78° | 100.31° | 158–159 | 122 held |

**Use 1,000 RPM to check for a fresh exhaust reading on this bench.** The DME captured both signals at 850 RPM while the raw exhaust field held its previous value. The reported coolant and intake-air temperatures were both −48 °C with the sensors disconnected.

## Timing reference

The [sketch](../Crank60_2/CamPattern.h) targets 244.125° intake and 100.5° exhaust after the first falling crank edge following the 60−2 gap. Angles are estimated in crank degrees modulo 360°. Both channels captured both edges. A scope is needed for polarity, signal levels and a full 720° cycle.

The [CSV](cam-timing.csv) contains 31, 31 and 30 sampling windows. Each cam had 25, 25 and 26 usable estimates respectively. Blanks indicate unsampled or excluded fields. All 538 K-line read replies and six status replies passed length and checksum checks.

- `t0`, `t1`, `t2` are elapsed host seconds around two sequential reads. `tooth` and `tick` are T0 and T1. CC13 captures exhaust, CC14 intake and CC15 crank.
- The calculation advances the tooth index to CC15 using a 6° pitch and 187,500 timer ticks per second. It then subtracts the elapsed angle from the last cam edge, accounting for 16-bit rollover.
- `ok` marks usable samples. Other flags exclude ambiguous tooth boundaries, the gap or uncertain timing between reads. The figures are estimates from the [C167 timers](https://www.keil.com/dd/docs/datashts/infineon/c167cr_um.pdf).

## Temperature replay

**Software only.** The [offline replay](../tests/README.md#cam-temperature-replay) runs both cam traces at 850 → 1,000 → 850 RPM. A 1 ms exhaust delay in the middle step gives a distinct raw value of 105. The last step restores the original waveform.

| Reported coolant | Raw exhaust at 850 | At 1,000 with delay | Back at 850 |
|---|---:|---:|---:|
| 0 °C or 20.25 °C | 121 | 105 | 121 |
| −30 °C or −48 °C | 0 | 105 | 105 |

The model reproduced the held reading with valid cam captures. This is a possible explanation for the physical measurement. The bench tests used fixed cam timing and disconnected temperature sensors throughout. [All 18 replay stages](temperature-replay.csv)
