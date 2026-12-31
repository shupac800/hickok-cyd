#pragma once
#include <stdbool.h>
#include <stdint.h>

#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

typedef enum { FONT_SMALL, FONT_MEDIUM, FONT_BIG } lcd_font_t;

/* Optional earliest app action: latch BL high before enabling its output and
 * preserve it through lcd_init. Other apps retain their existing init policy. */
void lcd_backlight_start_on(void);
void lcd_init(unsigned rot, bool bgr, bool invert);
/* rot 0 to 3; odd values are landscape (480 x 320). */
void lcd_orient(unsigned rot, bool bgr, bool invert);
int lcd_width(void);
int lcd_height(void);
void lcd_fill(int x, int y, int w, int h, uint16_t color);
int lcd_font_width(lcd_font_t font);
int lcd_font_height(lcd_font_t font);
/* Draws opaque character cells; returns the x just past the text. A
 * character the font lacks is drawn as a blank cell. */
/* Draws a rectangle one row at a time: fill() is called for each row with
 * its y and must write w pixels. */
void lcd_rows(int x, int y, int w, int h, void (*fill)(int y, uint16_t *pixels, void *ctx), void *ctx);
int lcd_text(lcd_font_t font, int x, int y, const char *text, uint16_t fg, uint16_t bg);
