#include "board_config.h"
#include "button.h"
#include "demo_state.h"
#include "display.h"
#include "gpio_toggle.h"
#include "hall_sensor.h"
#include "motor.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdio.h>

static const char *TAG = "wt0-32-24-demo";

static constexpr int NUM_SCALE = 3;
static constexpr int NUM_HEIGHT = 8 * NUM_SCALE;

static void renderValueBlock(int y, const char *label, int value)
{
    displayDrawText(8, y, label, DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);

    const int width = displayNumberLargeWidth(value, NUM_SCALE);
    const int x = (LCD_H_RES - width) / 2;
    displayFillRect(x, y + 14, width, NUM_HEIGHT, DISPLAY_COLOR_BLUE);
    displayDrawNumberLarge(x, y + 14, value, NUM_SCALE, DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
}

static void renderHallSection(void)
{
    const int counter = demoStateGetHallCounter();
    const int delta = demoStateGetLastHallDelta();

    renderValueBlock(28, "HALL", counter);

    const char *deltaText;
    if (delta > 0)
    {
        deltaText = "LAST: +1";
    }
    else if (delta < 0)
    {
        deltaText = "LAST: -1";
    }
    else
    {
        deltaText = "LAST: 0";
    }

    displayFillRect(0, 68, LCD_H_RES, 12, DISPLAY_COLOR_BLUE);
    displayDrawText(56, 68, deltaText, DISPLAY_COLOR_GREEN, DISPLAY_COLOR_BLUE);
}

static void renderButtonSection(void)
{
    const int level = demoStateGetButtonLevel();
    const uint32_t pressCount = demoStateGetButtonPressCount();

    displayDrawText(8, 96, "BUTTON", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);

    const char *stateText = level ? "PRESSED" : "RELEASED";
    const uint16_t stateColor = level ? DISPLAY_COLOR_GREEN : DISPLAY_COLOR_WHITE;
    displayFillRect(0, 110, LCD_H_RES, 12, DISPLAY_COLOR_BLUE);
    displayDrawText(72, 110, stateText, stateColor, DISPLAY_COLOR_BLUE);

    char countText[24];
    snprintf(countText, sizeof(countText), "COUNT: %lu", (unsigned long)pressCount);
    displayFillRect(0, 126, LCD_H_RES, 12, DISPLAY_COLOR_BLUE);
    displayDrawText(56, 126, countText, DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
}

static void renderGpioLegend(void)
{
    displayDrawText(8, 156, "GPIO (DMM)", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(8, 172, "IO1/G2   0.5s", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(8, 186, "IO2/G42  1.0s", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(8, 200, "IO20/G41 2.0s", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(8, 214, "IO19/G40 3.0s", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(8, 236, "Rotate knob / press btn", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(8, 250, "Btn press = vibrate", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
}

static void renderUi(void *)
{
    renderHallSection();
    renderButtonSection();
}

static void onHallDelta(int delta, void *)
{
    demoStateAddHallDelta(delta);
    ESP_LOGI(TAG, "hall:%d counter:%d", delta, demoStateGetHallCounter());
}

static void onButtonLevel(int level, void *)
{
    demoStateSetButtonLevel(level);
    ESP_LOGI(TAG, "button:%d presses:%lu", level, (unsigned long)demoStateGetButtonPressCount());
    if (level == 1)
    {
        motorVibrate();
    }
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "%s starting", DEMO_PLATFORM);

    demoStateInit();
    demoStateRegisterUiCallback(renderUi, nullptr);

    ESP_ERROR_CHECK(displayInit());
    ESP_ERROR_CHECK(motorInit());
    ESP_ERROR_CHECK(gpioToggleInit());

    esp_err_t isrErr = gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
    if (isrErr != ESP_OK && isrErr != ESP_ERR_INVALID_STATE)
    {
        ESP_ERROR_CHECK(isrErr);
    }

    ESP_ERROR_CHECK(hallSensorInit(onHallDelta, nullptr));
    ESP_ERROR_CHECK(buttonInit(onButtonLevel, nullptr));

    displayFill(DISPLAY_COLOR_BLUE);
    displayDrawText(24, 8, "WT0-32-24 DEMO", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    renderGpioLegend();
    renderUi(nullptr);

    ESP_LOGI(TAG, "Demo running — probe GPIO headers with a multimeter");
    while (true)
    {
        demoStateProcessPending();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
