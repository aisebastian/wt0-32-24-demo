#include "display.h"
#include "board_config.h"

#include "driver/gpio.h"
#include "esp_cache.h"
#include "esp_check.h"
#include "esp_lcd_panel_io_additions.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_st7701.h"
#include "esp_log.h"

#include <stdio.h>
#include <string.h>

static const char *TAG = "display";

static esp_lcd_panel_handle_t panel = nullptr;
static uint16_t *framebuffer = nullptr;

static constexpr uint16_t RGB565(uint8_t r, uint8_t g, uint8_t b)
{
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

const uint16_t DISPLAY_COLOR_BLACK = RGB565(0, 0, 0);
const uint16_t DISPLAY_COLOR_WHITE = RGB565(255, 255, 255);
const uint16_t DISPLAY_COLOR_BLUE = RGB565(0, 0, 255);
const uint16_t DISPLAY_COLOR_GREEN = RGB565(0, 200, 80);

// From QMSD-ESP32-BSP ZX2D10GE01R-V-4848 (same panel family as W4848)
static const st7701_lcd_init_cmd_t LCD_INIT_CMDS[] = {
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x10}, 5, 0},
    {0xC0, (uint8_t[]){0x3B, 0x00}, 2, 0},
    {0xC1, (uint8_t[]){0x0B, 0x02}, 2, 0},
    {0xC2, (uint8_t[]){0x07, 0x02}, 2, 0},
    {0xCC, (uint8_t[]){0x10}, 1, 0},
    {0xCD, (uint8_t[]){0x08}, 1, 0},
    {0xB0, (uint8_t[]){0x00, 0x11, 0x16, 0x0E, 0x11, 0x06, 0x05, 0x09, 0x08, 0x21, 0x06, 0x13, 0x10, 0x29, 0x31, 0x18}, 16, 0},
    {0xB1, (uint8_t[]){0x00, 0x11, 0x16, 0x0E, 0x11, 0x07, 0x05, 0x09, 0x09, 0x21, 0x05, 0x13, 0x11, 0x2A, 0x31, 0x18}, 16, 0},
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x11}, 5, 0},
    {0xB0, (uint8_t[]){0x6D}, 1, 0},
    {0xB1, (uint8_t[]){0x37}, 1, 0},
    {0xB2, (uint8_t[]){0x81}, 1, 0},
    {0xB3, (uint8_t[]){0x80}, 1, 0},
    {0xB5, (uint8_t[]){0x43}, 1, 0},
    {0xB7, (uint8_t[]){0x85}, 1, 0},
    {0xB8, (uint8_t[]){0x20}, 1, 0},
    {0xC1, (uint8_t[]){0x78}, 1, 0},
    {0xC2, (uint8_t[]){0x78}, 1, 0},
    {0xD0, (uint8_t[]){0x88}, 1, 0},
    {0xE0, (uint8_t[]){0x00, 0x00, 0x02}, 3, 0},
    {0xE1, (uint8_t[]){0x03, 0xA0, 0x00, 0x00, 0x04, 0xA0, 0x00, 0x00, 0x00, 0x20, 0x20}, 11, 0},
    {0xE2, (uint8_t[]){0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 13, 0},
    {0xE3, (uint8_t[]){0x00, 0x00, 0x11, 0x00}, 4, 0},
    {0xE4, (uint8_t[]){0x22, 0x00}, 2, 0},
    {0xE5, (uint8_t[]){0x05, 0xEC, 0xA0, 0xA0, 0x07, 0xEE, 0xA0, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 16, 0},
    {0xE6, (uint8_t[]){0x00, 0x00, 0x11, 0x00}, 4, 0},
    {0xE7, (uint8_t[]){0x22, 0x00}, 2, 0},
    {0xE8, (uint8_t[]){0x06, 0xED, 0xA0, 0xA0, 0x08, 0xEF, 0xA0, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 16, 0},
    {0xEB, (uint8_t[]){0x00, 0x00, 0x40, 0x40, 0x00, 0x00, 0x00}, 7, 0},
    {0xED, (uint8_t[]){0xFF, 0xFF, 0xFF, 0xBA, 0x0A, 0xBF, 0x45, 0xFF, 0xFF, 0x54, 0xFB, 0xA0, 0xAB, 0xFF, 0xFF, 0xFF}, 16, 0},
    {0xEF, (uint8_t[]){0x10, 0x0D, 0x04, 0x08, 0x3F, 0x1F}, 6, 0},
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x13}, 5, 0},
    {0xEF, (uint8_t[]){0x08}, 1, 0},
    {0xFF, (uint8_t[]){0x77, 0x01, 0x00, 0x00, 0x00}, 5, 0},
    {0x36, (uint8_t[]){0x00}, 1, 0},
    {0x3A, (uint8_t[]){0x66}, 1, 0},
    {0x11, (uint8_t[]){0x00}, 0, 120},
    {0x29, (uint8_t[]){0x00}, 0, 0},
};

static void setBacklight(uint8_t percent)
{
    if (percent > 100)
    {
        percent = 100;
    }

    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << LCD_PIN_BL;
    config.mode = GPIO_MODE_OUTPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&config));
    ESP_ERROR_CHECK(gpio_set_level((gpio_num_t)LCD_PIN_BL, percent > 0 ? 1 : 0));
}

static void flushFramebuffer(void)
{
    if (framebuffer == nullptr)
    {
        return;
    }

    ESP_ERROR_CHECK(esp_cache_msync(
        framebuffer,
        LCD_H_RES * LCD_V_RES * sizeof(uint16_t),
        ESP_CACHE_MSYNC_FLAG_DIR_C2M));
}

static void setPixel(int x, int y, uint16_t color)
{
    if (framebuffer == nullptr || x < 0 || x >= LCD_H_RES || y < 0 || y >= LCD_V_RES)
    {
        return;
    }

    framebuffer[y * LCD_H_RES + x] = color;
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
    ESP_LOGI(TAG, "Install 3-wire SPI panel IO");
    spi_line_config_t lineConfig = {};
    lineConfig.cs_io_type = IO_TYPE_GPIO;
    lineConfig.cs_gpio_num = LCD_SPI_CS;
    lineConfig.scl_io_type = IO_TYPE_GPIO;
    lineConfig.scl_gpio_num = LCD_SPI_SCLK;
    lineConfig.sda_io_type = IO_TYPE_GPIO;
    lineConfig.sda_gpio_num = LCD_SPI_MOSI;
    lineConfig.io_expander = nullptr;

    esp_lcd_panel_io_3wire_spi_config_t ioConfig = ST7701_PANEL_IO_3WIRE_SPI_CONFIG(lineConfig, 0);
    esp_lcd_panel_io_handle_t ioHandle = nullptr;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_3wire_spi(&ioConfig, &ioHandle), TAG, "3-wire SPI IO failed");

    ESP_LOGI(TAG, "Install ST7701 RGB panel");
    esp_lcd_rgb_panel_config_t rgbConfig = {};
    rgbConfig.clk_src = LCD_CLK_SRC_DEFAULT;
    rgbConfig.psram_trans_align = 64;
    rgbConfig.data_width = 16;
    rgbConfig.bits_per_pixel = 16;
    rgbConfig.de_gpio_num = LCD_RGB_DE;
    rgbConfig.pclk_gpio_num = LCD_RGB_PCLK;
    rgbConfig.vsync_gpio_num = LCD_RGB_VS;
    rgbConfig.hsync_gpio_num = LCD_RGB_HS;
    rgbConfig.disp_gpio_num = GPIO_NUM_NC;
    rgbConfig.data_gpio_nums[0] = LCD_RGB_D0;
    rgbConfig.data_gpio_nums[1] = LCD_RGB_D1;
    rgbConfig.data_gpio_nums[2] = LCD_RGB_D2;
    rgbConfig.data_gpio_nums[3] = LCD_RGB_D3;
    rgbConfig.data_gpio_nums[4] = LCD_RGB_D4;
    rgbConfig.data_gpio_nums[5] = LCD_RGB_D5;
    rgbConfig.data_gpio_nums[6] = LCD_RGB_D6;
    rgbConfig.data_gpio_nums[7] = LCD_RGB_D7;
    rgbConfig.data_gpio_nums[8] = LCD_RGB_D8;
    rgbConfig.data_gpio_nums[9] = LCD_RGB_D9;
    rgbConfig.data_gpio_nums[10] = LCD_RGB_D10;
    rgbConfig.data_gpio_nums[11] = LCD_RGB_D11;
    rgbConfig.data_gpio_nums[12] = LCD_RGB_D12;
    rgbConfig.data_gpio_nums[13] = LCD_RGB_D13;
    rgbConfig.data_gpio_nums[14] = LCD_RGB_D14;
    rgbConfig.data_gpio_nums[15] = LCD_RGB_D15;
    rgbConfig.timings.pclk_hz = 15 * 1000 * 1000;
    rgbConfig.timings.h_res = LCD_H_RES;
    rgbConfig.timings.v_res = LCD_V_RES;
    rgbConfig.timings.hsync_pulse_width = 10;
    rgbConfig.timings.hsync_back_porch = 10;
    rgbConfig.timings.hsync_front_porch = 10;
    rgbConfig.timings.vsync_pulse_width = 2;
    rgbConfig.timings.vsync_back_porch = 12;
    rgbConfig.timings.vsync_front_porch = 14;
    rgbConfig.timings.flags.pclk_active_neg = false;
    rgbConfig.flags.fb_in_psram = true;
    rgbConfig.flags.double_fb = true;

    st7701_vendor_config_t vendorConfig = {};
    vendorConfig.rgb_config = &rgbConfig;
    vendorConfig.init_cmds = LCD_INIT_CMDS;
    vendorConfig.init_cmds_size = sizeof(LCD_INIT_CMDS) / sizeof(LCD_INIT_CMDS[0]);
    vendorConfig.flags.mirror_by_cmd = 0;
    vendorConfig.flags.enable_io_multiplex = 1;

    esp_lcd_panel_dev_config_t panelConfig = {};
    panelConfig.reset_gpio_num = GPIO_NUM_NC;
    panelConfig.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    panelConfig.bits_per_pixel = 16;
    panelConfig.vendor_config = &vendorConfig;

    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_st7701(ioHandle, &panelConfig, &panel), TAG, "panel create failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), TAG, "panel reset failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), TAG, "panel init failed");

    void *fb = nullptr;
    ESP_RETURN_ON_ERROR(esp_lcd_rgb_panel_get_frame_buffer(panel, 1, &fb), TAG, "framebuffer unavailable");
    framebuffer = static_cast<uint16_t *>(fb);

    setBacklight(100);
    ESP_LOGI(TAG, "ST7701S display ready (%dx%d)", LCD_H_RES, LCD_V_RES);
    return ESP_OK;
}

void displayFill(uint16_t color)
{
    if (framebuffer == nullptr)
    {
        return;
    }

    const int pixels = LCD_H_RES * LCD_V_RES;
    for (int i = 0; i < pixels; i++)
    {
        framebuffer[i] = color;
    }
    flushFramebuffer();
}

void displayFillRect(int x, int y, int w, int h, uint16_t color)
{
    if (w <= 0 || h <= 0)
    {
        return;
    }

    for (int row = 0; row < h; row++)
    {
        const int py = y + row;
        if (py < 0 || py >= LCD_V_RES)
        {
            continue;
        }

        for (int col = 0; col < w; col++)
        {
            const int px = x + col;
            if (px >= 0 && px < LCD_H_RES)
            {
                framebuffer[py * LCD_H_RES + px] = color;
            }
        }
    }
    flushFramebuffer();
}

void displayDrawText(int x, int y, const char *text, uint16_t color, uint16_t bgColor)
{
    int cursorX = x;

    for (size_t i = 0; text[i] != '\0'; i++)
    {
        const uint8_t *glyph = FONT8X8[glyphIndex(text[i])];

        for (int row = 0; row < 8; row++)
        {
            for (int col = 0; col < 8; col++)
            {
                const bool on = (glyph[row] & (0x80 >> col)) != 0;
                setPixel(cursorX + col, y + row, on ? color : bgColor);
            }
        }

        cursorX += 9;
    }
    flushFramebuffer();
}

static void drawGlyphScaled(int x, int y, char c, int scale, uint16_t color, uint16_t bgColor)
{
    const uint8_t *glyph = FONT8X8[glyphIndex(c)];

    for (int row = 0; row < 8; row++)
    {
        for (int sy = 0; sy < scale; sy++)
        {
            for (int col = 0; col < 8; col++)
            {
                const bool on = (glyph[row] & (0x80 >> col)) != 0;
                const uint16_t pixel = on ? color : bgColor;
                for (int sx = 0; sx < scale; sx++)
                {
                    setPixel(x + col * scale + sx, y + row * scale + sy, pixel);
                }
            }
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
    flushFramebuffer();
}

void displayDrawNumber(int x, int y, int value, uint16_t color, uint16_t bgColor)
{
    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%d", value);
    displayDrawText(x, y, buffer, color, bgColor);
}
