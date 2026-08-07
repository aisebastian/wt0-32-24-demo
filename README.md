# ESP32 Round DIY Thermostat

Open-source ESP-IDF firmware for round ESP32 HMI boards. Each app under `apps/` targets a specific board and includes a demo that exercises on-board peripherals.

## WT0-32-24 (ESP32-S2)

Demo for the **ESP32-S2 WT0-32-24** board (WT240BQZ006L LCD panel). Exercises LCD, hall encoder, button, haptic motor, and four GPIO header pins.

![WT0-32-24 board (WT-0-32-24 V1.0)](apps/wt0-32-24-demo/docs/board.jpg)

![Demo firmware running on the WT0-32-24](apps/wt0-32-24-demo/docs/running-board.jpeg)

## Hardware

| Feature | Pin(s) | Demo behavior |
|---------|--------|---------------|
| LCD (ST7789) | SPI — see `apps/wt0-32-24-demo/docs/` | Live hall / button status |
| Hall encoder (MT8901) | GPIO 16 (speed), 17 (dir) | Counter + last delta on screen |
| Power button (SW1) | GPIO 7 | PRESSED/RELEASED + press count; vibrates on press |
| Haptic motor (M1) | GPIO 18 | Short pulse on button press |
| Header IO1 | GPIO 2 | Toggles every **0.5 s** |
| Header IO2 | GPIO 42 | Toggles every **1.0 s** |
| Header IO20 | GPIO 41 | Toggles every **2.0 s** |
| Header IO19 | GPIO 40 | Toggles every **3.0 s** |

See [`apps/wt0-32-24-demo/docs/pinout.txt`](apps/wt0-32-24-demo/docs/pinout.txt) for the header pin map.

## Prerequisites

- [Docker](https://docs.docker.com/get-docker/) (recommended — builds use the official ESP-IDF container)
- USB serial access to the board (`dialout` group on Linux)

## WT32S3-21S (ESP32-S3)

Demo for the **WT32S3-21S** board (SKU **ZX2D10GE01R-W4848#B**) — 480×480 ST7701S RGB panel, hall encoder, button, haptic motor, WS2812 LED ring, and FPC GPIO headers.

| Feature | Pin(s) | Demo behavior |
|---------|--------|---------------|
| LCD (ST7701S RGB) | See `apps/wt32s3-21s/docs/` | Live hall / button status |
| Hall encoder (MT8901) | GPIO 5 (speed), 6 (dir) | Counter + last delta on screen |
| Button (SW1) | GPIO 3 | PRESSED/RELEASED + press count; vibrates on press |
| Haptic motor (M1) | GPIO 7 | Short pulse on button press |
| LED ring (13× WS2812) | GPIO 4 | Hue shifts on knob turn; green flash on press |
| FPC EXT_IO1 | GPIO 19 | Toggles every **0.5 s** |
| FPC EXT_IO2 | GPIO 20 | Toggles every **1.0 s** |
| FPC EXT_IO3 | GPIO 2 | Toggles every **2.0 s** |
| FPC EXT_IO4 | GPIO 1 | Toggles every **3.0 s** |

See [`apps/wt32s3-21s/docs/pinout.txt`](apps/wt32s3-21s/docs/pinout.txt) for the FPC pin map.

## Quick start

```bash
# Build the Docker image (first time only)
./idf.sh build-image

# WT0-32-24 (ESP32-S2) — default app
./idf.sh set-target esp32s2
./idf.sh build
ESPPORT=/dev/ttyACM2 ./idf.sh flash-monitor

# WT32S3-21S (ESP32-S3)
./idf.sh wt32s3-21s set-target esp32s3
./idf.sh wt32s3-21s build
ESPPORT=/dev/ttyACM0 ./idf.sh wt32s3-21s flash-monitor
```

Pass the app name as the first argument, or set `IDF_APP`. `./idf.sh build` defaults to `wt0-32-24-demo`.

Build output (per app):

- `build/apps/<app>/` — ESP-IDF build tree
- `build/out/<app>/<app>.bin` — distributable firmware binary

## Commands

| Command | Description |
|---------|-------------|
| `./idf.sh build-image` | Build the ESP-IDF Docker image |
| `./idf.sh set-target esp32s2` | Set the ESP-IDF target (first time) |
| `./idf.sh build` | Compile firmware |
| `./idf.sh flash` | Flash firmware |
| `./idf.sh monitor` | Serial monitor |
| `./idf.sh flash-monitor` | Flash then monitor |
| `./idf.sh menuconfig` | Open ESP-IDF menuconfig |
| `./idf.sh clean` | Remove build artifacts |
| `./idf.sh clean --full` | Also remove sdkconfig and managed components |
| `./idf.sh shell` | Interactive shell inside the container |

Environment variables:

| Variable | Default | Purpose |
|----------|---------|---------|
| `ESPPORT` | `/dev/ttyUSB0` | Serial port for flash/monitor |
| `IDF_APP` | `wt0-32-24-demo` | App name under `apps/` |
| `IDF_IMAGE` | `wt0-32-24-idf:v5.3.2` | Docker image tag |
| `IDF_VERSION` | `v5.3.2` | ESP-IDF version for Docker build |

## Project layout

```
esp32-round-diy-thermostat/
├── idf.sh                 # Build/flash wrapper (Docker + idf.py)
├── Dockerfile             # ESP-IDF build environment
├── docker-compose.yml
├── cmake/
│   └── export_firmware.cmake
└── apps/
    ├── wt0-32-24-demo/    # ESP32-S2 demo firmware
    └── wt32s3-21s/        # ESP32-S3 demo firmware
```

## License

See [LICENSE](LICENSE).
