# Shaft timing

[Wiring](wiring.md) · [Physical cam results](cam-results.md) · [Offline tests](../tests/README.md)

## Expected timing

The [60−2 pattern](../Crank60_2/ToothPattern.h) has 58 pulses per crank revolution. The last two tooth positions are empty. All intervals below are calculated from the sketch.

| RPM | Crank revolution | Normal tooth interval | Gap interval | Cam revolution |
|---:|---:|---:|---:|---:|
| 850 | 70,588 µs | 1,176 or 1,177 µs | 3,529 µs | 141,176 µs |
| 1,000 | 60,000 µs | 1,000 µs | 3,000 µs | 120,000 µs |

The [fixed cam targets](../Crank60_2/CamPattern.h) are 244.125° intake and 100.5° exhaust after the first falling crank edge following the gap. These are crank degrees at the DME input. No VANOS motion is simulated.

## Physical check

A classic ESP32 and one unloaded MS43 produced sync state 2 at both speeds with crank alone. Manual stop returned the DME to zero RPM. The host received the automatic stop at 1,000 RPM after 15.01 s.

Use a scope to check voltage, polarity and timing over a full 720° cycle. [Diagnostic captures](cam-timing.csv) give timing estimates modulo 360°.
