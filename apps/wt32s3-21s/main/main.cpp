#include "board_config.h"
#include "button.h"
#include "demo_state.h"
#include "display.h"
#include "gpio_toggle.h"
#include "hall_sensor.h"
#include "led_ring.h"
#include "motor.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdio.h>

static const char *TAG = "wt32s3-21s";

static constexpr int NUM_SCALE = 4;
static constexpr int NUM_HEIGHT = 8 * NUM_SCALE;

static void renderValueBlock(int y, const char *label, int value)
{
    displayDrawText(24, y, label, DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);

    const int width = displayNumberLargeWidth(value, NUM_SCALE);
    const int x = (LCD_H_RES - width) / 2;
    displayFillRect(x, y + 20, width, NUM_HEIGHT, DISPLAY_COLOR_BLUE);
    displayDrawNumberLarge(x, y + 20, value, NUM_SCALE, DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
}

static void renderHallSection(void)
{
    const int counter = demoStateGetHallCounter();
    const int delta = demoStateGetLastHallDelta();

    renderValueBlock(60, "HALL", counter);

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

    displayFillRect(0, 120, LCD_H_RES, 16, DISPLAY_COLOR_BLUE);
    displayDrawText(180, 120, deltaText, DISPLAY_COLOR_GREEN, DISPLAY_COLOR_BLUE);
}

static void renderButtonSection(void)
{
    const int level = demoStateGetButtonLevel();
    const uint32_t pressCount = demoStateGetButtonPressCount();

    displayDrawText(24, 160, "BUTTON", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);

    const char *stateText = level ? "PRESSED" : "RELEASED";
    const uint16_t stateColor = level ? DISPLAY_COLOR_GREEN : DISPLAY_COLOR_WHITE;
    displayFillRect(0, 180, LCD_H_RES, 16, DISPLAY_COLOR_BLUE);
    displayDrawText(168, 180, stateText, stateColor, DISPLAY_COLOR_BLUE);

    char countText[24];
    snprintf(countText, sizeof(countText), "COUNT: %lu", (unsigned long)pressCount);
    displayFillRect(0, 200, LCD_H_RES, 16, DISPLAY_COLOR_BLUE);
    displayDrawText(156, 200, countText, DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
}

static void renderGpioLegend(void)
{
    displayDrawText(24, 240, "FPC GPIO (DMM)", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(24, 260, "EXT_IO1/G19  0.5s", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(24, 278, "EXT_IO2/G20  1.0s", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(24, 296, "EXT_IO3/G2   2.0s", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(24, 314, "EXT_IO4/G1   3.0s", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(24, 350, "Rotate knob / press btn", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(24, 368, "Btn press = vibrate + LED", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    displayDrawText(24, 386, "Knob turn = LED hue shift", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
}

static void renderUi(void *)
{
    renderHallSection();
    renderButtonSection();
}

static void onHallDelta(int delta, void *)
{
    demoStateAddHallDelta(delta);
    ledRingStepHue(delta);
    ESP_LOGI(TAG, "hall:%d counter:%d", delta, demoStateGetHallCounter());
}

static void onButtonLevel(int level, void *)
{
    demoStateSetButtonLevel(level);
    ESP_LOGI(TAG, "button:%d presses:%lu", level, (unsigned long)demoStateGetButtonPressCount());
    if (level == 1)
    {
        motorVibrate();
        ledRingPulsePress();
    }
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "%s starting", DEMO_PLATFORM);

    demoStateInit();
    demoStateRegisterUiCallback(renderUi, nullptr);

    ESP_ERROR_CHECK(displayInit());
    ESP_ERROR_CHECK(motorInit());
    ESP_ERROR_CHECK(ledRingInit());
    ESP_ERROR_CHECK(gpioToggleInit());

    esp_err_t isrErr = gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
    if (isrErr != ESP_OK && isrErr != ESP_ERR_INVALID_STATE)
    {
        ESP_ERROR_CHECK(isrErr);
    }

    ESP_ERROR_CHECK(hallSensorInit(onHallDelta, nullptr));
    ESP_ERROR_CHECK(buttonInit(onButtonLevel, nullptr));

    displayFill(DISPLAY_COLOR_BLUE);
    displayDrawText(108, 16, "WT32S3-21S DEMO", DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLUE);
    renderGpioLegend();
    renderUi(nullptr);

    ESP_LOGI(TAG, "Demo running — probe FPC GPIO headers with a multimeter");
    while (true)
    {
        demoStateProcessPending();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
