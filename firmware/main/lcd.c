/* Minimal blocking ST7796S driver: filled rectangles and fixed-cell text.
 * Init values are LCDWiki's for the 4.0 inch ESP32-32E module. */
#include "lcd.h"
#include <string.h>
#include "board.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "font_data.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BUF_BYTES 4096

typedef struct {
    int w, h;
    const char *chars;
    const uint8_t *bits;
} font_t;

static const font_t FONTS[] = {
    [FONT_SMALL]  = {FONT_SMALL_W, FONT_SMALL_H, font_small_chars, font_small_bits},
    [FONT_MEDIUM] = {FONT_MEDIUM_W, FONT_MEDIUM_H, font_medium_chars, font_medium_bits},
    [FONT_BIG]    = {FONT_BIG_W, FONT_BIG_H, font_big_chars, font_big_bits},
};

static spi_device_handle_t s_dev;
static uint8_t *s_buf;
static int s_w = 320, s_h = 480;
static bool s_boot_backlight_on;

void lcd_backlight_start_on(void)
{
    /* GPIO27 is active high on E32R35T/E32R40T. Preload the output latch
     * before enabling the driver so initialization introduces no low pulse. */
    ESP_ERROR_CHECK(gpio_set_level(LCD_PIN_BL, 1));
    const gpio_config_t backlight = {.pin_bit_mask = 1ULL << LCD_PIN_BL, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&backlight));
    s_boot_backlight_on = true;
}

static void tx(const uint8_t *data, size_t n, int dc)
{
    gpio_set_level(LCD_PIN_DC, dc);
    spi_transaction_t t = {.length = n * 8, .tx_buffer = data};
    ESP_ERROR_CHECK(spi_device_polling_transmit(s_dev, &t));
}

static void cmd(uint8_t c, const uint8_t *params, size_t n)
{
    gpio_set_level(LCD_PIN_CS, 0);
    s_buf[0] = c;
    tx(s_buf, 1, 0);
    if (n) {
        memcpy(s_buf, params, n);
        tx(s_buf, n, 1);
    }
    gpio_set_level(LCD_PIN_CS, 1);
}

#define CMD(c, ...) do { const uint8_t p_[] = {__VA_ARGS__}; cmd((c), p_, sizeof(p_)); } while (0)

/* Sets the window and leaves CS low with the panel waiting for pixels. */
static void begin_write(int x, int y, int w, int h)
{
    int x1 = x + w - 1, y1 = y + h - 1;
    CMD(0x2A, x >> 8, x & 0xFF, x1 >> 8, x1 & 0xFF);
    CMD(0x2B, y >> 8, y & 0xFF, y1 >> 8, y1 & 0xFF);
    gpio_set_level(LCD_PIN_CS, 0);
    s_buf[0] = 0x2C;
    tx(s_buf, 1, 0);
}

static void end_write(void) { gpio_set_level(LCD_PIN_CS, 1); }

void lcd_orient(unsigned rot, bool bgr, bool invert)
{
    static const uint8_t madctl[4] = {0x40, 0x20, 0x80, 0xE0};
    rot &= 3;
    CMD(0x36, (uint8_t)(madctl[rot] | (bgr ? 0x08 : 0x00)));
    cmd(invert ? 0x21 : 0x20, NULL, 0);
    s_w = (rot & 1) ? 480 : 320;
    s_h = (rot & 1) ? 320 : 480;
}

void lcd_init(unsigned rot, bool bgr, bool invert)
{
    const gpio_config_t out = {
        .pin_bit_mask = (1ULL << LCD_PIN_CS) | (1ULL << LCD_PIN_DC) | (1ULL << LCD_PIN_BL),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&out));
    if (!s_boot_backlight_on) gpio_set_level(LCD_PIN_BL, 0);
    gpio_set_level(LCD_PIN_CS, 1);

    const spi_bus_config_t bus = {
        .sclk_io_num = LCD_PIN_CLK, .mosi_io_num = LCD_PIN_MOSI, .miso_io_num = LCD_PIN_MISO,
        .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = BUF_BYTES,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_SPI_HOST, &bus, SPI_DMA_CH_AUTO));
    const spi_device_interface_config_t dev = {
        .clock_speed_hz = LCD_SPI_HZ, .mode = 0, .spics_io_num = -1, .queue_size = 1,
        .flags = SPI_DEVICE_HALFDUPLEX,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(LCD_SPI_HOST, &dev, &s_dev));
    s_buf = heap_caps_malloc(BUF_BYTES, MALLOC_CAP_DMA);
    ESP_ERROR_CHECK(s_buf ? ESP_OK : ESP_ERR_NO_MEM);

    cmd(0x01, NULL, 0);                 /* software reset; hardware reset is EN */
    vTaskDelay(pdMS_TO_TICKS(150));
    cmd(0x11, NULL, 0);                 /* sleep out */
    vTaskDelay(pdMS_TO_TICKS(120));
    CMD(0x3A, 0x55);                    /* 16 bits per pixel */
    CMD(0xF0, 0xC3);
    CMD(0xF0, 0x96);
    CMD(0xB4, 0x01);
    CMD(0xB7, 0xC6);
    CMD(0xC0, 0x80, 0x45);
    CMD(0xC1, 0x13);
    CMD(0xC2, 0xA7);
    CMD(0xC5, 0x20);
    CMD(0xE8, 0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33);
    CMD(0xE0, 0xD0, 0x08, 0x0F, 0x06, 0x06, 0x33, 0x30, 0x33, 0x47, 0x17, 0x13, 0x13, 0x2B, 0x31);
    CMD(0xE1, 0xD0, 0x0A, 0x11, 0x0B, 0x09, 0x07, 0x2F, 0x33, 0x47, 0x38, 0x15, 0x16, 0x2C, 0x32);
    CMD(0xF0, 0x3C);
    CMD(0xF0, 0x69);
    vTaskDelay(pdMS_TO_TICKS(120));
    lcd_orient(rot, bgr, invert);
    lcd_fill(0, 0, s_w, s_h, 0);
    cmd(0x29, NULL, 0);                 /* display on */
    gpio_set_level(LCD_PIN_BL, 1);
}

int lcd_width(void) { return s_w; }
int lcd_height(void) { return s_h; }
int lcd_font_width(lcd_font_t font) { return FONTS[font].w; }
int lcd_font_height(lcd_font_t font) { return FONTS[font].h; }

void lcd_fill(int x, int y, int w, int h, uint16_t color)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > s_w) w = s_w - x;
    if (y + h > s_h) h = s_h - y;
    if (w <= 0 || h <= 0) return;
    size_t left = (size_t)w * h * 2;
    size_t chunk = left < BUF_BYTES ? left : BUF_BYTES;
    begin_write(x, y, w, h);
    for (size_t i = 0; i < chunk; i += 2) {
        s_buf[i] = color >> 8;
        s_buf[i + 1] = color & 0xFF;
    }
    while (left) {
        size_t n = left < BUF_BYTES ? left : BUF_BYTES;
        tx(s_buf, n, 1);
        left -= n;
    }
    end_write();
}

void lcd_rows(int x, int y, int w, int h, void (*fill)(int y, uint16_t *pixels, void *ctx), void *ctx)
{
    static uint16_t row[480];
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > s_w || y + h > s_h || w > 480) return;
    size_t used = 0;
    begin_write(x, y, w, h);
    for (int r = 0; r < h; ++r) {
        fill(y + r, row, ctx);
        for (int i = 0; i < w; ++i) {
            s_buf[used++] = row[i] >> 8;
            s_buf[used++] = row[i] & 0xFF;
            if (used == BUF_BYTES) { tx(s_buf, used, 1); used = 0; }
        }
    }
    if (used) tx(s_buf, used, 1);
    end_write();
}

static void glyph(const font_t *f, int x, int y, char c, uint16_t fg, uint16_t bg)
{
    const char *at = c ? strchr(f->chars, c) : NULL;
    int stride = (f->w + 7) / 8;
    const uint8_t *bits = at ? f->bits + (size_t)(at - f->chars) * stride * f->h : NULL;
    size_t fill = 0;
    begin_write(x, y, f->w, f->h);
    for (int row = 0; row < f->h; ++row) {
        for (int col = 0; col < f->w; ++col) {
            bool on = bits && (bits[row * stride + col / 8] & (0x80 >> (col % 8)));
            uint16_t color = on ? fg : bg;
            s_buf[fill++] = color >> 8;
            s_buf[fill++] = color & 0xFF;
            if (fill == BUF_BYTES) { tx(s_buf, fill, 1); fill = 0; }
        }
    }
    if (fill) tx(s_buf, fill, 1);
    end_write();
}

int lcd_text(lcd_font_t font, int x, int y, const char *text, uint16_t fg, uint16_t bg)
{
    const font_t *f = &FONTS[font];
    for (; *text; ++text, x += f->w) {
        if (x < 0 || y < 0 || x + f->w > s_w || y + f->h > s_h) continue;
        glyph(f, x, y, *text, fg, bg);
    }
    return x;
}
