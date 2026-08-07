# WT32S3-21S Demo

ESP-IDF demo for the **WT32S3-21S** board (SKU **ZX2D10GE01R-W4848#B**) — 480×480 round IPS panel, hall rotary encoder, button, haptic motor, WS2812 LED ring, and FPC GPIO headers.

## Hardware exercised

| Feature | Pin(s) | Demo behavior |
|---------|--------|---------------|
| LCD (ST7701S RGB) | See `docs/` datasheet Tab.1 | Live hall / button status |
| Hall encoder (MT8901) | GPIO 5 (speed), 6 (dir) | Counter + last delta on screen |
| Button (SW1) | GPIO 3 | PRESSED/RELEASED + press count; vibrates on press |
| Haptic motor (M1) | GPIO 7 | Short pulse on button press |
| LED ring (13× WS2812) | GPIO 4 | Hue shifts on knob turn; green flash on press |
| FPC EXT_IO1 | GPIO 19 | Toggles every **0.5 s** |
| FPC EXT_IO2 | GPIO 20 | Toggles every **1.0 s** |
| FPC EXT_IO3 | GPIO 2 | Toggles every **2.0 s** |
| FPC EXT_IO4 | GPIO 1 | Toggles every **3.0 s** |

See [`docs/pinout.txt`](docs/pinout.txt) for the FPC pin map.

## Build and flash

From the repo root:

```bash
./idf.sh build-image   # first time only
./idf.sh wt32s3-21s set-target esp32s3
./idf.sh wt32s3-21s build
ESPPORT=/dev/ttyACM0 ./idf.sh wt32s3-21s flash-monitor
```

Build output: `build/out/wt32s3-21s/wt32s3-21s.bin`
