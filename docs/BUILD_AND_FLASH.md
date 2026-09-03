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

## CI

`.github/workflows/ci.yml` runs both native test suites on GitHub Actions.

## Generated output

All build artifacts land in `.pio/` (git-ignored). ESP-IDF generates
`sdkconfig`/`sdkconfig.<env>` files that must not be committed; the checked-in
files are `sdkconfig.defaults` per project.