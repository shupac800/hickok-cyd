#pragma once

/* XPT2046 resistive touch controller on the LCD's SPI bus. Call after
 * lcd_init, and only from the task that also draws. */
void touch_init(void);

/* Returns 0 when not touched, 1 when touched but the position is not steady
 * yet, 2 when touched with *rx and *ry valid (raw 0 to 4095, axes and
 * direction unknown). *z always gets the pressure figure. */
int touch_raw(int *rx, int *ry, int *z);
