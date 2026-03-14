# DigilenTUI

Terminal UI instrument suite for the **Digilent Analog Discovery 3** powered by [FTXUI](https://github.com/ArthurSonzogni/FTXUI) and the [WaveForms SDK](https://digilent.com/shop/software/digilent-waveforms/).

```
  ____  _       _ _          _____ _   _ ___
 |  _ \(_) __ _(_) | ___ _ _|_   _| | | |_ _|
 | | | | |/ _` | | |/ _ \ '_ \| | | | | || |
 | |_| | | (_| | | |  __/ | | | | | |_| || |
 |____/|_|\__, |_|_|\___|_| |_|_|  \___/|___|
          |___/
```

## Instruments

- **Oscilloscope** — 2ch analog capture with live canvas waveform, trigger, measurements
- **Waveform Generator** — 2ch output (sine, square, triangle, ramp, noise) with live preview
- **Logic Analyzer** — 16ch digital capture with per-channel waveform display
- **Pattern Generator** — 16ch digital output with frequency/duty control
- **Power Supply** — V+/V- programmable supply with voltage/current readback
- **Digital Multimeter** — Continuous DC/AC voltage, Vpp, frequency
- **Static I/O** — 16ch GPIO read/write

## Build

Requires the [WaveForms SDK](https://digilent.com/shop/software/digilent-waveforms/) (installs `libdwf.so` and `dwf.h`). Builds without it using a mock backend.

```bash
cmake --preset default
cmake --build --preset default
./build/digilentui
```

Press `q` to quit.

## Dependencies

- CMake 3.20+, Ninja, C++17
- [FTXUI](https://github.com/ArthurSonzogni/FTXUI) v6.1.9 (fetched automatically)
- [WaveForms SDK](https://digilent.com/shop/software/digilent-waveforms/) (optional — mock backend if absent)

## Arduino Test Sketches

The `arduino/` directory contains sketches for verifying each instrument with an Arduino Micro:

| Sketch | Tests | Pin |
|--------|-------|-----|
| `pwm_sweep` | Oscilloscope | 9 |
| `analog_out` | Oscilloscope (sine via PWM) | 9 |
| `digital_pattern` | Logic Analyzer, Static I/O | 2-9 |
| `serial_dac` | DMM (set voltage via Serial) | 9 |
| `spi_loopback` | Logic Analyzer (SPI decode) | SPI pins |
