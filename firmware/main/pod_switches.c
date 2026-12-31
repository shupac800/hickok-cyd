/* SwitchSense Rev D opto-interrupter reader (PCF8574 at I2C 0x20).
 *
 * Uses the display's 4-pin I2C socket: IO32 SDA, IO25 SCL, 3.3 V, GND.
 * Bit-banged open-drain I2C (~50 kHz) matches switch-sense/rev-d/firmware.
 *
 * Button order as installed in the Hickok:
 *   P1, P2, P3, P4NL, P4L, P5, P6, P7
 * PCF8574 port bits: 3, 4, 2, 5, 1, 6, 0, 7.
 * Beam clear reads 0; beam blocked (button depressed) reads 1. */
#include "pod_switches.h"

#include "driver/gpio.h"
#include "esp_rom_sys.h"

#define I2C_PIN_SDA    32
#define I2C_PIN_SCL    25
#define PCF_ADDR       0x20
#define HALF_PERIOD_US 10

static const struct {
    const char *name;
    uint8_t bit;
} switch_map[POD_SWITCH_COUNT] = {
    {"P1",   3}, {"P2",   4}, {"P3",  2}, {"P4NL", 5},
    {"P4L",  1}, {"P5",   6}, {"P6",  0}, {"P7",   7},
};

static void hp(void) { esp_rom_delay_us(HALF_PERIOD_US); }
static void sda(int v) { gpio_set_level(I2C_PIN_SDA, v); }
static void scl(int v) { gpio_set_level(I2C_PIN_SCL, v); }

void pod_switches_init(void)
{
    const gpio_config_t od = {
        .pin_bit_mask = (1ULL << I2C_PIN_SDA) | (1ULL << I2C_PIN_SCL),
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    sda(1);
    scl(1);
    ESP_ERROR_CHECK(gpio_config(&od));
}

static void i2c_start(void) { sda(1); scl(1); hp(); sda(0); hp(); scl(0); hp(); }
static void i2c_stop(void)  { sda(0); hp(); scl(1); hp(); sda(1); hp(); }

static bool i2c_write(uint8_t b)
{
    for (int i = 0; i < 8; ++i, b <<= 1) {
        sda((b >> 7) & 1);
        hp();
        scl(1);
        hp();
        scl(0);
    }
    sda(1);
    hp();
    scl(1);
    hp();
    const bool ack = !gpio_get_level(I2C_PIN_SDA);
    scl(0);
    hp();
    return ack;
}

static uint8_t i2c_read(bool ack)
{
    uint8_t b = 0;
    sda(1);
    for (int i = 0; i < 8; ++i) {
        hp();
        scl(1);
        hp();
        b = (uint8_t)((b << 1) | gpio_get_level(I2C_PIN_SDA));
        scl(0);
    }
    sda(!ack);
    hp();
    scl(1);
    hp();
    scl(0);
    sda(1);
    hp();
    return b;
}

pod_switches_state_t pod_switches_read(void)
{
    pod_switches_state_t state = {.status = POD_SW_OFFLINE};
    // Release both lines before testing. An ACK also pulls SDA low during a transfer.
    sda(1);
    scl(1);
    hp();
    hp();
    const bool data_high = gpio_get_level(I2C_PIN_SDA);
    const bool clock_high = gpio_get_level(I2C_PIN_SCL);
    if (!data_high || !clock_high) {
        state.status = data_high ? POD_SW_SCL_LOW :
                       clock_high ? POD_SW_SDA_LOW : POD_SW_BOTH_LOW;
        return state;
    }

    i2c_start();
    const bool inputs_ready = i2c_write(PCF_ADDR << 1) && i2c_write(0xFF);
    i2c_stop();
    if (!inputs_ready) return state;
    i2c_start();
    if (!i2c_write((PCF_ADDR << 1) | 1)) { i2c_stop(); return state; }
    state.raw = i2c_read(false);
    i2c_stop();
    state.status = POD_SW_OK;
    for (unsigned i = 0; i < POD_SWITCH_COUNT; ++i) {
        if ((state.raw >> switch_map[i].bit) & 1u) {
            state.pressed_mask |= (uint8_t)(1u << i);
        }
    }
    return state;
}

const char *pod_switches_name(unsigned index)
{
    return index < POD_SWITCH_COUNT ? switch_map[index].name : "";
}
