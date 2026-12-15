# Signal timing

[Back to the project](../README.md) · [Wiring](wiring.md) · [Offline tests](../tests/README.md)

A 60−2 wheel has 60 possible tooth positions per revolution, spaced six crank degrees apart. The sketch emits 58 pulses and leaves the last two positions empty. The interval from the start of the final pulse to the start of the next revolution spans **three tooth positions**.

## Expected timing

| Command | One revolution | Ordinary falling-edge interval | Interval across the gap |
|---|---:|---:|---:|
| `BENCH850` | 70,588 μs | 1,176 or 1,177 μs | 3,529 μs |
| `BENCH1000` | 60,000 μs | 1,000 μs | 3,000 μs |

These are calculated values at the collector. [ToothPattern.h](../Crank60_2/ToothPattern.h) rounds each half-slot boundary to the nearest microsecond. It takes differences between successive boundaries so rounding does not accumulate over a revolution. The [ESP32 RMT peripheral](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/rmt.html) repeats the resulting 58 symbols at 1 MHz.

The GPIO is high for the first half of each present tooth. The NPN stage inverts this signal, so the collector goes low for that interval. During the gap the GPIO stays low, the transistor is off and the collector is released.

## Physical check

One classic ESP32-D0WD-V3 drove the transistor circuit on one unloaded Siemens MS43. No cam signal was connected. The ECU reported 850 and 1,000 RPM with synchronization state 2. It returned to zero after each run. Manual stop worked at both speeds. The automatic stop message at 1,000 RPM arrived about 15.01 seconds after the host sent the command.

The timing table comes from the generator code. ECU speed readings and USB messages do not measure edge jitter or voltage transients. For an electrical check, use a scope on the collector with the [temporary test load](wiring.md#check-the-driver-without-the-ecu) and the ECU disconnected. Expect 58 low pulses per revolution and one extended interval. Remove the test load before connecting the ECU.

## Troubleshooting

| Observation | Check |
|---|---|
| No response to `STOP` | Verify USB data cable, ESP32 serial port, 115200 baud and line ending. Close any other program using that port. |
| Board replies `Idle` to a start command | Send exactly one uppercase command with a newline and no spaces. |
| Board reports an RMT error | Disconnect bench power. Check the board target, output pin and Arduino core version. |
| ECU stays at zero RPM | Power down, verify the molded pin numbers, common ground and transistor orientation, then check switching with a dummy load. |
| RPM is correct but a diagnostic tool still shows a start condition | Speed synchronization and the ECU’s operating mode are separate. Check the diagnostic states and sensor readings. |
