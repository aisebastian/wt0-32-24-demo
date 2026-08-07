#include "hall_sensor.h"
#include "board_config.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char *TAG = "MT8901";

namespace
{
    constexpr int QUEUE_LENGTH = 8;
    constexpr UBaseType_t TASK_PRIORITY = 5;
    constexpr uint32_t TASK_STACK_SIZE = 2048;

    QueueHandle_t eventQueue = nullptr;
    HallSensorCallback userCallback = nullptr;
    void *userCtx = nullptr;

    void IRAM_ATTR speedIsrHandler(void *)
    {
        const int dir = gpio_get_level((gpio_num_t)HALL_PIN_DIR);
        const int delta = dir ? 1 : -1;

        BaseType_t higherPriorityTaskWoken = pdFALSE;
        xQueueSendFromISR(eventQueue, &delta, &higherPriorityTaskWoken);
        if (higherPriorityTaskWoken)
        {
            portYIELD_FROM_ISR(higherPriorityTaskWoken);
        }
    }

    void workerTask(void *)
    {
        int delta = 0;
        while (true)
        {
            if (xQueueReceive(eventQueue, &delta, portMAX_DELAY) != pdTRUE)
            {
                continue;
            }

            ESP_LOGI(TAG, "msg: %d", delta);
            if (userCallback != nullptr)
            {
                userCallback(delta, userCtx);
            }
        }
    }
}

esp_err_t hallSensorInit(HallSensorCallback callback, void *ctx)
{
    userCallback = callback;
    userCtx = ctx;

    gpio_config_t dirConfig = {};
    dirConfig.pin_bit_mask = 1ULL << HALL_PIN_DIR;
    dirConfig.mode = GPIO_MODE_INPUT;
    dirConfig.pull_up_en = GPIO_PULLUP_ENABLE;
    dirConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    dirConfig.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&dirConfig));

    gpio_config_t speedConfig = {};
    speedConfig.pin_bit_mask = 1ULL << HALL_PIN_SPEED;
    speedConfig.mode = GPIO_MODE_INPUT;
    speedConfig.pull_up_en = GPIO_PULLUP_ENABLE;
    speedConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    speedConfig.intr_type = GPIO_INTR_POSEDGE;
    ESP_ERROR_CHECK(gpio_config(&speedConfig));

    eventQueue = xQueueCreate(QUEUE_LENGTH, sizeof(int));
    if (eventQueue == nullptr)
    {
        return ESP_ERR_NO_MEM;
    }

    ESP_ERROR_CHECK(gpio_isr_handler_add(
        (gpio_num_t)HALL_PIN_SPEED,
        speedIsrHandler,
        nullptr));

    const int dir = gpio_get_level((gpio_num_t)HALL_PIN_DIR);
    ESP_LOGI(TAG, "DIR: %d", dir);

    xTaskCreate(workerTask, "hall_sensor", TASK_STACK_SIZE, nullptr, TASK_PRIORITY, nullptr);
    ESP_LOGI(TAG, "Hall sensor ready (speed=GPIO%d, dir=GPIO%d)", HALL_PIN_SPEED, HALL_PIN_DIR);
    return ESP_OK;
}
