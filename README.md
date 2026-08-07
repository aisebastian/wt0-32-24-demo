# WT0-32-24

Open-source ESP-IDF firmware for the **ESP32-S2 WT0-32-24** board (WT240BQZ006L LCD panel).

The included demo exercises every on-board peripheral — LCD, hall encoder, button, haptic motor, and the four GPIO header pins — so you can verify wiring with a multimeter and the display.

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

## Quick start

```bash
# Build the Docker image (first time only)
./idf.sh build-image

# Configure target and build
./idf.sh set-target esp32s2
./idf.sh build

# Flash and monitor (set your serial port)
ESPPORT=/dev/ttyACM2 ./idf.sh flash-monitor
```

The app name is optional — this repo contains a single firmware app, so `./idf.sh build` defaults to `wt0-32-24-demo`.

Build output:

- `build/apps/wt0-32-24-demo/` — ESP-IDF build tree
- `build/out/wt0-32-24-demo/wt0-32-24-demo.bin` — distributable firmware binary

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
wt0-32-24/
├── idf.sh                 # Build/flash wrapper (Docker + idf.py)
├── Dockerfile             # ESP-IDF build environment
├── docker-compose.yml
├── cmake/
│   └── export_firmware.cmake
└── apps/
    └── wt0-32-24-demo/    # Demo firmware
        ├── docs/          # Pinout, logs, schematic
        └── main/          # Application source
```

## License

See [LICENSE](LICENSE).
