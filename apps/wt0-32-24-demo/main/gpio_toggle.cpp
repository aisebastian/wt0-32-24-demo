#include "gpio_toggle.h"
#include "board_config.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "gpio_toggle";

namespace
{
    struct TogglePin
    {
        int gpio;
        uint32_t toggleIntervalMs;
        TickType_t lastToggleTick;
        int level;
    };

    // Level changes every 0.5 s, 1 s, 2 s, 3 s (measure with a multimeter).
    TogglePin togglePins[] = {
        {GPIO_IO1, 500, 0, 0},
        {GPIO_IO2, 1000, 0, 0},
        {GPIO_IO20, 2000, 0, 0},
        {GPIO_IO19, 3000, 0, 0},
    };

    constexpr size_t PIN_COUNT = sizeof(togglePins) / sizeof(togglePins[0]);
    constexpr uint32_t TASK_TICK_MS = 50;

    void toggleTask(void *)
    {
        const TickType_t startTick = xTaskGetTickCount();
        for (size_t i = 0; i < PIN_COUNT; i++)
        {
            togglePins[i].lastToggleTick = startTick;
        }

        while (true)
        {
            const TickType_t nowTick = xTaskGetTickCount();

            for (size_t i = 0; i < PIN_COUNT; i++)
            {
                TogglePin &pin = togglePins[i];
                const TickType_t elapsedMs = (nowTick - pin.lastToggleTick) * portTICK_PERIOD_MS;
                if (elapsedMs < pin.toggleIntervalMs)
                {
                    continue;
                }

                pin.level = pin.level ? 0 : 1;
                gpio_set_level((gpio_num_t)pin.gpio, pin.level);
                pin.lastToggleTick = nowTick;
            }

            vTaskDelay(pdMS_TO_TICKS(TASK_TICK_MS));
        }
    }
}

esp_err_t gpioToggleInit(void)
{
    uint64_t pinMask = 0;
    for (size_t i = 0; i < PIN_COUNT; i++)
    {
        pinMask |= 1ULL << togglePins[i].gpio;
    }

    gpio_config_t config = {};
    config.pin_bit_mask = pinMask;
    config.mode = GPIO_MODE_OUTPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&config));

    for (size_t i = 0; i < PIN_COUNT; i++)
    {
        ESP_ERROR_CHECK(gpio_set_level((gpio_num_t)togglePins[i].gpio, 0));
    }

    xTaskCreate(toggleTask, "gpio_toggle", 2048, nullptr, 4, nullptr);

    ESP_LOGI(
        TAG,
        "GPIO toggle ready: IO1/GPIO%d=0.5s IO2/GPIO%d=1s IO20/GPIO%d=2s IO19/GPIO%d=3s",
        GPIO_IO1,
        GPIO_IO2,
        GPIO_IO20,
        GPIO_IO19);
    return ESP_OK;
}
