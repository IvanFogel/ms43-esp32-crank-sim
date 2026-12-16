# Verification

[Bench guide](../docs/switch-bench.md) · [Measured results](../docs/verification.md)

## Local checks without a board or firmware image

From the repository root, run `bash tests/check.sh`. This requires Bash, a C++17 compiler and Python 3. Use `CXX=clang++ bash tests/check.sh` for the second compiler. No serial ports are opened. The script compiles the actual sketch against test doubles, checks the waveform generators, exercises commands and failure cases, runs parser tests, and decodes the included pin traces.

These commands compile for a classic ESP32 using Arduino CLI and the Espressif package index. None uploads firmware.

```sh
arduino-cli core install esp32:esp32@3.3.8
arduino-cli compile --fqbn esp32:esp32:esp32 Crank60_2
arduino-cli compile --fqbn esp32:esp32:esp32 \
  --build-property 'compiler.cpp.extra_flags=-DMS43_EXPERIMENTAL_CAMS -DMS43_SWITCH_BENCH' Crank60_2
```

The crank-only build also supports `esp32:esp32:esp32s3` and `esp32:esp32:esp32c3`. The expanded profiles require the classic ESP32. Use the [bench safety checks](../docs/switch-bench.md) before considering any other wiring.

## USB-only captures

Compile the second profile above with a third flag `-DMS43_PAD_CAPTURE`. Leave every lead except the USB cable disconnected. Open the serial monitor at 115200 baud with newline. Confirm the printed pin assignments with `HELP`.

- `CAPTURE850` and `CAPTURE1000` record about 8.25 revolutions of three GPIO levels in a single register read. Save the section from `CAPTURE` to `END 0` inclusive. Each pair is microseconds and a mask. Bits 0, 1 and 2 represent crank GPIO25, intake GPIO26 and exhaust GPIO23.
- `READNEXT` and `READPREV` record GPIO27 by edge interrupt. Wait for the text dump to finish. Save the lines from `WHEEL` through `END 0`. Each pair is microseconds since the first edge, then the GPIO level. Both decoders require a final low state.
- `STEP` emits `SW` lines with elapsed milliseconds, gas GPIO22 and brake GPIO21. Strip the `SW` prefix and keep just the three numeric columns. The final row records completion even though both levels were already low.

The supplied [examples](capture/examples) contain only relative times and pin levels. Write new replay files to an empty directory.

```sh
mkdir -p build
python3 tests/capture/decode.py tests/capture/examples/CAM850.txt --replay build/pins850.txt
python3 tests/capture/decode.py tests/capture/examples/CAM1000.txt --replay build/pins1000.txt
python3 tests/capture/wheel_decode.py tests/capture/examples/NEXT.txt
python3 tests/capture/wheel_decode.py tests/capture/examples/PREV.txt
```

A capture confirms the pad logic before the transistors. It cannot establish the voltages, connector polarity, actual relay state or DME interpretation.

## Optional offline MS43 replay

Use .NET 10, an external checkout of [MS43_EMULATOR at aa4736d](https://github.com/raph559/MS43_EMULATOR/tree/aa4736dbe86b5334662fe4f966905f082df6fb49) and your own corresponding MS43X001 image. No DME images, calibration files or emulator binaries ship here. The harness uses the emulator's full-image checksum model in memory, drives simulated pins and reads state. It opens no serial device and writes no changes back to the image.

Build once, pointing `SimRoot` to the emulator checkout. Generate the pin files first if using the RPM cases.

```sh
dotnet build tests/replay -c Release -p:SimRoot=/path/to/MS43_EMULATOR
runner=tests/replay/bin/Release/net10.0/Replay.dll
samples=tests/capture/examples
dotnet "$runner" /path/to/your-ms43x001.bin build/pins850.txt pads
dotnet "$runner" /path/to/your-ms43x001.bin build/pins1000.txt pads
dotnet "$runner" /path/to/your-hrt-pedal.bin "$samples/STEP.txt" hrt-pedal
dotnet "$runner" /path/to/your-hrt-live.bin "$samples" hrt-live
dotnet "$runner" /path/to/your-hrt-live.bin "$samples" hrt-live build/pins850.txt
dotnet "$runner" /path/to/your-hrt-live.bin "$samples" hrt-live build/pins1000.txt
```

The switch modes assume the release defaults in [HRT R1.2](https://github.com/HRT-Bin/MS43-Map-Switch-Patcher/tree/R1.2) with the matching variant and a B25 calibration. The alternate `bench-pedal` and `bench-live` modes read the separate combined fixture's slot and preview layout. Do not select those modes for the public HRT images. Modelled button state, pedal values and slot checks are validated independently. Synthetic crank-only and shifted-cam controls are available for fault isolation.

```sh
g++ -std=c++17 tests/replay/export.cpp -o build/export
build/export 850 > build/ideal850.txt
dotnet "$runner" /path/to/your-ms43x001.bin build/ideal850.txt 850
```

## Cam temperature replay

Run this optional check with the same model and the two decoded six-turn traces above. The reference values come from the M54B25 FW04 H4SW bench build `d2ead922`. Other calibrations may have different thresholds.

```sh
dotnet "$runner" /path/to/your-bench.bin build/pins850.txt cam-temperature build/pins1000.txt
```

The [test](replay/CamTemperature.cs) starts a separate model for each of six sensor conditions. Each follows 850 → 1,000 → 850 RPM with a stop between speeds. Only the middle step adds a 1 ms delay to the exhaust trace. The test checks RPM, synchronization, both cam capture counts, raw values and return to zero. Compare the output with the [reference CSV](../docs/temperature-replay.csv). All changes to sensor levels and timing are internal to the emulator.
