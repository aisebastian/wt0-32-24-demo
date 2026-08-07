#include "display.h"
#include "board_config.h"

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"

#include <stdio.h>
#include <string.h>

static const char *TAG = "display";

static esp_lcd_panel_io_handle_t panelIo = nullptr;
static esp_lcd_panel_handle_t panel = nullptr;

static constexpr uint16_t RGB565(uint8_t r, uint8_t g, uint8_t b)
{
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

const uint16_t DISPLAY_COLOR_BLACK = RGB565(0, 0, 0);
const uint16_t DISPLAY_COLOR_WHITE = RGB565(255, 255, 255);
// const uint16_t DISPLAY_COLOR_BLUE = RGB565(0, 40, 120);
const uint16_t DISPLAY_COLOR_BLUE = RGB565(0, 0, 255);
const uint16_t DISPLAY_COLOR_GREEN = RGB565(0, 200, 80);

static void setBacklight(uint8_t percent)
{
    if (percent > 100)
    {
        percent = 100;
    }

    const uint32_t duty = (percent * 255) / 100;

    ledc_timer_config_t timerConfig = {};
    timerConfig.speed_mode = LEDC_LOW_SPEED_MODE;
    timerConfig.timer_num = LEDC_TIMER_0;
    timerConfig.duty_resolution = LEDC_TIMER_8_BIT;
    timerConfig.freq_hz = 5000;
    timerConfig.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timerConfig));

    ledc_channel_config_t channelConfig = {};
    channelConfig.gpio_num = LCD_PIN_BL;
    channelConfig.speed_mode = LEDC_LOW_SPEED_MODE;
    channelConfig.channel = LEDC_CHANNEL_0;
    channelConfig.intr_type = LEDC_INTR_DISABLE;
    channelConfig.timer_sel = LEDC_TIMER_0;
    channelConfig.duty = duty;
    channelConfig.hpoint = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&channelConfig));
}

static const uint8_t FONT8X8[][8] = {
    {0x3C, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x66, 0x00},
    {0x7C, 0x66, 0x66, 0x7C, 0x66, 0x66, 0x7C, 0x00},
    {0x3C, 0x66, 0x60, 0x60, 0x60, 0x66, 0x3C, 0x00},
    {0x78, 0x6C, 0x66, 0x66, 0x66, 0x6C, 0x78, 0x00},
    {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x7E, 0x00},
    {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x60, 0x00},
    {0x3C, 0x66, 0x60, 0x6E, 0x66, 0x66, 0x3C, 0x00},
    {0x66, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x66, 0x00},
    {0x3C, 0x18, 0x18, 0x18, 0x18, 0x18, 0x3C, 0x00},
    {0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x6C, 0x38, 0x00},
    {0x66, 0x6C, 0x78, 0x70, 0x78, 0x6C, 0x66, 0x00},
    {0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x7E, 0x00},
    {0x63, 0x77, 0x7F, 0x6B, 0x63, 0x63, 0x63, 0x00},
    {0x66, 0x76, 0x7E, 0x7E, 0x6E, 0x66, 0x66, 0x00},
    {0x3C, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00},
    {0x7C, 0x66, 0x66, 0x7C, 0x60, 0x60, 0x60, 0x00},
    {0x3C, 0x66, 0x66, 0x66, 0x6A, 0x6C, 0x36, 0x00},
    {0x7C, 0x66, 0x66, 0x7C, 0x78, 0x6C, 0x66, 0x00},
    {0x3C, 0x66, 0x60, 0x3C, 0x06, 0x66, 0x3C, 0x00},
    {0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00},
    {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00},
    {0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x18, 0x00},
    {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00},
    {0x66, 0x66, 0x3C, 0x18, 0x3C, 0x66, 0x66, 0x00},
    {0x66, 0x66, 0x66, 0x3C, 0x18, 0x18, 0x18, 0x00},
    {0x7E, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x7E, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00},
    {0x3C, 0x66, 0x6E, 0x76, 0x66, 0x66, 0x3C, 0x00},
    {0x18, 0x38, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00},
    {0x3C, 0x66, 0x06, 0x1C, 0x30, 0x60, 0x7E, 0x00},
    {0x3C, 0x66, 0x06, 0x1C, 0x06, 0x66, 0x3C, 0x00},
    {0x1C, 0x3C, 0x6C, 0x7C, 0x0C, 0x0C, 0x1E, 0x00},
    {0x7E, 0x60, 0x7C, 0x06, 0x06, 0x66, 0x3C, 0x00},
    {0x3C, 0x60, 0x60, 0x7C, 0x66, 0x66, 0x3C, 0x00},
    {0x7E, 0x06, 0x0C, 0x18, 0x30, 0x30, 0x30, 0x00},
    {0x3C, 0x66, 0x66, 0x3C, 0x66, 0x66, 0x3C, 0x00},
    {0x3C, 0x66, 0x66, 0x3E, 0x06, 0x0C, 0x38, 0x00},
    {0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00, 0x00},
};

static int glyphIndex(char c)
{
    if (c >= 'A' && c <= 'Z')
    {
        return c - 'A';
    }
    if (c >= 'a' && c <= 'z')
    {
        return c - 'a';
    }
    if (c >= '0' && c <= '9')
    {
        return 28 + (c - '0');
    }
    if (c == ' ')
    {
        return 26;
    }
    if (c == ':')
    {
        return 27;
    }
    if (c == '-')
    {
        return 38;
    }
    return 26;
}

esp_err_t displayInit(void)
{
    spi_bus_config_t busConfig = {};
    busConfig.sclk_io_num = LCD_PIN_SCLK;
    busConfig.mosi_io_num = LCD_PIN_MOSI;
    busConfig.miso_io_num = GPIO_NUM_NC;
    busConfig.quadwp_io_num = GPIO_NUM_NC;
    busConfig.quadhd_io_num = GPIO_NUM_NC;
    busConfig.max_transfer_sz = LCD_H_RES * 16 * sizeof(uint16_t);

    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI2_HOST, &busConfig, SPI_DMA_CH_AUTO), TAG, "spi bus init failed");

    esp_lcd_panel_io_spi_config_t ioConfig = {};
    ioConfig.cs_gpio_num = LCD_PIN_CS;
    ioConfig.dc_gpio_num = LCD_PIN_DC;
    ioConfig.spi_mode = 0;
    ioConfig.pclk_hz = 40 * 1000 * 1000;
    ioConfig.trans_queue_depth = 10;
    ioConfig.lcd_cmd_bits = 8;
    ioConfig.lcd_param_bits = 8;

    ESP_RETURN_ON_ERROR(
        esp_lcd_new_panel_io_spi(static_cast<esp_lcd_spi_bus_handle_t>(SPI2_HOST), &ioConfig, &panelIo),
        TAG,
        "panel io init failed");

    esp_lcd_panel_dev_config_t panelConfig = {};
    panelConfig.data_endian = LCD_RGB_DATA_ENDIAN_LITTLE;
    panelConfig.reset_gpio_num = LCD_PIN_RST;
    panelConfig.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    panelConfig.bits_per_pixel = 16;

    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_st7789(panelIo, &panelConfig, &panel), TAG, "panel init failed");

    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), TAG, "panel reset failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), TAG, "panel init sequence failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(panel, true), TAG, "panel invert failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_mirror(panel, false, false), TAG, "panel mirror failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_swap_xy(panel, false), TAG, "panel swap failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(panel, true), TAG, "panel on failed");

    setBacklight(80);
    ESP_LOGI(TAG, "ST7789 display ready (%dx%d)", LCD_H_RES, LCD_V_RES);
    return ESP_OK;
}

void displayFill(uint16_t color)
{
    uint16_t line[LCD_H_RES];
    for (int x = 0; x < LCD_H_RES; x++)
    {
        line[x] = color;
    }

    for (int y = 0; y < LCD_V_RES; y++)
    {
        esp_lcd_panel_draw_bitmap(panel, 0, y, LCD_H_RES, y + 1, line);
    }
}

void displayFillRect(int x, int y, int w, int h, uint16_t color)
{
    if (w <= 0 || h <= 0)
    {
        return;
    }

    uint16_t line[LCD_H_RES];
    for (int i = 0; i < w && (x + i) < LCD_H_RES; i++)
    {
        line[i] = color;
    }

    for (int row = 0; row < h && (y + row) < LCD_V_RES; row++)
    {
        esp_lcd_panel_draw_bitmap(panel, x, y + row, x + w, y + row + 1, line);
    }
}

void displayDrawText(int x, int y, const char *text, uint16_t color, uint16_t bgColor)
{
    uint16_t glyphBuffer[8 * 8];
    int cursorX = x;

    for (size_t i = 0; text[i] != '\0'; i++)
    {
        const uint8_t *glyph = FONT8X8[glyphIndex(text[i])];

        for (int row = 0; row < 8; row++)
        {
            for (int col = 0; col < 8; col++)
            {
                const bool on = (glyph[row] & (0x80 >> col)) != 0;
                glyphBuffer[row * 8 + col] = on ? color : bgColor;
            }
        }

        esp_lcd_panel_draw_bitmap(panel, cursorX, y, cursorX + 8, y + 8, glyphBuffer);
        cursorX += 9;
    }
}

static void drawGlyphScaled(int x, int y, char c, int scale, uint16_t color, uint16_t bgColor)
{
    const uint8_t *glyph = FONT8X8[glyphIndex(c)];
    const int glyphWidth = 8 * scale;

    for (int row = 0; row < 8; row++)
    {
        for (int sy = 0; sy < scale; sy++)
        {
            uint16_t line[32];
            int idx = 0;
            for (int col = 0; col < 8; col++)
            {
                const bool on = (glyph[row] & (0x80 >> col)) != 0;
                const uint16_t pixel = on ? color : bgColor;
                for (int sx = 0; sx < scale; sx++)
                {
                    line[idx++] = pixel;
                }
            }
            esp_lcd_panel_draw_bitmap(
                panel,
                x,
                y + row * scale + sy,
                x + glyphWidth,
                y + row * scale + sy + 1,
                line);
        }
    }
}

int displayNumberLargeWidth(int value, int scale)
{
    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%d", value);
    const int charStep = 9 * scale;
    const int length = static_cast<int>(strlen(buffer));
    if (length <= 0)
    {
        return 0;
    }
    return length * charStep - scale;
}

void displayDrawNumberLarge(int x, int y, int value, int scale, uint16_t color, uint16_t bgColor)
{
    if (scale < 1)
    {
        scale = 1;
    }

    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%d", value);

    const int charStep = 9 * scale;
    int cursorX = x;
    for (size_t i = 0; buffer[i] != '\0'; i++)
    {
        drawGlyphScaled(cursorX, y, buffer[i], scale, color, bgColor);
        cursorX += charStep;
    }
}

void displayDrawNumber(int x, int y, int value, uint16_t color, uint16_t bgColor)
{
    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%d", value);
    displayDrawText(x, y, buffer, color, bgColor);
}
