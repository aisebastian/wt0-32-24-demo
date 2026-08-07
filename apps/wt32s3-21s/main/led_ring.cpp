#include "led_ring.h"
#include "board_config.h"

#include "esp_log.h"
#include "led_strip.h"

static const char *TAG = "led_ring";

static led_strip_handle_t strip = nullptr;
static uint16_t hue = 0;

static void hsvToRgb(uint16_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b)
{
    const uint8_t region = h / 43;
    const uint8_t remainder = (h - (region * 43)) * 6;

    const uint8_t p = (v * (255 - s)) >> 8;
    const uint8_t q = (v * (255 - ((s * remainder) >> 8))) >> 8;
    const uint8_t t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;

    switch (region)
    {
    case 0:
        *r = v;
        *g = t;
        *b = p;
        break;
    case 1:
        *r = q;
        *g = v;
        *b = p;
        break;
    case 2:
        *r = p;
        *g = v;
        *b = t;
        break;
    case 3:
        *r = p;
        *g = q;
        *b = v;
        break;
    case 4:
        *r = t;
        *g = p;
        *b = v;
        break;
    default:
        *r = v;
        *g = p;
        *b = q;
        break;
    }
}

static void applyHue(void)
{
    if (strip == nullptr)
    {
        return;
    }

    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    hsvToRgb(hue % 256, 255, 255, &r, &g, &b);

    for (int i = 0; i < LED_RING_COUNT; i++)
    {
        ESP_ERROR_CHECK(led_strip_set_pixel(strip, i, r, g, b));
    }
    ESP_ERROR_CHECK(led_strip_refresh(strip));
}

esp_err_t ledRingInit(void)
{
    led_strip_config_t stripConfig = {};
    stripConfig.strip_gpio_num = LED_RING_PIN;
    stripConfig.max_leds = LED_RING_COUNT;
    stripConfig.led_model = LED_MODEL_WS2812;
    stripConfig.led_pixel_format = LED_PIXEL_FORMAT_GRB;

    led_strip_rmt_config_t rmtConfig = {};
    rmtConfig.clk_src = RMT_CLK_SRC_DEFAULT;
    rmtConfig.resolution_hz = 10 * 1000 * 1000;

    ESP_ERROR_CHECK(led_strip_new_rmt_device(&stripConfig, &rmtConfig, &strip));
    ESP_ERROR_CHECK(led_strip_clear(strip));

    hue = 0;
    applyHue();

    ESP_LOGI(TAG, "LED ring ready (%d pixels on GPIO%d)", LED_RING_COUNT, LED_RING_PIN);
    return ESP_OK;
}

void ledRingStepHue(int delta)
{
    if (delta > 0)
    {
        hue = static_cast<uint16_t>(hue + 8);
    }
    else if (delta < 0)
    {
        hue = static_cast<uint16_t>(hue + 256 - 8);
    }
    applyHue();
}

void ledRingPulsePress(void)
{
    if (strip == nullptr)
    {
        return;
    }

    for (int i = 0; i < LED_RING_COUNT; i++)
    {
        ESP_ERROR_CHECK(led_strip_set_pixel(strip, i, 0, 255, 0));
    }
    ESP_ERROR_CHECK(led_strip_refresh(strip));
}
