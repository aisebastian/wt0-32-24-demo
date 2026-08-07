# ESP32 Round DIY Thermostat

Open-source ESP-IDF firmware for round ESP32 HMI boards. Each app under `apps/` targets a specific board and includes a demo that exercises on-board peripherals — LCD, hall encoder, button, haptic motor, and breakout GPIO — so you can verify wiring with the display and a multimeter.

| | **WT0-32-24** | **WT32S3-21S** |
|---|---|---|
| App | [`apps/wt0-32-24-demo/`](apps/wt0-32-24-demo/) | [`apps/wt32s3-21s/`](apps/wt32s3-21s/) |
| MCU | ESP32-S2 | ESP32-S3 (WROVER N16R8) |
| Display | 240×320 ST7789 SPI | 480×480 ST7701S RGB |
| LED ring | — | 13× WS2812 on GPIO 4 |
| ESP-IDF target | `esp32s2` | `esp32s3` |

---

## WT0-32-24 (ESP32-S2)

Demo for the **WT0-32-24** board (WT-0-32-24 V1.0) with **WT240BQZ006L** LCD panel.

![WT0-32-24 board (WT-0-32-24 V1.0)](apps/wt0-32-24-demo/docs/board.jpg)

![Demo firmware running on the WT0-32-24](apps/wt0-32-24-demo/docs/running-board.jpeg)

### Hardware

| Feature | Pin(s) | Demo behavior |
|---------|--------|---------------|
| LCD (ST7789) | SPI — see [`apps/wt0-32-24-demo/docs/`](apps/wt0-32-24-demo/docs/) | Live hall / button status |
| Hall encoder (MT8901) | GPIO 16 (speed), 17 (dir) | Counter + last delta on screen |
| Power button (SW1) | GPIO 7 | PRESSED/RELEASED + press count; vibrates on press |
| Haptic motor (M1) | GPIO 18 | Short pulse on button press |
| Header IO1 | GPIO 2 | Toggles every **0.5 s** |
| Header IO2 | GPIO 42 | Toggles every **1.0 s** |
| Header IO20 | GPIO 41 | Toggles every **2.0 s** |
| Header IO19 | GPIO 40 | Toggles every **3.0 s** |

Pin map: [`apps/wt0-32-24-demo/docs/pinout.txt`](apps/wt0-32-24-demo/docs/pinout.txt)

### Build and flash

```bash
./idf.sh build-image          # first time only
./idf.sh set-target esp32s2   # first time only
./idf.sh build
ESPPORT=/dev/ttyACM2 ./idf.sh flash-monitor
```

Expected: blue screen titled **WT0-32-24 DEMO**, hall counter and button status updating, GPIO headers toggling at 0.5 / 1 / 2 / 3 s.

---

## WT32S3-21S (ESP32-S3)

Demo for the **WT32S3-21S** board (SKU **ZX2D10GE01R-W4848#B**) — round 480×480 IPS panel, hall rotary encoder, button, haptic motor, WS2812 LED ring, and FPC GPIO headers.

![WT32S3-21S board (factory firmware)](apps/wt32s3-21s/docs/board-default-firmware.jpeg)

![Demo firmware running on the WT32S3-21S](apps/wt32s3-21s/docs/board_with_demo_firmware.jpeg)

### Hardware

| Feature | Pin(s) | Demo behavior |
|---------|--------|---------------|
| LCD (ST7701S RGB) | See [`apps/wt32s3-21s/docs/`](apps/wt32s3-21s/docs/) datasheet Tab.1 | Live hall / button status |
| Hall encoder (MT8901) | GPIO 5 (speed), 6 (dir) | Counter + last delta on screen |
| Button (SW1) | GPIO 3 | PRESSED/RELEASED + press count; vibrates on press |
| Haptic motor (M1) | GPIO 7 | Short pulse on button press |
| LED ring (13× WS2812) | GPIO 4 | Full-brightness hue on knob turn; green flash on press |
| FPC EXT_IO1 | GPIO 19 | Toggles every **0.5 s** |
| FPC EXT_IO2 | GPIO 20 | Toggles every **1.0 s** |
| FPC EXT_IO3 | GPIO 2 | Toggles every **2.0 s** |
| FPC EXT_IO4 | GPIO 1 | Toggles every **3.0 s** |

Pin map: [`apps/wt32s3-21s/docs/pinout.txt`](apps/wt32s3-21s/docs/pinout.txt) · Schematic and datasheet in [`apps/wt32s3-21s/docs/`](apps/wt32s3-21s/docs/)

### Build and flash

```bash
./idf.sh build-image                    # first time only
./idf.sh wt32s3-21s set-target esp32s3  # first time only
./idf.sh wt32s3-21s build
ESPPORT=/dev/ttyACM3 ./idf.sh wt32s3-21s flash-monitor
```

Expected: blue screen titled **WT32S3-21S DEMO**, LED ring responding to knob and button, FPC GPIO headers toggling at 0.5 / 1 / 2 / 3 s.

---

## Build system

Pass the app name as the first argument to `idf.sh`, or set `IDF_APP`. Omitting the app name defaults to `wt0-32-24-demo`.

```bash
./idf.sh wt32s3-21s build    # build a specific app
IDF_APP=wt32s3-21s ./idf.sh build
```

Build output (per app):

- `build/apps/<app>/` — ESP-IDF build tree
- `build/out/<app>/<app>.bin` — distributable firmware binary

### Prerequisites

- [Docker](https://docs.docker.com/get-docker/) (recommended — builds use ESP-IDF v5.3.2 in a container)
- USB serial access to the board (`dialout` group on Linux)

### Commands

| Command | Description |
|---------|-------------|
| `./idf.sh build-image` | Build the ESP-IDF Docker image |
| `./idf.sh [app] set-target <chip>` | Set target (`esp32s2` or `esp32s3`) |
| `./idf.sh [app] build` | Compile firmware |
| `./idf.sh [app] flash` | Flash firmware |
| `./idf.sh [app] monitor` | Serial monitor |
| `./idf.sh [app] flash-monitor` | Flash then monitor |
| `./idf.sh [app] menuconfig` | Open ESP-IDF menuconfig |
| `./idf.sh [app] clean` | Remove build artifacts |
| `./idf.sh [app] clean --full` | Also remove sdkconfig and managed components |
| `./idf.sh [app] shell` | Interactive shell inside the container |

### Environment variables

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
    ├── wt0-32-24-demo/    # ESP32-S2 demo
    └── wt32s3-21s/        # ESP32-S3 demo
```

## License

See [LICENSE](LICENSE).
