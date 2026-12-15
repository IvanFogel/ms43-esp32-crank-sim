# Build and test

Run from the root of the checkout. The tests use a C++17 compiler and have no serial device access.

```sh
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Werror -Itests/stubs tests/check.cpp -o build/check
./build/check
```

The test includes the real sketch against small Arduino and RMT stand-ins. It checks every generated edge at both speeds, idle startup, malformed and partial commands, cancellation, timer wraparound and simulated peripheral failures. It also exercises 1,000 start and stop cycles. Physical waveform timing and ECU behavior require separate instruments.

## Compile for a board

Arduino CLI 1.5.1 and Arduino-ESP32 3.3.8 were used for the builds. With the Espressif package index configured, install the matching core if necessary.

```sh
arduino-cli core install esp32:esp32@3.3.8
arduino-cli compile --fqbn esp32:esp32:esp32 Crank60_2
```

The other compile targets are `esp32:esp32:esp32s3` and `esp32:esp32:esp32c3`. None of these commands uploads firmware. See the [installation steps](../README.md#install) before connecting the ECU.
