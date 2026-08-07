# WT0-32-24 Demo

Hardware demo firmware for the ESP32-S2 WT0-32-24 board (WT240BQZ006L panel). Exercises every on-board peripheral so you can verify wiring with a multimeter and the LCD.

## Hardware exercised

| Feature | Pin(s) | Demo behavior |
|---------|--------|---------------|
| LCD (ST7789) | SPI — see `docs/` | Live hall / button status |
| Hall encoder (MT8901) | GPIO 16 (speed), 17 (dir) | Counter + last delta on screen |
| Power button (SW1) | GPIO 7 | PRESSED/RELEASED + press count; vibrates motor on press |
| Haptic motor (M1) | GPIO 18 | Short pulse on button press |
| Header IO1 | GPIO 2 | Toggles every **0.5 s** |
| Header IO2 | GPIO 42 | Toggles every **1.0 s** |
| Header IO20 | GPIO 41 | Toggles every **2.0 s** |
| Header IO19 | GPIO 40 | Toggles every **3.0 s** |

See `docs/pinout.txt` and `docs/schematic.jpg` for the full pin map.

## Build and flash

From the repo root:

```bash
./idf.sh set-target esp32s2   # first time only
./idf.sh build
ESPPORT=/dev/ttyACM2 ./idf.sh flash-monitor
```

## Expected result

- Blue screen titled **WT0-32-24 DEMO**
- **HALL** counter updates when you rotate the knob; **LAST: +1 / -1** shows direction
- **BUTTON** shows PRESSED/RELEASED; **COUNT** increments; device vibrates on each press
- GPIO header pins toggle at 0.5 s, 1 s, 2 s, and 3 s — use a multimeter to identify each pin

If the screen stays blank or garbled, the panel may use GC9A01 instead of ST7789. Adjust `display.cpp` accordingly.
