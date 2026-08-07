#pragma once

#define DEMO_PLATFORM "ESP32-WT0-32-24-Demo"

// WT240BQZ006L on CN2 — 4-wire SPI (see docs/schematic.jpg)
#define LCD_PIN_MOSI 33
#define LCD_PIN_SCLK 14
#define LCD_PIN_CS   34
#define LCD_PIN_DC   13
#define LCD_PIN_RST  21
#define LCD_PIN_BL   35

#define LCD_H_RES 240
#define LCD_V_RES 320

// MT8901 on U3 — SP1=speed, SP2=direction (see docs/schematic.jpg)
#define HALL_PIN_SPEED 16
#define HALL_PIN_DIR   17

// SW1 / PWR_BTN on ESP_IO7 (see docs/schematic.jpg)
#define BUTTON_PIN 7

// M1 haptic motor via Q2 on ESP_IO18 (see docs/schematic.jpg)
#define MOTOR_PIN 18

// External GPIO headers (see docs/pinout.txt)
#define GPIO_IO1  2
#define GPIO_IO2  42
#define GPIO_IO20 41
#define GPIO_IO19 40
