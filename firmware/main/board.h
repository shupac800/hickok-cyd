#pragma once

/* Hosyond 4.0 inch ESP32-32E display board (LCDWiki E32R40T / E32N40T).
 * Pin numbers are from the LCDWiki specification V1.0 and schematic; they
 * have not been checked on the prototype hardware. */

/* ST7796S panel, 320 x 480. Reset is tied to EN. The display test on
 * December 3, 2026 confirmed these pins and the defaults below. */
#define LCD_SPI_HOST  SPI2_HOST
#define LCD_PIN_CLK   14
#define LCD_PIN_MOSI  13
#define LCD_PIN_MISO  12   /* used only by the touch controller */
#define LCD_PIN_CS    15
#define LCD_PIN_DC    2
#define LCD_PIN_BL    27   /* high = backlight on */
#define LCD_SPI_HZ    40000000

/* XPT2046 resistive touch controller on the same bus. Not yet checked on
 * the prototype hardware. Its interrupt pin (IO36) is not used. */
#define TOUCH_PIN_CS  33
#define TOUCH_SPI_HZ  2000000
#define TOUCH_Z_MIN   350  /* pressure figure above which the panel is touched */
#define TOUCH_JITTER_MAX 120 /* raw counts; a reading that moves more is dropped */

/* Other on-board devices that must be parked. */
#define AUDIO_PIN_EN  4    /* low enables the amplifier; hold high */
#define LED_PIN_R     22   /* common anode, low = on */
#define LED_PIN_G     16
#define LED_PIN_B     17

/* SPI expansion socket P3 (1.25 mm, 4 pin): pin 1 MOSI, 2 MISO, 3 clock,
 * 4 chip select. It carries no power and no ground; take 3.3 V and ground
 * from the I2C socket P4 (pin 1 is 3.3 V, pin 4 is ground). The bus is
 * shared with the microSD slot. From the LCDWiki schematic. */
#define EXT_SPI_HOST  SPI3_HOST
#define EXT_PIN_MOSI  23
#define EXT_PIN_MISO  19
#define EXT_PIN_CLK   18
#define EXT_PIN_CS    21
#define SD_PIN_CS     5    /* held high so a card stays off the bus */

/* Bias voltmeter: an MCP3208 on that socket. Two channels see the same
 * input through different dividers, each a 1 M top resistor over a bottom
 * resistor to ground with 100 nF across the bottom resistor:
 *   channel 0, the 50 V range: 51 k, 20.6 to 1, about 68 V full scale;
 *   channel 1, the 10 V range: 330 k, 4.03 to 1, about 13.3 V full scale.
 * The reference is the chip's supply, nominally 3.3 V. These are bench
 * values for a breadboard; the pod board's differ. */
#define BIAS_SPI_HZ       100000
#define BIAS_CH_HI        0
#define BIAS_CH_LO        1
#define BIAS_VREF_V       3.300
#define BIAS_RH_OHMS      1.0e6
#define BIAS_HI_RL_OHMS   51.0e3
#define BIAS_LO_RL_OHMS   330.0e3
#define BIAS_LO_TOP_CODE  3900  /* above this the 10 V range hands over to the 50 V range */
#define BIAS_OVER_CODE    4090  /* the 50 V range is at its limit */

/* Line-sense input: GPIO39 = ADC1 channel 3, on connector JP3 pin 2 (the
 * other pin, GPIO35, is ADC1 channel 7 and is left open).
 * Input only, no on-board load. The module output reaches it through a
 * divide-by-two (10k over 10k). */
#define LINE_ADC_CHANNEL ADC_CHANNEL_3
#define LINE_ADC_GPIO    39

/* The ESP32 cannot run its continuous ADC slower than 20 kHz. */
#define ADC_SAMPLE_HZ    20000
/* One window is this long: 12 cycles at 60 Hz, 10 at 50 Hz. */
#define WINDOW_SECONDS   0.2

/* Raw-code limits. Outside WARN the ESP32 ADC is not linear (roughly below
 * 0.15 V and above 2.45 V at the pin); at CLIP the waveform is flat-topped. */
#define CODE_CLIP_LOW   8
#define CODE_CLIP_HIGH  4080
#define CODE_WARN_LOW   130
#define CODE_WARN_HIGH  2950
/* Peak asymmetry, as a fraction of peak-to-peak, that flags op-amp clipping. */
#define ASYM_LIMIT      0.08
#define ASYM_MIN_TOP_V 1.45     /* lopsided check applies only above this pin level */
/* Below this many counts RMS there is no usable signal. The converter's own
 * noise measured 11 counts RMS on steady DC (December 3, 2026). */
#define RMS_MIN_COUNTS  25.0

/* Display defaults; "rot", "bgr" and "invert" on the console override them
 * and are remembered. Rotation 1 and 3 are the two landscape directions. */
#define LCD_DEFAULT_ROT    1
#define LCD_DEFAULT_BGR    1
#define LCD_DEFAULT_INVERT 0
