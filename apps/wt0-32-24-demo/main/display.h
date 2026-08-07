#pragma once

#include "esp_err.h"

#include <stdint.h>

esp_err_t displayInit(void);
void displayFill(uint16_t color);
void displayFillRect(int x, int y, int w, int h, uint16_t color);
void displayDrawText(int x, int y, const char *text, uint16_t color, uint16_t bgColor);
void displayDrawNumber(int x, int y, int value, uint16_t color, uint16_t bgColor);
void displayDrawNumberLarge(int x, int y, int value, int scale, uint16_t color, uint16_t bgColor);
int displayNumberLargeWidth(int value, int scale);

extern const uint16_t DISPLAY_COLOR_BLACK;
extern const uint16_t DISPLAY_COLOR_WHITE;
extern const uint16_t DISPLAY_COLOR_BLUE;
extern const uint16_t DISPLAY_COLOR_GREEN;
