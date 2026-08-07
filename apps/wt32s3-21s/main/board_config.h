#pragma once

#define DEMO_PLATFORM "ESP32-WT32S3-21S-Demo"

// ST7701S 480x480 RGB — see docs/WT32S3-21S datasheet Tab.1
#define LCD_SPI_CS   21
#define LCD_SPI_SCLK 47
#define LCD_SPI_MOSI 41

#define LCD_RGB_PCLK 45
#define LCD_RGB_DE   39
#define LCD_RGB_VS   48
#define LCD_RGB_HS   40

#define LCD_RGB_D0  47
#define LCD_RGB_D1  41
#define LCD_RGB_D2  0
#define LCD_RGB_D3  42
#define LCD_RGB_D4  14
#define LCD_RGB_D5  8
#define LCD_RGB_D6  13
#define LCD_RGB_D7  18
#define LCD_RGB_D8  12
#define LCD_RGB_D9  11
#define LCD_RGB_D10 17
#define LCD_RGB_D11 10
#define LCD_RGB_D12 16
#define LCD_RGB_D13 9
#define LCD_RGB_D14 15
#define LCD_RGB_D15 46

#define LCD_PIN_BL 38

#define LCD_H_RES 480
#define LCD_V_RES 480

// MT8901 hall encoder — SP1=speed, SP2=direction (reuses touch I2C pins)
#define HALL_PIN_SPEED 5
#define HALL_PIN_DIR   6

// SW1 — pull-up, active low when pressed
#define BUTTON_PIN 3

// M1 haptic motor (reuses touch INT pin)
#define MOTOR_PIN 7

// 13x WS2812-style LEDs on single-wire bus
#define LED_RING_PIN   4
#define LED_RING_COUNT 13

// FPC connector EXT_IO pins (see docs/pinout.txt)
#define GPIO_EXT_IO1 19
#define GPIO_EXT_IO2 20
#define GPIO_EXT_IO3 2
#define GPIO_EXT_IO4 1
