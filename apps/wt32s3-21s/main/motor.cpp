#include "motor.h"
#include "board_config.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "motor";

static constexpr uint32_t VIBRATE_MS = 20;

esp_err_t motorInit(void)
{
    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << MOTOR_PIN;
    config.mode = GPIO_MODE_OUTPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&config));
    ESP_ERROR_CHECK(gpio_set_level((gpio_num_t)MOTOR_PIN, 0));

    ESP_LOGI(TAG, "Motor ready (GPIO%d)", MOTOR_PIN);
    return ESP_OK;
}

void motorVibrate(void)
{
    ESP_ERROR_CHECK(gpio_set_level((gpio_num_t)MOTOR_PIN, 1));
    vTaskDelay(pdMS_TO_TICKS(VIBRATE_MS));
    ESP_ERROR_CHECK(gpio_set_level((gpio_num_t)MOTOR_PIN, 0));
}
