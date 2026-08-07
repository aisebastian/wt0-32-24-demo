#include "button.h"
#include "board_config.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "button";

namespace
{
    constexpr int QUEUE_LENGTH = 4;
    constexpr UBaseType_t TASK_PRIORITY = 5;
    constexpr uint32_t TASK_STACK_SIZE = 2048;
    constexpr int64_t DEBOUNCE_MS = 50;

    QueueHandle_t eventQueue = nullptr;
    ButtonCallback userCallback = nullptr;
    void *userCtx = nullptr;
    int lastReportedLevel = 0;
    TickType_t lastEdgeTick = 0;

    void IRAM_ATTR buttonIsrHandler(void *)
    {
        BaseType_t higherPriorityTaskWoken = pdFALSE;
        const uint8_t event = 1;
        xQueueSendFromISR(eventQueue, &event, &higherPriorityTaskWoken);
        if (higherPriorityTaskWoken)
        {
            portYIELD_FROM_ISR(higherPriorityTaskWoken);
        }
    }

    void workerTask(void *)
    {
        uint8_t event = 0;
        while (true)
        {
            if (xQueueReceive(eventQueue, &event, portMAX_DELAY) != pdTRUE)
            {
                continue;
            }

            vTaskDelay(pdMS_TO_TICKS(30));

            // Hardware is active-low; report 1 when pressed.
            const int rawLevel = gpio_get_level((gpio_num_t)BUTTON_PIN);
            const int level = rawLevel ? 0 : 1;

            const TickType_t nowTick = xTaskGetTickCount();
            if (level == lastReportedLevel)
            {
                continue;
            }

            if ((nowTick - lastEdgeTick) < pdMS_TO_TICKS(DEBOUNCE_MS))
            {
                continue;
            }
            lastEdgeTick = nowTick;
            lastReportedLevel = level;

            ESP_LOGI(TAG, "button level:%d", level);
            if (userCallback != nullptr)
            {
                userCallback(level, userCtx);
            }
        }
    }
}

esp_err_t buttonInit(ButtonCallback callback, void *ctx)
{
    userCallback = callback;
    userCtx = ctx;

    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << BUTTON_PIN;
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = GPIO_PULLUP_ENABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_ANYEDGE;
    ESP_ERROR_CHECK(gpio_config(&config));

    const int rawLevel = gpio_get_level((gpio_num_t)BUTTON_PIN);
    lastReportedLevel = rawLevel ? 0 : 1;

    eventQueue = xQueueCreate(QUEUE_LENGTH, sizeof(uint8_t));
    if (eventQueue == nullptr)
    {
        return ESP_ERR_NO_MEM;
    }

    ESP_ERROR_CHECK(gpio_isr_handler_add(
        (gpio_num_t)BUTTON_PIN,
        buttonIsrHandler,
        nullptr));

    xTaskCreate(workerTask, "button", TASK_STACK_SIZE, nullptr, TASK_PRIORITY, nullptr);
    ESP_LOGI(TAG, "Button ready (GPIO%d, active low)", BUTTON_PIN);
    return ESP_OK;
}
