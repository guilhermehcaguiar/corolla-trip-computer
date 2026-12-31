# Build, Flash and Test

## Prerequisites

- Python 3.10+ and PlatformIO Core:
  `python -m pip install --user platformio`
- A host C/C++ toolchain for the `native` test env.
  - Windows: MinGW-w64 (e.g. WinLibs) with `gcc`/`g++`/`ar` on `PATH`.
  - Linux/macOS: the platform toolchain is already present.
- First firmware build downloads the ESP-IDF toolchain (~1 GB) into the
  PlatformIO core dir; this happens once.

### Windows: paths without spaces (required by ESP-IDF)

ESP-IDF rejects whitespace in toolchain paths, so the PlatformIO core dir and
the MinGW toolchain must live in space-free paths. Reference setup used here:

- `PLATFORMIO_CORE_DIR=C:\Coding\platformio\.platformio` (user env var)
- MinGW at `C:\Coding\platformio\toolchain\mingw64\bin` (on `PATH`)
- `pio` from the pip `Scripts` directory (on `PATH`)

## Firmware builds

ESP32-S3 (main unit):

```sh
cd firmware/trip-computer
pio run -e esp32s3
```

ESP32-C3 (bench simulator):

```sh
cd firmware/vehicle-simulator
pio run -e esp32c3
```

## Flash

```sh
cd firmware/trip-computer
pio run -e esp32s3 -t upload

cd firmware/vehicle-simulator
pio run -e esp32c3 -t upload
```

USB serial port may need `--upload-port COMx` on Windows.

## Monitor

```sh
cd firmware/trip-computer
pio device monitor -e esp32s3
```

The S3 logs every signal, the averages and the range once per second (-1 means "--"),
plus a `loose wire?` warning while an input looks disconnected.

## Bench simulator console (ESP32-C3)

`pio device monitor -e esp32c3`, then type a command and Enter. It starts in
`scenario highway` (about 13 km/L).

| Command | Effect |
|---|---|
| `ref` | signal check only, 62 km/L: SPD 10 Hz, RPM 20 Hz, INJ 10 Hz / 2 ms (S3 reads 60 km/h, 600 rpm, 2.0 ms) |
| `rpm N`, `speed N`, `inj N` | set rpm, km/h or ms |
| `ill on`, `ill off` | illumination input |
| `scenario idle\|city\|highway\|acceleration\|deceleration\|light\|heavy\|manual` | play a scenario |
| `cut speed\|rpm\|inj`, `restore ...` | simulate or repair a broken wire |
| `status`, `help` | show the current output or the commands |

`light` and `heavy` are traffic at about 7 and 4 km/L. They can also run from the PC (needs pyserial and the C3 monitor closed):

```sh
python scripts/simulate_traffic.py light   # ~7 km/L, gears stretched to 4000-5000 rpm
python scripts/simulate_traffic.py heavy   # ~4 km/L, stop and go up to 30 km/h
```

Ctrl+C stops it and leaves the C3 idling. `--calc` only prints the expected averages.

Both sides use the bench-only scaling in `shared/protocols/BenchProfile.h` and
`src/config/BenchCalibration.h`. Neither is a vehicle calibration.

## Tests (host, no hardware needed)

Domain/shared logic is compiled against the host toolchain with Unity:

```sh
cd firmware/trip-computer
pio test -e native

cd firmware/vehicle-simulator
pio test -e native
```

PlatformIO treats each `test/test_<name>/` directory as a separate test program;
each must define its own `main()` (Unity).

## OLED screen previews

`python scripts/preview_screens.py` (needs Pillow) draws every screen on the PC with
the firmware code and saves PNGs in `hardware/mockups/oled/`.

## CI

`.github/workflows/ci.yml` runs both native test suites on GitHub Actions.

## Generated output

All build artifacts land in `.pio/` (git-ignored). ESP-IDF generates
`sdkconfig`/`sdkconfig.<env>` files that must not be committed; the checked-in
files are `sdkconfig.defaults` per project.
