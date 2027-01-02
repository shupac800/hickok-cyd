#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "cycle_rms.h"
#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "driver/spi_master.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lcd.h"
#include "font_data.h"
#include "pod_calibration.h"
#include "pod_cal_ui.h"
#include "pod_line.h"
#include "pod_message.h"
#include "pod_net.h"
#include "pod_range.h"
#include "pod_switches.h"
#ifdef POD_COMPUTED_GM
#include "pod_test.h"
#endif

#define POD_SPI_HZ 500000
#define POD_FIL_HI_CHANNEL 2u
#define POD_GRID_CHANNEL 4u
#define ADC_MAX_CODE 4095
#define ADC_RAIL_MARGIN 8
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
/* Allow for OPA2333 low-rail swing. The high ADC limit is 300 mV below VDD. */
#define ADC_MIN_CODE 70
#else
#define ADC_MIN_CODE ADC_RAIL_MARGIN
#endif
/* Four inputs share the converter in rotation, so each is sampled at 2 kSPS
 * and all four windows cover the same time. Each ADC pin has 100 nF against
 * the converter's 20 pF sampling capacitor, so changing input every
 * conversion moves a reading by less than one code. */
#define GROUP_SLOTS 4u
/* Two rounds of four per 1 ms timer period, 500 us apart. A conversion takes
 * 72 us as measured on the CYD, so the last ends with about 0.1 ms to spare. */
#define ROUND_INTERVAL_US 500
#define SLOT_INTERVAL_US 100
#define SLOTS_PER_TICK 8u
#define MAINS_SAMPLES 400u /* 200 ms: 10 cycles at 50 Hz or 12 at 60 Hz. LINE, grid, filament, current. */
#define DC_SAMPLES 200u    /* 100 ms: 5 or 6 cycles. Plate, screen and bias. */
#define NO_CHANNEL POD_CHANNEL_COUNT
#define RANGE_CHECK_TICKS pdMS_TO_TICKS(5000) /* filament and bias in turn */
#define LOG_TICKS pdMS_TO_TICKS(1000)

#define DISPLAY_TILE_COUNT 8u
#define TILE_BIAS 0u
#define TILE_FILAMENT 1u
#define TILE_GRID 2u
#define TILE_PLATE 3u
#define TILE_SCREEN 4u
#define TILE_LINE 5u
#define TILE_CURRENT 6u
#define TILE_GM 7u

#define TOP_RULE_Y (2 * FONT_SMALL_H)
#define TILE_Y0 (TOP_RULE_Y + 1)
#define TILE_HEIGHT 57
#define SWITCH_RULE_Y (TILE_Y0 + 4 * TILE_HEIGHT)
#define SWITCH_BOX_Y (SWITCH_RULE_Y + 4)
#define SWITCH_BOX_W 56
#define SWITCH_BOX_H 36
#define SWITCH_BOX_STRIDE 60

/* Nominal supply-pod input cells, from pod-board/tools/channels.json.
 * For the bias followers, Vin = Vadc * gain - VREF * (RA / RP).
 * Integrated values correspond to the released native design.
 * B1 plate and screen use 20% of VREF for zero. All other difference stages use 50%. */
#define BIAS_GAIN(rl, rp) (1.0 + 1.2e6 / (rl) + 1.2e6 / (rp))
#define BIAS_ZERO(rl, rp) (4096.0 * (1.2e6 / (rp)) / BIAS_GAIN(rl, rp))
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
const pod_channel_t pod_channels[POD_CHANNEL_COUNT] = {
    {"BIAS_HI",  false, BIAS_GAIN(62e3, 2e6), BIAS_ZERO(62e3, 2e6)},
#ifdef POD_REV_B
    /* BIAS_HI through U2A at 1 + 120k/30k = 5: one fifth the gain, five times the zero code. */
    {"BIAS_LO",  false, BIAS_GAIN(62e3, 2e6) / 5.0, BIAS_ZERO(62e3, 2e6) * 5.0},
#else
    {"BIAS_LO",  false, BIAS_GAIN(390e3, 4.7e6), BIAS_ZERO(390e3, 4.7e6)},
#endif
    {"FIL_HI",   true,  2.0e6 / 15e3,    2048},
#ifdef POD_INTEGRATED
    {"PLATE_MA", false, 1000.0 * 180.0 / (120.0 * 8.2 * 0.5), 2048},
#else
    {"FIL_LO",   true,  1.8e6 / 120e3,   2048},
#endif
    {"GRID_SIG", true,  2.4e6 / 750e3,   2048},
    {"PLATE",    false, 3.0e6 / 24e3,    819.2},
    {"SCREEN",   false, 3.0e6 / 24e3,    819.2},
#ifdef POD_REV_B
    /* FIL_HI through U15 at -100k/15k. The inversion does not affect RMS. */
    {"FIL_LO",   true,  2.0e6 / 100e3,   2048},
#endif
    {"LINE_AUX", false, 62e3 / 120e3,   2048},
};
#ifdef POD_REV_B
/* Range thresholds. The low range is shown below "up" and the high range at
 * or above it. Once on the high range, the display returns to the low range
 * only below "down". Filament low range: 21.2 V RMS full scale. Bias low
 * range: -1.80 to 10.77 V. */
static const pod_range_limits_t fil_limits = {.up = 14.0, .down = 13.5, .dead = 0.5};
static const pod_range_limits_t bias_limits = {.up = 10.0, .down = 9.5, .dead = 0.3};
#elif !defined(POD_INTEGRATED)
static const double fil_up = 14.4, fil_down = 13.2, fil_low_guard = 14.0;
#endif
#if !defined(POD_REV_B) && (defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED))
static const double bias_up = 11.0, bias_down = 10.2, bias_low_guard = 10.8;
#endif
#else
static const double bias_up = 12.5, bias_down = 10.5, bias_low_guard = 11.5;
const pod_channel_t pod_channels[POD_CHANNEL_COUNT] = {
    {"BIAS_HI",  false, BIAS_GAIN(51e3, 4.7e6),  BIAS_ZERO(51e3, 4.7e6)},
    {"BIAS_LO",  false, BIAS_GAIN(330e3, 4.7e6), BIAS_ZERO(330e3, 4.7e6)},
    {"FIL_HI",   true,  2.0e6 / 15e3,    2048},
#ifdef POD_A_CURRENT
    {"PLATE_MA", false, POD_CURRENT_GAIN, 2048}, // modified J4, 2 ohm AMC3301; mA per ADC volt
#else
    {NULL, false, 0.0, 0.0}, // unmodified Rev A J4 remains disabled
#endif
    {"GRID_SIG", true,  2.0e6 / 510e3,   2048},
    {"PLATE",    false, 3.0e6 / 15e3,    2048},
    {"SCREEN",   false, 3.0e6 / 15e3,    2048},
    {"LINE_AUX", false, 300e3 / 150e3,   2048},
};

#endif
/* Nominal operating guards in ADC order. Every channel also rejects raw rail hits.
 * The voltage bounds are DC or RMS. AC channels also have a peak limit. */
static const struct {
    double min_v, max_v, max_peak_v;
} input_limits[POD_CHANNEL_COUNT] = {
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
    {-0.50, 60.0, 0.0},
#ifdef POD_REV_B
    {-0.50, 10.5, 0.0},
#else
    {-0.50, 12.0, 0.0},
#endif
    {0, 140.0, 198.0},
#ifdef POD_INTEGRATED
    {-500, 500, 500}, // signed mean and absolute sampled peak in mA
#else
    {0, 15.2, 21.5},
#endif
    {0, 3.24, 4.60},
    {-70, 296, 0},
    {-70, 296, 0},
#ifdef POD_REV_B
    {0, 20.0, 28.5}, // FIL_LO
#endif
    {-0.73, 0.73, 0},
#else
    {-0.8,   73.0,   0.0},
    {-0.8,   13.9,   0.0},
    { 0.0,  141.0, 200.0},
#ifdef POD_A_CURRENT
    {-POD_CURRENT_MAX_MA, POD_CURRENT_MAX_MA, POD_CURRENT_MAX_MA},
#else
    {0.0, 0.0, 0.0}, // J4 reserved
#endif
    { 0.0,    4.2,   5.9},
    {-300.0, 300.0,  0.0},
    {-300.0, 300.0,  0.0},
    {-3.0,    3.0,   0.0},
#endif
};

static const char *const tile_names[DISPLAY_TILE_COUNT] = {
    "Bias", "Filament", "Grid signal", "Plate", "Screen", "Line Adj",
    "Plate current", "Transconductance (Gm)",
};

static const char overload_status[] = "OVERLOAD";
static const char no_reply_status[] = "NO REPLY";

typedef struct {
    line_moments_t moments;
    unsigned min, max;
    bool taken; /* false for a range that this scan did not read */
    bool spi_error;
    bool line_valid, wave_valid;
    pod_line_signal_t line;
    pod_wave_signal_t wave;
    double grid_fundamental_counts;
} reading_t;

typedef struct {
    TickType_t started;
    bool line_ac;
    bool full;                 /* every channel was read, for calibration */
    unsigned convert_us, convert_max_us, used_max_us, late_ticks; /* sampling budget, for the log */
    unsigned bias_ch, fil_ch;  /* Rev B: the ranges to show */
    reading_t readings[POD_CHANNEL_COUNT];
#ifdef POD_COMPUTED_GM
    pod_test_observation_t test;
    pod_gm_scale_t gm_scale;
#ifdef POD_REV_B
    unsigned range_epoch;
#endif
#endif
} reading_frame_t;

typedef struct {
    pod_cal_sample_t sample;
    double volts;
    const char *fault;
    bool calibrated;
    bool line_ac;
} channel_eval_t;

static spi_device_handle_t pod;
static char previous_value[DISPLAY_TILE_COUNT][POD_MESSAGE_MAX + 1];
static int8_t previous_cal[DISPLAY_TILE_COUNT];
static char previous_frequency[9];
static bool previous_frequency_valid;
static char previous_status[18];
static pod_switches_state_t shown_switches;
static bool shown_switches_valid;
#ifdef POD_REV_B
static bool bias_hi_active = true;
static bool fil_hi_active = true;
/* Last byte of every MCP3208 frame, latched by U16 when CS rises.
 * Bit 0 SELFTEST, bit 1 RANGE_SEL (1 = low filament range),
 * bit 2 BIAS_SEL (1 = low bias range), bit 7 status LED.
 * Only the acquisition task writes it. */
#define POD_CTL_SELFTEST 0x01u
#define POD_CTL_FIL_LO 0x02u
#define POD_CTL_BIAS_LO 0x04u
#define POD_CTL_LED 0x80u
#define POD_BIAS_HI_CHANNEL 0u
#define POD_BIAS_LO_CHANNEL 1u
#define POD_RANGE_SETTLE_MS 20
static uint8_t pod_control;
static bool pod_control_sent;
/* Self-test. AIN2 reads the pedestal rail VPED: full scale in normal
 * operation, about 0.48 of full scale with SELFTEST set (R23 = R24 = 1.5k).
 * The test accepts 0.40 to 0.80 so that a different R24 needs no change here. */
#define POD_VPED_INPUT 2u
#define POD_VPED_MIN_CODE 4000
#define POD_SELFTEST_SETTLE_MS 250
#define POD_SELFTEST_SAMPLES 100
#define POD_SELFTEST_ATTEMPTS 3
#define POD_SELFTEST_RETRY_MS 30000 /* 100 ms at a 1 ms tick: whole cycles at 50 and 60 Hz. */
/* Written by the acquisition task, read by the display task. */
static const char *volatile pod_selftest_fault;
static volatile bool pod_vped_low;
static volatile bool pod_selftest_running; /* Set by the acquisition task; the display task shows it. */
static unsigned range_epoch; /* acquisition task only */
#else
static bool bias_hi_active;
#endif
#ifdef POD_COMPUTED_GM
static volatile bool want_full; /* Set by the display task off the dashboard. */
static pod_test_t test_state; /* display task only */
static pod_test_stamp_t test_stamp;
static pod_switches_state_t sensed_switches;
static portMUX_TYPE test_mux = portMUX_INITIALIZER_UNLOCKED;
static bool test_redraw = true;
static bool test_inhibited(void)
{
#ifdef POD_REV_B
    return want_full || pod_selftest_running || pod_selftest_fault || pod_vped_low;
#else
    return want_full;
#endif
}
static pod_test_stamp_t test_snapshot(void)
{
    portENTER_CRITICAL(&test_mux);
    const pod_test_stamp_t stamp = test_stamp;
    portEXIT_CRITICAL(&test_mux);
    return stamp;
}
static void sense_switches(void *arg)
{
    (void)arg;
    pod_test_stamp_t stamp = test_snapshot();
    for (;;) {
        const pod_switches_state_t sw = pod_switches_read();
        pod_test_sensor(&stamp, sw.status == POD_SW_OK, sw.pressed_mask, esp_timer_get_time(),
                        test_inhibited());
        portENTER_CRITICAL(&test_mux);
        test_stamp = stamp;
        sensed_switches = sw;
        portEXIT_CRITICAL(&test_mux);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
#endif
#ifdef POD_OBSOLETE_INTERNAL
static bool fil_hi_active;
#endif

static void init_pins(void)
{
    const gpio_num_t pins[] = {AUDIO_PIN_EN, LED_PIN_R, LED_PIN_G, LED_PIN_B,
                               TOUCH_PIN_CS, SD_PIN_CS, EXT_PIN_CS};
    uint64_t mask = 0;
    for (unsigned i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
        ESP_ERROR_CHECK(gpio_set_level(pins[i], 1));
        mask |= 1ULL << pins[i];
    }
    const gpio_config_t outputs = {.pin_bit_mask = mask, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&outputs));
}

static esp_err_t init_pod(void)
{
    const spi_bus_config_t bus = {
        .mosi_io_num = EXT_PIN_MOSI, .miso_io_num = EXT_PIN_MISO,
        .sclk_io_num = EXT_PIN_CLK, .quadwp_io_num = -1, .quadhd_io_num = -1,
        .max_transfer_sz = 3,
    };
    esp_err_t err = spi_bus_initialize(EXT_SPI_HOST, &bus, SPI_DMA_DISABLED);
    if (err != ESP_OK) return err;
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
    // CYD R20 already pulls MISO high. Another pull-up reduces low-level
    // margin across the B1 Pod's series protection resistor R7.
    err = gpio_set_pull_mode(EXT_PIN_MISO, GPIO_FLOATING);
#else
    err = gpio_set_pull_mode(EXT_PIN_MISO, GPIO_PULLUP_ONLY);
#endif
    if (err != ESP_OK) return err;
    const spi_device_interface_config_t device = {
        .clock_speed_hz = POD_SPI_HZ, .mode = 0, .spics_io_num = -1, .queue_size = 1,
    };
    return spi_bus_add_device(EXT_SPI_HOST, &device, &pod);
}

/* UI and gain tables retain their logical order. B1 routes LINE to CH0
 * and moves BIAS_HI through SCREEN to CH1..CH7 in physical row order. */
static unsigned adc_input(unsigned ch)
{
#ifdef POD_REV_B
    /* AIN0 line, AIN1 bias, AIN2 pedestal rail, AIN3 filament (both ranges),
     * AIN4 grid, AIN5 plate, AIN6 screen, AIN7 plate current. */
    static const uint8_t input[POD_CHANNEL_COUNT] = {1, 1, 3, 7, 4, 5, 6, 3, 0};
    return input[ch];
#elif defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
    return (ch + 1u) % POD_CHANNEL_COUNT;
#else
    return ch;
#endif
}

/* One conversion of a physical MCP3208 input. */
static esp_err_t convert_input(unsigned ch, unsigned *code)
{
    spi_transaction_t frame = {
        .length = 24,
        .flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA,
        /* MCP3208 start, single-ended, and channel select. */
#ifdef POD_REV_B
        .tx_data = {0x06 | (ch >> 2), (ch & 3) << 6, pod_control},
#else
        .tx_data = {0x06 | (ch >> 2), (ch & 3) << 6, 0},
#endif
    };
    gpio_set_level(EXT_PIN_CS, 0);
    esp_rom_delay_us(1);
    esp_err_t err = spi_device_polling_transmit(pod, &frame);
    gpio_set_level(EXT_PIN_CS, 1);
    esp_rom_delay_us(1);
    if (err != ESP_OK) return err;
    /* An undriven MISO is pulled high. A real reply has a low null bit. */
    if (frame.rx_data[1] & 0x10) return ESP_ERR_INVALID_RESPONSE;
    *code = ((frame.rx_data[1] & 0x0F) << 8) | frame.rx_data[2];
    return ESP_OK;
}

static esp_err_t convert(unsigned ch, unsigned *code) { return convert_input(adc_input(ch), code); }

static bool rectified_dc(unsigned ch)
{
#ifdef POD_CURRENT_CHANNEL
    if (ch == POD_CURRENT_CHANNEL) return true;
#endif
    return ch == 5 || ch == 6; // PLATE, SCREEN
}
static bool wave_channel(unsigned ch) { return pod_channels[ch].ac || rectified_dc(ch); }

static unsigned sample_count(unsigned ch)
{
    return ch == 0 || ch == 1 || ch == 5 || ch == 6 ? DC_SAMPLES : MAINS_SAMPLES; // BIAS, PLATE, SCREEN
}

#ifdef POD_REV_B
static bool filament_channel(unsigned ch) { return ch == POD_FIL_HI_CHANNEL || ch == POD_FIL_LO_CHANNEL; }

/* Set the range before sampling AIN1 (bias) or AIN3 (filament). Other
 * channels leave the register alone, so a range changes only around its own
 * two reads. U16 takes a new byte when CS rises: one frame carries it, then
 * the switch, the ADC filter and the stage settle. The outputs are undefined
 * until the first frame. */
static void select_range(unsigned ch)
{
    uint8_t next = pod_control;
    if (ch == POD_FIL_LO_CHANNEL) next |= POD_CTL_FIL_LO;
    else if (ch == POD_FIL_HI_CHANNEL) next &= (uint8_t)~POD_CTL_FIL_LO;
    else if (ch == POD_BIAS_LO_CHANNEL) next |= POD_CTL_BIAS_LO;
    else if (ch == POD_BIAS_HI_CHANNEL) next &= (uint8_t)~POD_CTL_BIAS_LO;
    if (next == pod_control && pod_control_sent) return;
    ++range_epoch;
    pod_control = next;
    unsigned code;
    convert(ch, &code);
    pod_control_sent = true;
    vTaskDelay(pdMS_TO_TICKS(POD_RANGE_SETTLE_MS));
}

typedef struct {
    double mean;
    unsigned min, max;
    bool ok;
} selftest_read_t;

typedef enum { SELFTEST_PASS, SELFTEST_FAIL, SELFTEST_SKIP } selftest_result_t;

static selftest_read_t selftest_read(unsigned input)
{
    selftest_read_t r = {.min = ADC_MAX_CODE};
    unsigned code, good = 0;
    double sum = 0;
    convert_input(input, &code); /* Discard the first conversion after switching inputs. */
    TickType_t tick = xTaskGetTickCount();
    for (unsigned i = 0; i < POD_SELFTEST_SAMPLES; ++i) {
        if (convert_input(input, &code) == ESP_OK) {
            ++good;
            sum += code;
            if (code < r.min) r.min = code;
            if (code > r.max) r.max = code;
        }
        xTaskDelayUntil(&tick, pdMS_TO_TICKS(1));
    }
    /* A few failed conversions are tolerated, as they are in normal reading. */
    r.ok = good >= POD_SELFTEST_SAMPLES - POD_SELFTEST_SAMPLES / 10;
    if (r.ok) r.mean = sum / good;
    return r;
}

/* Every channel output holds a pedestal of zero_code counts when VPED equals
 * VREF, whatever the input. Dropping VPED to the fraction f of VREF must lower
 * the mean code by zero_code * (1 - f). A reading on either rail, or one whose
 * first stage is under the op amp's low-rail limit, proves nothing and is
 * skipped. stage_base and stage_test are the readings of the channel's first
 * stage: the channel itself, except for the bias low range, whose first stage
 * is the bias high range. */
static selftest_result_t selftest_judge(double zero_code, double f, const selftest_read_t *base,
                                        const selftest_read_t *test, const selftest_read_t *stage_base,
                                        const selftest_read_t *stage_test)
{
    if (!base->ok || !test->ok) return SELFTEST_FAIL;
    const unsigned top = ADC_MAX_CODE - ADC_RAIL_MARGIN;
    if (base->max >= top || test->max >= top) return SELFTEST_SKIP;
    if (base->min < ADC_MIN_CODE || test->min < ADC_MIN_CODE) return SELFTEST_SKIP;
    if (stage_base->min < ADC_MIN_CODE || stage_test->min < ADC_MIN_CODE) return SELFTEST_SKIP;
    const double expected = zero_code * (1.0 - f);
    const double step = base->mean - test->mean;
    return fabs(step - expected) <= 0.05 * expected + 8.0 ? SELFTEST_PASS : SELFTEST_FAIL;
}

/* One attempt. Returns false if the Pod did not answer; a reply of all zeros
 * is a Pod without power, not an answer. The test compares two means taken
 * about 1.3 s apart, so an input that moves between them fails its channel:
 * pod_selftest() repeats the attempt for that reason. */
static bool selftest_attempt(const char **result)
{
    static selftest_read_t reads[2][POD_CHANNEL_COUNT];
    /* One buffer per channel: each only ever holds the same text, so the
     * display task may read one while a repeat of the test writes it. */
    static char text[POD_CHANNEL_COUNT][18];
    selftest_read_t vped[2];
    unsigned code;
    bool answered = true;
    for (unsigned pass = 0; pass < 2 && answered; ++pass) {
        if (pass) pod_control |= POD_CTL_SELFTEST;
        else pod_control &= (uint8_t)~POD_CTL_SELFTEST;
        /* Loads the control register. No reply here means no Pod: stop at once. */
        if (convert_input(POD_VPED_INPUT, &code) != ESP_OK) {
            answered = false;
            break;
        }
        pod_control_sent = true;
        pod_selftest_running = true;
        vTaskDelay(pdMS_TO_TICKS(POD_SELFTEST_SETTLE_MS));
        vped[pass] = selftest_read(POD_VPED_INPUT);
        if (!vped[pass].ok || vped[pass].max == 0) {
            answered = false;
            break;
        }
        for (unsigned ch = 0; ch < POD_CHANNEL_COUNT; ++ch) {
            select_range(ch);
            reads[pass][ch] = selftest_read(adc_input(ch));
        }
    }
    pod_control &= (uint8_t)~POD_CTL_SELFTEST;
    convert_input(POD_VPED_INPUT, &code);
    if (!answered) {
        pod_selftest_running = false;
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(POD_SELFTEST_SETTLE_MS));
    pod_selftest_running = false;

    const double f = vped[1].mean / 4096.0;
    const char *fault = NULL;
    printf("POD SELFTEST | VPED %.0f then %.0f counts, test level %.3f of VREF\n", vped[0].mean, vped[1].mean, f);
    if (vped[0].mean < POD_VPED_MIN_CODE) fault = "SELFTEST VPED";
    else if (f < 0.40 || f > 0.80) fault = "SELFTEST DIVIDER";
    for (unsigned ch = 0; ch < POD_CHANNEL_COUNT; ++ch) {
        const double zero = pod_channels[ch].zero_code;
        const unsigned stage = ch == POD_BIAS_LO_CHANNEL ? POD_BIAS_HI_CHANNEL : ch;
        const selftest_result_t result = selftest_judge(zero, f, &reads[0][ch], &reads[1][ch],
                                                        &reads[0][stage], &reads[1][stage]);
        printf("POD SELFTEST | %-8s %7.1f then %7.1f, step %6.1f, expected %6.1f | %s\n",
               pod_channels[ch].name, reads[0][ch].mean, reads[1][ch].mean,
               reads[0][ch].mean - reads[1][ch].mean, zero * (1.0 - f),
               result == SELFTEST_PASS ? "pass" : result == SELFTEST_FAIL ? "FAIL" : "not conclusive");
        if (result == SELFTEST_FAIL && !fault) {
            snprintf(text[ch], sizeof(text[ch]), "SELFTEST %s", pod_channels[ch].name);
            fault = text[ch];
        }
    }
    printf("POD SELFTEST | %s\n", fault ? fault : "passed");
    *result = fault;
    return true;
}

/* Returns false if the Pod did not answer, so the caller can try again.
 * A failed attempt is repeated before the fault is shown, because a supply
 * still rising or a control being turned fails a healthy channel. */
static bool pod_selftest(void)
{
    static bool silent;
    const char *fault = NULL;
    for (unsigned attempt = 0; attempt < POD_SELFTEST_ATTEMPTS; ++attempt) {
        if (!selftest_attempt(&fault)) {
            if (!silent) printf("POD SELFTEST | no reply\n");
            silent = true;
            return false;
        }
        silent = false;
        if (!fault) break;
    }
    pod_selftest_fault = fault;
    return true;
}

/* Once a frame: the pedestal rail must sit at VREF. Three low readings in a
 * row set the fault and one good reading clears it. The status LED is steady
 * when the self-test passed and the rail is up, and blinks otherwise. */
static void pod_monitor(void)
{
    static unsigned low_frames;
    unsigned code;
    convert_input(POD_VPED_INPUT, &code);
    if (convert_input(POD_VPED_INPUT, &code) == ESP_OK) {
        low_frames = code < POD_VPED_MIN_CODE ? low_frames + (low_frames < 3) : 0;
        pod_vped_low = low_frames >= 3;
    }
    if (pod_selftest_fault || pod_vped_low) pod_control ^= POD_CTL_LED;
    else pod_control |= POD_CTL_LED;
}
#else
static bool filament_channel(unsigned ch) { return ch == POD_FIL_HI_CHANNEL; }
#endif

/* Written only by the acquisition task. */
static pod_line_sample_t slot_samples[GROUP_SLOTS][MAINS_SAMPLES];
static int64_t group_start_us;

/* Sample up to four channels in rotation over one window. Unused slots stay
 * idle, so the spacing does not depend on the board. On Rev B a group may hold
 * only one channel with a range. */
static void sample_group(const unsigned group[GROUP_SLOTS], unsigned count, reading_frame_t *frame)
{
    reading_t *readings = frame->readings;
    uint32_t busy_us = 0, conversions = 0;
    unsigned code;
    for (unsigned slot = 0; slot < GROUP_SLOTS; ++slot) {
        const unsigned ch = group[slot];
        if (!pod_channel_enabled(ch)) continue;
        readings[ch] = (reading_t){.taken = true, .min = ADC_MAX_CODE};
#ifdef POD_REV_B
        select_range(ch);
#endif
    }
    for (unsigned slot = 0; slot < GROUP_SLOTS; ++slot) /* Discard the first round. */
        if (pod_channel_enabled(group[slot])) convert(group[slot], &code);

    ulTaskNotifyTake(pdTRUE, 0); /* Drop periods that passed since the last window. */
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const int64_t start_us = esp_timer_get_time();
    group_start_us = start_us;
    int64_t tick_us = start_us;
    for (unsigned i = 0; i < count * GROUP_SLOTS; ++i) {
        const unsigned slot = i % GROUP_SLOTS, ch = group[slot];
        if (pod_channel_enabled(ch)) {
            reading_t *r = &readings[ch];
            const uint32_t at_us = (uint32_t)(esp_timer_get_time() - start_us);
            const esp_err_t err = convert(ch, &code);
            const uint32_t took_us = (uint32_t)(esp_timer_get_time() - start_us) - at_us;
            busy_us += took_us;
            ++conversions;
            if (took_us > frame->convert_max_us) frame->convert_max_us = took_us;
            if (err == ESP_OK) {
                ++r->moments.n;
                r->moments.sum += code;
                r->moments.square += (uint64_t)code * code;
                if (code < r->min) r->min = code;
                if (code > r->max) r->max = code;
                slot_samples[slot][i / GROUP_SLOTS] = (pod_line_sample_t){at_us, code};
            } else if (err != ESP_ERR_INVALID_RESPONSE) {
                r->spi_error = true;
            }
        }
        /* Eight conversions per timer period, on absolute deadlines from its
         * start. Block once per period, which also lets the idle task run. A
         * missed period leaves a gap that the integrators see in the actual
         * timestamps and reject. */
        const unsigned next = (i + 1) % SLOTS_PER_TICK;
        if (next) {
            const int64_t wait = tick_us + next / GROUP_SLOTS * ROUND_INTERVAL_US +
                                 next % GROUP_SLOTS * SLOT_INTERVAL_US - esp_timer_get_time();
            if (wait > 0) esp_rom_delay_us((uint32_t)wait);
        } else {
            const uint32_t used_us = (uint32_t)(esp_timer_get_time() - tick_us);
            if (used_us > frame->used_max_us) frame->used_max_us = used_us;
            if (ulTaskNotifyTake(pdTRUE, portMAX_DELAY) > 1) ++frame->late_ticks;
            tick_us = esp_timer_get_time();
        }
    }
    if (conversions) frame->convert_us = busy_us / conversions;
}

/* Reduce one slot of the group just sampled. */
static void measure_slot(unsigned slot, unsigned ch, bool line_ac, double reference_hz, reading_t *r)
{
    const unsigned count = sample_count(ch);
    if (!pod_channel_enabled(ch) || r->moments.n != count) return;
    const pod_line_sample_t *s = slot_samples[slot];
    if (line_ac) r->line_valid = pod_line_measure(s, count, &r->line);
    else if (filament_channel(ch)) r->wave_valid = pod_filament_measure(s, count, reference_hz, &r->wave);
    else if (ch == POD_GRID_CHANNEL)
        r->wave_valid = pod_grid_measure(s, count, reference_hz, &r->wave, &r->grid_fundamental_counts);
    else if (wave_channel(ch)) r->wave_valid = pod_wave_measure(s, count, rectified_dc(ch), &r->wave);
}

#ifdef POD_WIFI
/* Offer the window just sampled to the PC, with the scale of each input. */
static void send_window(char kind, const unsigned group[GROUP_SLOTS], unsigned count, double hz,
                        const reading_frame_t *frame)
{
    if (!pod_net_connected()) return;
    pod_net_slot_t slots[GROUP_SLOTS];
    for (unsigned s = 0; s < GROUP_SLOTS; ++s) {
        const unsigned ch = group[s];
        slots[s] = (pod_net_slot_t){.channel = -1};
        if (!pod_channel_enabled(ch) || frame->readings[ch].moments.n != count) continue;
        const double offset = pod_cal_apply(ch, 0);
        slots[s] = (pod_net_slot_t){.channel = (int)ch, .zero_code = pod_channels[ch].zero_code,
            .per_code = pod_cal_apply(ch, POD_VOLTS_PER_CODE * pod_channels[ch].gain) - offset, .offset = offset,
            .unit = ch == POD_CURRENT_CHANNEL ? "mA" : "V"};
        if (ch == POD_LINE_CHANNEL && frame->line_ac) {
            /* Nominal T1 secondary volts; primary conversion and its separate
             * calibration index belong to evaluate_channel. */
            slots[s].per_code = POD_VOLTS_PER_CODE * pod_channels[ch].gain;
            slots[s].offset = 0;
            slots[s].unit = "V_secondary_nominal";
        }
    }
#ifdef POD_COMPUTED_GM
    const uint8_t buttons = frame->test.press.mask;
#else
    const uint8_t buttons = 0;
#endif
    pod_net_wave(kind, group_start_us, hz, buttons, count, slots, slot_samples);
}
#endif

/* LINE, grid, filament and plate current (or the B1 low filament range) over
 * the same 200 ms. The line frequency is then exactly that of the other
 * windows. Without a valid line, a periodic filament can supply it.
 * Returns the reference, or zero. */
static double read_mains_group(reading_frame_t *frame, unsigned fil_ch)
{
    const unsigned group[GROUP_SLOTS] = {POD_LINE_CHANNEL, POD_GRID_CHANNEL, fil_ch, 3u};
    reading_t *r = frame->readings;
    sample_group(group, MAINS_SAMPLES, frame);
    measure_slot(0, POD_LINE_CHANNEL, frame->line_ac, 0, &r[POD_LINE_CHANNEL]);
    const reading_t *line = &r[POD_LINE_CHANNEL];
    const double line_hz = frame->line_ac && line->line_valid ? line->line.frequency_hz : 0;
    measure_slot(2, fil_ch, false, line_hz, &r[fil_ch]);
    double grid_hz = line_hz;
    if (!grid_hz && frame->line_ac && r[fil_ch].wave_valid) grid_hz = r[fil_ch].wave.frequency_hz;
    measure_slot(1, POD_GRID_CHANNEL, false, grid_hz, &r[POD_GRID_CHANNEL]);
    measure_slot(3, 3u, false, 0, &r[3]);
#ifdef POD_COMPUTED_GM
    const double grid_step = POD_VOLTS_PER_CODE * pod_channels[POD_GRID_CHANNEL].gain;
    const double ip_step = POD_VOLTS_PER_CODE * pod_channels[POD_CURRENT_CHANNEL].gain;
    frame->gm_scale = (pod_gm_scale_t){
        .grid_v_per_code = pod_cal_apply(POD_GRID_CHANNEL, grid_step)-pod_cal_apply(POD_GRID_CHANNEL, 0),
        .current_ma_per_code = pod_cal_apply(POD_CURRENT_CHANNEL, ip_step)-pod_cal_apply(POD_CURRENT_CHANNEL, 0),
        .current_zero_code = pod_channels[POD_CURRENT_CHANNEL].zero_code,
        .current_offset_ma = pod_cal_apply(POD_CURRENT_CHANNEL, 0),
        .current_nominal_ma_per_code = ip_step,
        .rail_low = ADC_MIN_CODE, .rail_high = ADC_MAX_CODE-ADC_RAIL_MARGIN,
        .max_grid_peak_v = input_limits[POD_GRID_CHANNEL].max_peak_v, .max_current_peak_ma = POD_CURRENT_MAX_MA,
    };
    if (r[POD_GRID_CHANNEL].moments.n == MAINS_SAMPLES && r[POD_CURRENT_CHANNEL].moments.n == MAINS_SAMPLES)
        frame->test.gm = pod_gm_measure(slot_samples[1], MAINS_SAMPLES, slot_samples[3], MAINS_SAMPLES,
                                      grid_hz, &frame->gm_scale);
    else frame->test.gm.reason = "MISSING SAMPLES";
#endif
#ifdef POD_WIFI
    send_window('M', group, MAINS_SAMPLES, line_hz, frame);
#endif
    return line_hz;
}

/* Plate, screen and bias over the same 100 ms. */
static void read_dc_group(reading_frame_t *frame, unsigned bias_a, unsigned bias_b)
{
    const unsigned group[GROUP_SLOTS] = {5u, 6u, bias_a, bias_b};
    sample_group(group, DC_SAMPLES, frame);
    for (unsigned slot = 0; slot < 2; ++slot)
        measure_slot(slot, group[slot], false, 0, &frame->readings[group[slot]]);
#ifdef POD_WIFI
    send_window('D', group, DC_SAMPLES, 0, frame);
#endif
}

#ifdef POD_REV_B
/* A range on its own, for a switch, a check or calibration. */
static void read_range(reading_frame_t *frame, unsigned ch, double line_hz)
{
    const unsigned group[GROUP_SLOTS] = {ch, NO_CHANNEL, NO_CHANNEL, NO_CHANNEL};
    sample_group(group, sample_count(ch), frame);
    measure_slot(0, ch, false, line_hz, &frame->readings[ch]);
}

static bool range_value(unsigned ch, const reading_t *r, bool *clipped, double *value)
{
    *clipped = r->moments.n && (r->min < ADC_MIN_CODE || r->max > ADC_MAX_CODE - ADC_RAIL_MARGIN);
    *value = 0;
    if (*clipped || r->moments.n != sample_count(ch) || (wave_channel(ch) && !r->wave_valid)) return false;
    const pod_channel_t *c = &pod_channels[ch];
    const double counts = c->ac ? r->wave.rms_counts : (double)r->moments.sum / r->moments.n - c->zero_code;
    *value = fabs(counts * POD_VOLTS_PER_CODE * c->gain);
    return true;
}

/* The range in use has just been read. Read the other one too when the
 * choice needs it or when calibration wants both. Returns the one to show,
 * which this scan has always read. */
static unsigned settle_range(reading_frame_t *frame, pod_range_t *range, const pod_range_limits_t *limits,
                             unsigned hi_ch, unsigned lo_ch, double line_hz, bool check)
{
    bool clipped, hi_clipped;
    double lo, hi;
    if (range->high) {
        const bool valid = range_value(hi_ch, &frame->readings[hi_ch], &hi_clipped, &hi);
        pod_range_high(range, limits, valid, hi); /* takes effect on the next scan */
        if (frame->full) read_range(frame, lo_ch, line_hz);
        return hi_ch;
    }
    const bool lo_valid = range_value(lo_ch, &frame->readings[lo_ch], &clipped, &lo);
    pod_range_action_t action = pod_range_low(range, limits, lo_valid, clipped, lo);
    if (action == POD_RANGE_KEEP && (check || frame->full)) action = POD_RANGE_CHECK;
    if (action == POD_RANGE_KEEP) return lo_ch;
    read_range(frame, hi_ch, line_hz);
    const bool hi_valid = range_value(hi_ch, &frame->readings[hi_ch], &hi_clipped, &hi);
    pod_range_compare(range, limits, action, lo_valid, lo, hi_valid, hi);
    return range->high ? hi_ch : lo_ch;
}
#endif

static int tile_x(unsigned tile) { return 8 + (int)(tile % 2u) * 240; }
static int tile_y(unsigned tile) { return TILE_Y0 + (int)(tile / 2u) * TILE_HEIGHT; }

static void draw_tile_label(unsigned tile, bool calibrated)
{
    if (previous_cal[tile] == (int8_t)calibrated) return;
    previous_cal[tile] = (int8_t)calibrated;
    const pod_ui_theme_t *theme = pod_cal_ui_theme();
    const int x = tile_x(tile), y = tile_y(tile);
    if (tile == TILE_GM) {
        // The LCD font is ASCII. Tighten the side bearings and lower the m in Gâ‚˜.
        int pos = x;
        for (const char *c = tile_names[tile]; *c; ++c) {
            if (*c == ' ') { pos += 6; continue; }
            const char glyph[] = {*c, '\0'};
            lcd_text(FONT_SMALL, pos, y + (*c == 'm' && c[1] == ')' ? 4 : 0),
                     glyph, theme->label, theme->bg);
            pos += 11;
        }
        return;
    }
    int end = lcd_text(FONT_SMALL, x, y, tile_names[tile], theme->label, theme->bg);
    lcd_text(FONT_SMALL, end, y, calibrated ? " *" : "  ", theme->label, theme->bg);
}

static void draw_switch_box(unsigned index, bool found, bool pressed)
{
    const pod_ui_theme_t *theme = pod_cal_ui_theme();
    const int x = 2 + (int)index * SWITCH_BOX_STRIDE;
    const int y = SWITCH_BOX_Y;
    const char *name = pod_switches_name(index);
    const int tw = (int)strlen(name) * lcd_font_width(FONT_SMALL);
    const int th = lcd_font_height(FONT_SMALL);
    const int tx = x + (SWITCH_BOX_W - tw) / 2;
    const int ty = y + (SWITCH_BOX_H - th) / 2;

    if (found && pressed) {
        lcd_fill(x, y, SWITCH_BOX_W, SWITCH_BOX_H, theme->sw_hi_bg);
        lcd_text(FONT_SMALL, tx, ty, name, theme->sw_hi_fg, theme->sw_hi_bg);
    } else {
        const uint16_t edge = found ? theme->dim : theme->rule;
        const uint16_t fg = found ? theme->text : theme->dim;
        lcd_fill(x, y, SWITCH_BOX_W, SWITCH_BOX_H, edge);
        lcd_fill(x + 2, y + 2, SWITCH_BOX_W - 4, SWITCH_BOX_H - 4, theme->bg);
        lcd_text(FONT_SMALL, tx, ty, name, fg, theme->bg);
    }
}

static const char *switch_fault(pod_switches_status_t status)
{
    switch (status) {
    case POD_SW_SDA_LOW: return "SDA LOW";
    case POD_SW_SCL_LOW: return "SCL LOW";
    case POD_SW_BOTH_LOW: return "SDA/SCL LOW";
    default: return "OFFLINE";
    }
}

static bool switches_changed(pod_switches_state_t a, pod_switches_state_t b)
{
    return a.status != b.status || a.raw != b.raw;
}

static void draw_switch_status(pod_switches_state_t state, bool label_changed)
{
    const pod_ui_theme_t *theme = pod_cal_ui_theme();
    const bool ok = state.status == POD_SW_OK;
    // The two home buttons leave 210 pixels. Tighten the label only and
    // keep all seven status characters at the normal 12-pixel spacing.
    if (label_changed) {
        lcd_fill(152, 0, 210, FONT_SMALL_H, theme->bg);
        if (state.status == POD_SW_BOTH_LOW) {
            lcd_text(FONT_SMALL, 167, 0, "I2C SDA/SCL LOW", theme->warn, theme->bg);
            return;
        }
        int x = 152;
        for (const char *c = "SwitchSense"; *c; ++c) {
            const char glyph[] = {*c, 0};
            lcd_text(FONT_SMALL, x, 0, glyph, theme->text, theme->bg);
            x += *c == 'w' ? 12 : *c == 'i' ? 10 : 11;
        }
    }
    char raw[8];
    if (ok) snprintf(raw, sizeof(raw), "OK 0x%02X", (unsigned)state.raw);
    lcd_text(FONT_SMALL, 278, 0, ok ? raw : switch_fault(state.status),
             ok ? theme->sw_hi_bg : theme->warn, theme->bg);
}

static void draw_switches(pod_switches_state_t state, bool force)
{
    if (!force && shown_switches_valid && !switches_changed(state, shown_switches)) return;
    const bool found = state.status == POD_SW_OK;
    const bool redraw = force || !shown_switches_valid || state.status != shown_switches.status;
    draw_switch_status(state, redraw);
    for (unsigned i = 0; i < POD_SWITCH_COUNT; ++i) {
        if (redraw || ((state.pressed_mask ^ shown_switches.pressed_mask) & (1u << i))) {
            draw_switch_box(i, found, (state.pressed_mask >> i) & 1u);
        }
    }
    shown_switches = state;
    shown_switches_valid = true;
}

static void draw_line_frequency(bool show, bool valid, double hz)
{
    char text[sizeof(previous_frequency)] = "        ";
    if (show) {
        if (valid) snprintf(text, sizeof(text), "%5.2f Hz", hz);
        else snprintf(text, sizeof(text), "  --- Hz");
    }
    if (!strcmp(previous_frequency, text) && previous_frequency_valid == valid) return;
    strcpy(previous_frequency, text);
    previous_frequency_valid = valid;
    const pod_ui_theme_t *theme = pod_cal_ui_theme();
    lcd_text(FONT_SMALL, 376, tile_y(TILE_LINE), text, theme->digits, theme->bg);
}

// Keep the original 24-pixel-wide digits. Only rows 6..33 contain ink
// for numbers, decimal points and minus signs in the 48-row medium font.
typedef struct {
    const char *text;
    int top;
    uint16_t fg, bg;
} number_row_t;

static void number_row(int y, uint16_t *pixels, void *context)
{
    const number_row_t *row = context;
    const int stride = (FONT_MEDIUM_W + 7) / 8;
    const int line = y - row->top + 4;
    for (const char *c = row->text; *c; ++c) {
        const char *glyph = strchr(font_medium_chars, *c);
        const int index = glyph ? (int)(glyph - font_medium_chars) : 0;
        const uint8_t *bits = font_medium_bits + (index * FONT_MEDIUM_H + line) * stride;
        for (int x = 0; x < FONT_MEDIUM_W; ++x)
            *pixels++ = (bits[x / 8] & (0x80 >> (x % 8))) ? row->fg : row->bg;
    }
}

static void draw_number(unsigned tile, const char *text, const char *unit)
{
    const pod_ui_theme_t *theme = pod_cal_ui_theme();
    const int x = tile_x(tile), top = tile_y(tile) + 23;
    number_row_t row = {text, top, theme->digits, theme->bg};
    lcd_rows(x, top, (int)strlen(text) * FONT_MEDIUM_W, 32, number_row, &row);
    const int ux = x + 176, uy = top + 7;
    lcd_text(FONT_SMALL, ux, uy, unit, theme->digits, theme->bg);
    if (tile == TILE_GM) {
        // Extend the left stroke of ASCII u below the baseline to form µmho.
        lcd_fill(ux + 1, uy + 12, 2, 10, theme->digits);
    }
}

static void draw_layout(pod_switches_state_t sw_state)
{
#ifdef POD_COMPUTED_GM
    test_redraw = true;
#endif
    const pod_ui_theme_t *theme = pod_cal_ui_theme();
    memset(previous_value, 0, sizeof(previous_value));
    memset(previous_cal, -1, sizeof(previous_cal));
    previous_frequency[0] = '\0';
    previous_status[0] = '\0';
    shown_switches_valid = false;

    lcd_fill(0, 0, lcd_width(), lcd_height(), theme->bg);
    lcd_fill(0, TOP_RULE_Y, 480, 1, theme->rule);
    pod_cal_ui_draw_home_controls();
    lcd_fill(239, TILE_Y0, 1, SWITCH_RULE_Y - TILE_Y0, theme->rule);
    for (int row = 1; row < 4; ++row)
        lcd_fill(0, TILE_Y0 + row * TILE_HEIGHT - 1, 480, 1, theme->rule);
    lcd_fill(0, SWITCH_RULE_Y, 480, 1, theme->rule);

    draw_tile_label(TILE_BIAS, pod_cal_valid(bias_hi_active ? 0u : 1u));
#ifdef POD_REV_B
    draw_tile_label(TILE_FILAMENT, pod_cal_valid(fil_hi_active ? POD_FIL_HI_CHANNEL : POD_FIL_LO_CHANNEL));
#elif defined(POD_OBSOLETE_INTERNAL)
    draw_tile_label(TILE_FILAMENT, pod_cal_valid(fil_hi_active ? 2u : 3u));
#else
    draw_tile_label(TILE_FILAMENT, pod_cal_valid(2u));
#endif
    draw_tile_label(TILE_GRID, pod_cal_valid(4u));
    draw_tile_label(TILE_PLATE, pod_cal_valid(5u));
    draw_tile_label(TILE_SCREEN, pod_cal_valid(6u));
    draw_tile_label(TILE_LINE, pod_cal_valid(pod_cal_line_enabled() ? POD_LINE_CAL_CHANNEL : POD_LINE_CHANNEL));

#ifdef POD_CURRENT_CHANNEL
    draw_tile_label(TILE_CURRENT, pod_cal_valid(POD_CURRENT_CHANNEL));
#else
    draw_tile_label(TILE_CURRENT, false);
#endif
    draw_tile_label(TILE_GM, false);
    draw_number(TILE_CURRENT, "    ---", "mA");
    draw_number(TILE_GM, "    ---", "umho");
    draw_line_frequency(pod_cal_line_enabled(), false, 0.0);
    draw_switches(sw_state, true);
}

static void draw_status(const char *status, bool warning)
{
    const pod_ui_theme_t *theme = pod_cal_ui_theme();
    if (!strcmp(previous_status, status)) return;
    snprintf(previous_status, sizeof(previous_status), "%s", status);
    // The gap between the two touch targets fits 17 small characters.
    const int width = (int)strlen(previous_status) * lcd_font_width(FONT_SMALL);
    lcd_fill(152, FONT_SMALL_H, 210, FONT_SMALL_H, theme->bg);
    lcd_text(FONT_SMALL, 152 + (210 - width) / 2, FONT_SMALL_H, previous_status,
             warning ? theme->warn : theme->dim, theme->bg);
}

static bool exceeds_input_range(unsigned ch, const reading_t *r, double volts)
{
    if (volts < input_limits[ch].min_v || volts > input_limits[ch].max_v) return true;
    const pod_channel_t *c = &pod_channels[ch];
    if (!c->ac) return false;
    const double peak = fmax(c->zero_code - r->min, r->max - c->zero_code);
    return peak * POD_VOLTS_PER_CODE * c->gain > input_limits[ch].max_peak_v;
}

static bool log_scan; /* Serial reports are limited to about one a second. */

static channel_eval_t evaluate_channel(unsigned ch, const reading_t *r, const char *bus_fault, bool line_ac)
{
    const pod_channel_t *c = &pod_channels[ch];
    const char *unit = pod_unit(ch, c->ac || line_ac);
    const char *name = line_ac ? "LINE_AC" : c->name;
    const unsigned cal_channel = line_ac ? POD_LINE_CAL_CHANNEL : ch;
    const unsigned expected = sample_count(ch);
    const char *fault = bus_fault;
    const char *detail = bus_fault;
    if (bus_fault && !strcmp(bus_fault, "BUS FAULT"))
        detail = r->max == 0 ? "BUS ALL ZERO" : "BUS ALL HIGH";
    if (!fault && r->spi_error) { fault = "SPI ERROR"; detail = "SPI TRANSFER ERROR"; }
    if (!fault && !r->moments.n) { fault = no_reply_status; detail = "NO ADC REPLY"; }
    if (!fault && (r->min < ADC_MIN_CODE || r->max > ADC_MAX_CODE - ADC_RAIL_MARGIN)) {
        fault = overload_status;
        detail = r->min < ADC_MIN_CODE ? (r->max > ADC_MAX_CODE - ADC_RAIL_MARGIN ?
                 "ADC BOTH RAILS" : "ADC LOW RAIL") : "ADC HIGH RAIL";
    }
#ifdef POD_CURRENT_CHANNEL
    // A clipped crest invalidates even a small mean or an unrecognizable waveform.
    if (!fault && ch == POD_CURRENT_CHANNEL) {
        const double step = POD_VOLTS_PER_CODE * c->gain;
        const double lo = (r->min - c->zero_code) * step;
        const double hi = (r->max - c->zero_code) * step;
        const double limit = input_limits[ch].max_peak_v;
        if (lo < -limit || hi > limit) { fault = overload_status; detail = "IP RAW SPAN LIMIT"; }
        else if (pod_cal_apply(ch, lo) < -limit || pod_cal_apply(ch, hi) > limit) {
            fault = overload_status; detail = "IP CAL SPAN LIMIT";
        }
    }
#endif
    // Test the whole J5 waveform before rejecting an unstable lock or
    // selecting just its fundamental. Strong ripple can exceed the input range.
    if (!fault && ch == POD_GRID_CHANNEL) {
        const double total = r->wave.rms_counts * POD_VOLTS_PER_CODE * c->gain;
        const double calibrated = pod_cal_apply(ch, total);
        if (exceeds_input_range(ch, r, calibrated)) {
            fault = overload_status;
            detail = calibrated < input_limits[ch].min_v || calibrated > input_limits[ch].max_v ?
                     "GRID CAL RMS LIMIT" : "GRID RAW PEAK LIMIT";
        }
    }
    if (!fault && r->moments.n != expected) { fault = "UNSTABLE"; detail = "MISSING SAMPLES"; }
    if (!fault && line_ac && !r->line_valid) {
        fault = r->max - r->min < 120 ? "NO LINE" : "BAD LINE";
        detail = r->max - r->min < 120 ? "LINE SIGNAL TOO LOW" : "LINE WAVE UNSTABLE";
    }
    if (!fault && wave_channel(ch) && !r->wave_valid) {
        fault = "UNSTABLE";
        detail = ch == POD_GRID_CHANNEL ? "GRID LOCK UNSTABLE" :
                 filament_channel(ch) ? "FIL WAVE UNSTABLE" : "DC WAVE UNSTABLE";
#ifdef POD_CURRENT_CHANNEL
        if (ch == POD_CURRENT_CHANNEL) detail = "IP WAVE UNSTABLE";
#endif
    }
#ifdef POD_A_CURRENT
    if (!fault && ch == POD_CURRENT_CHANNEL && !want_full) {
        if (!pod_cal_valid(ch)) { fault = "IP CAL REQUIRED"; detail = fault; }
        else if (!r->wave.cycles) { fault = "NO IP WAVEFORM"; detail = fault; }
    }
#endif

    channel_eval_t out = {
        .fault = fault,
        .calibrated = pod_cal_valid(cal_channel),
        .line_ac = line_ac,
        .sample = {.raw_min = r->min, .raw_max = r->max, .count = r->moments.n, .expected = expected},
    };
    double mean = 0;
    if (!fault) {
        mean = wave_channel(ch) ? r->wave.mean_counts : (double)r->moments.sum / r->moments.n;
        const double raw = ch == POD_GRID_CHANNEL ? r->grid_fundamental_counts :
                           line_ac ? r->line.rms_counts :
                           c->ac ? r->wave.rms_counts : mean - c->zero_code;
        out.sample.nominal_v = raw * POD_VOLTS_PER_CODE * c->gain;
        if (line_ac) out.sample.nominal_v *= POD_LINE_NOMINAL_SCALE;
        out.volts = pod_cal_apply(cal_channel, out.sample.nominal_v);
        if (line_ac) {
            if (out.sample.nominal_v > 160) { fault = overload_status; detail = "LINE NOMINAL >160 V"; }
            else if (out.calibrated && out.volts > POD_LINE_MAX_V) { fault = overload_status; detail = "LINE CAL >135.5 V"; }
            else if (out.calibrated && out.volts <= 0) { fault = "BAD LINE"; detail = "LINE CAL <=0 V"; }
        } else if (exceeds_input_range(ch, r, out.volts)) {
            fault = overload_status;
            detail = out.volts < input_limits[ch].min_v || out.volts > input_limits[ch].max_v ?
                     "CAL VALUE LIMIT" : "RAW AC PEAK LIMIT";
        }
        out.fault = fault;
        out.sample.valid = !fault;
        out.sample.calibratable = out.sample.valid;
    }
    out.sample.rejection = fault ? (detail ? detail : fault) : NULL;

    if (!log_scan) return out;
    if (out.fault) {
        char raw[40];
        pod_cal_sample_raw(raw, sizeof(raw), &out.sample);
        printf("  %-8s %s | %s | AIN%u %s\n", name, out.fault,
               pod_cal_sample_reason(&out.sample), adc_input(ch), raw);
    } else if (line_ac && !out.calibrated) {
        printf("  %-8s CAL REQUIRED | %.1f Hz | %lu/%u valid\n", name,
               r->line.frequency_hz, (unsigned long)r->moments.n, expected);
    } else {
        printf("  %-8s %+.4f %s%s | mean %.1f | %u..%u | %lu/%u valid%s\n",
               name, out.volts, unit, c->ac || line_ac ? " RMS" : "", mean, r->min, r->max,
               (unsigned long)r->moments.n, expected, out.calibrated ? " | CAL" : "");
    }
    return out;
}

#ifndef POD_REV_B
static unsigned select_bias_channel(const channel_eval_t *hi, const channel_eval_t *lo)
{
    if (lo->fault) {
        bias_hi_active = true;
    } else if (hi->sample.valid && fabs(hi->volts) > bias_up) {
        bias_hi_active = true;
    } else if (hi->sample.valid && fabs(hi->volts) > 2.0 && fabs(lo->volts) < 0.3) {
        bias_hi_active = true;
    } else if (bias_hi_active) {
        if (hi->sample.valid && fabs(hi->volts) < bias_down && fabs(lo->volts) < bias_low_guard) {
            bias_hi_active = false;
        }
    } else if (fabs(lo->volts) > bias_low_guard + 0.5) {
        bias_hi_active = true;
    }
    return bias_hi_active ? 0u : 1u;
}
#endif

#ifdef POD_OBSOLETE_INTERNAL
static unsigned select_filament_channel(const channel_eval_t *hi, const channel_eval_t *lo)
{
    if (lo->fault) {
        fil_hi_active = true;
    } else if (hi->sample.valid && hi->volts > fil_up) {
        fil_hi_active = true;
    } else if (hi->sample.valid && hi->volts > 2.0 && lo->volts < 0.5) {
        fil_hi_active = true;
    } else if (fil_hi_active) {
        if (hi->sample.valid && hi->volts < fil_down && lo->volts < fil_low_guard) {
            fil_hi_active = false;
        }
    } else if (lo->volts > fil_low_guard + 0.5) {
        fil_hi_active = true;
    }
    return fil_hi_active ? 2u : 3u;
}

#endif

static void draw_tile(unsigned tile, unsigned ch, const channel_eval_t *ev)
{
    const pod_channel_t *c = &pod_channels[ch];
    const char *unit = pod_unit(ch, c->ac || ev->line_ac);
    const bool no_reply = ev->fault && !strcmp(ev->fault, no_reply_status);
    const bool overload = ev->fault == overload_status;
    const bool cal_reqd = !ev->fault && ev->line_ac && !ev->calibrated;

    char text[sizeof(previous_value[0])];
    if (no_reply) {
        snprintf(text, sizeof(text), "    ---");
    } else if (ev->fault) {
        snprintf(text, sizeof(text), "%s", pod_message(ev->fault));
    } else if (cal_reqd) {
        snprintf(text, sizeof(text), "%s", pod_message("CAL REQD"));
    } else {
        double shown_v = tile == TILE_BIAS ? -ev->volts : ev->volts;
        const double abs_v = fabs(shown_v);
        const int decimals = tile != TILE_CURRENT && abs_v >= 10.0 ? 1 : 2;
        if (tile == TILE_BIAS && abs_v < (decimals == 2 ? 0.005 : 0.05)) shown_v = 0.0;
        snprintf(text, sizeof(text), "%7.*f", decimals, shown_v);
    }

    draw_tile_label(tile, ev->calibrated);
    if (!strcmp(previous_value[tile], text)) return;

    const pod_ui_theme_t *theme = pod_cal_ui_theme();
    strcpy(previous_value[tile], text);
    const bool warning = (ev->fault != NULL && !no_reply) || cal_reqd;
    const int x = tile_x(tile), y = tile_y(tile);
    if (warning) {
        const uint16_t bg = overload ? RGB565(176, 0, 0) : theme->bg;
        const uint16_t fg = overload ? RGB565(255, 255, 255) : theme->warn;
        const char *msg = text + strspn(text, " ");
        lcd_fill(x, y + 23, 224, 32, bg);
        lcd_text(FONT_SMALL, x + (224 - (int)strlen(msg) * FONT_SMALL_W) / 2,
                 y + 29, msg, fg, bg);
    } else {
        lcd_fill(x + 168, y + 23, 56, 32, theme->bg);
        draw_number(tile, text, unit);
    }
}

static void log_switches(pod_switches_state_t state)
{
    if (state.status != POD_SW_OK) {
        printf("POD SWITCHES | I2C 0x20 | %s\n", switch_fault(state.status));
        return;
    }
    printf("POD SWITCHES | I2C 0x20 | OK 0x%02X |", (unsigned)state.raw);
    for (unsigned i = 0; i < POD_SWITCH_COUNT; ++i) {
        printf(" %s=%u", pod_switches_name(i), (unsigned)((state.pressed_mask >> i) & 1u));
    }
    printf("\n");
}

#ifdef POD_COMPUTED_GM
static void draw_test(void)
{
    static char last[160];
    char key[160];
    snprintf(key, sizeof(key), "%s %d %d %d %.6f %.6f %.6f %lu %d %.6f", test_state.status ? test_state.status : "",
             test_state.result_valid, test_state.hold, test_state.gas_complete, test_state.gm_average.shown,
             test_state.delta_bias_v, test_state.delta_ip_ma, (unsigned long)test_state.delta_valid,
             test_state.gm_diagnostic, test_state.result.gm.us);
    if (!test_redraw && !strcmp(key, last)) return;
    snprintf(last, sizeof(last), "%s", key);
    test_redraw = false;
    const pod_ui_theme_t *theme = pod_cal_ui_theme();
    const int x = tile_x(TILE_GM), y = tile_y(TILE_GM);
    /* The heading is drawn once with the layout and never changes. Live or
     * held is shown in the status line. */
    lcd_fill(x, y+23, 224, 33, theme->bg);
    const bool p4 = test_state.result_valid && test_state.result.gm.valid &&
        (test_state.result.press.mask == TEST_P4NL || test_state.result.press.mask == TEST_P4L);
    if (p4) {
        char value[16];
        if (fabs(test_state.gm_average.shown) < 1000000) {
            /* Adding zero turns a rounded -0 into 0. */
            snprintf(value, sizeof(value), "%7.0f", round(test_state.gm_average.shown) + 0.0);
            draw_number(TILE_GM, value, "uS");
        } else lcd_text(FONT_SMALL, x, y+27, "Value in log", theme->warn, theme->bg);
        if (test_state.hold) {
            channel_eval_t held = {.sample.valid = true, .volts = test_state.result.gm.ip_mean_ma, .calibrated = true};
            draw_tile(TILE_CURRENT, POD_CURRENT_CHANNEL, &held);
        }
    } else if (test_state.gm_diagnostic) {
        char value[19];
        snprintf(value, sizeof(value), "%+.0f uS ?", round(test_state.result.gm.us) + 0.0);
        lcd_text(FONT_SMALL, x, y+27, value, theme->warn, theme->bg);
    } else if (test_state.gas_complete && test_state.result_valid) {
        /* Bias change, then plate current change, in the 18 characters available. */
        char delta[32];
        if (test_state.delta_valid & (1u << COND_IP))
            snprintf(delta, sizeof(delta), "%+.3fV %+.2fmA", test_state.delta_bias_v, test_state.delta_ip_ma);
        else snprintf(delta, sizeof(delta), "%+.3fV Ip ---", test_state.delta_bias_v);
        delta[18] = '\0';
        lcd_text(FONT_SMALL, x, y+27, delta, theme->digits, theme->bg);
    } else {
        lcd_text(FONT_SMALL, x, y+27, pod_message(test_state.status),
                 pod_message_quiet(test_state.status) ? theme->dim : theme->warn, theme->bg);
    }
}

static void report_test(const reading_frame_t *frame, const channel_eval_t eval[POD_CHANNEL_COUNT], unsigned bias_ch, unsigned fil_ch)
{
    pod_test_observation_t o = frame->test;
    const unsigned channels[COND_COUNT] = {bias_ch, fil_ch, 5, 6,
                                          POD_LINE_CHANNEL, POD_CURRENT_CHANNEL, POD_GRID_CHANNEL};
    for (unsigned j = 0; j < COND_COUNT; ++j) {
        const unsigned ch = channels[j];
        if (eval[ch].sample.valid) o.valid |= 1u << j;
        if (eval[ch].calibrated) o.calibrated |= 1u << j;
        o.conditions[j] = eval[ch].sample.valid ? (j == COND_BIAS ? -eval[ch].volts : eval[ch].volts) : NAN;
    }
    o.bias_ch = bias_ch;
    o.fil_ch = fil_ch;
    if (!o.valid) o.fault = "INPUT INVALID";
    if (frame->full || test_inhibited()) o.fault = "TEST INHIBITED";
    if (!frame->line_ac) o.fault = "LINE AC REQUIRED";
    /* Only independently calibrated grid and current determine the response
     * scale; all environmental conditions must be valid, with their individual
     * calibration flags retained. Uncalibrated conditions remain nominal. */
    if (o.press.mask == TEST_P4NL || o.press.mask == TEST_P4L) {
        if (o.valid != (1u << COND_COUNT)-1) o.fault = "INPUT INVALID";
        if (!eval[POD_GRID_CHANNEL].calibrated || !eval[POD_CURRENT_CHANNEL].calibrated) o.fault = "GM CAL REQUIRED";
    }
    pod_test_frame(&test_state, &o, esp_timer_get_time());
    /* HOLD reports carry the captured conditions and timestamps, rather than
     * pairing a retained Gm with newly sampled released-button voltages. */
    if (test_state.hold && test_state.result_valid) o = test_state.result;
    if (log_scan || test_state.result_valid || pod_net_connected()) {
        printf(POD_TEST_PROFILE " TEST t=%lld start=%lld end=%lld epoch=%lu mask=0x%02x state=%s | %s | valid=0x%02lx cal=0x%02lx bias_ch=%u fil_ch=%u\n",
               (long long)esp_timer_get_time(), (long long)o.start_us, (long long)o.end_us,
               (unsigned long)o.press.epoch, o.press.mask, test_state.status, pod_test_context(o.press.mask),
               (unsigned long)o.valid, (unsigned long)o.calibrated, o.bias_ch, o.fil_ch);
        printf(POD_TEST_PROFILE " CONDITIONS bias_V=%+.5f fil_Vrms=%.5f plate_Vmean=%+.5f screen_Vmean=%+.5f adjusted_primary_Vrms=%.5f shunt_Ip_mA=%+.5f grid_Vrms=%.6f | selector=UNKNOWN path=UNVERIFIED plate_cap=BYPASS_POSSIBLE\n",
               o.conditions[0], o.conditions[1], o.conditions[2], o.conditions[3], o.conditions[4], o.conditions[5], o.conditions[6]);
        if (o.press.mask == TEST_P4NL || o.press.mask == TEST_P4L)
            printf(POD_TEST_PROFILE " GRID WAVE %s | fundamental_Vrms=%.6f ripple_Vrms=%.6f other_Vrms=%.6f\n",
                   o.gm.reason ? o.gm.reason : "NONE", o.gm.grid_rms_v, o.gm.grid_ripple_rms_v, o.gm.grid_other_rms_v);
        if (test_state.gm_diagnostic)
            printf(POD_TEST_PROFILE " GM DIAGNOSTIC us=%+.6f quadrature_us=%+.6f | no measurable response / current path unverified | fundamental_peak_mA=%.6f diagnostic_floor_mA=%.6f held=0\n",
                   o.gm.us, o.gm.quadrature_us, o.gm.current_fundamental_ma, o.gm.response_floor_ma);
        if (o.gm.valid && test_state.result_valid &&
            (o.press.mask == TEST_P4NL || o.press.mask == TEST_P4L))
            printf(POD_TEST_PROFILE " GM COMPUTED PROVISIONAL us=%+.6f quadrature_us=%+.6f Ip_mean_mA=%+.6f grid_Vrms=%.7f hz=%.6f cycles=%u n=%u window_us=%.1f residual_mA=%.6f grid_V_per_code=%.9g current_mA_per_code=%.9g current_zero=%.5f current_offset_mA=%+.6f current_cal=" POD_CURRENT_CAL_NAMESPACE " grid_cal=" POD_VOLTAGE_CAL_NAMESPACE " shown_us=%+.1f averaged=%u\n",
                   o.gm.us, o.gm.quadrature_us, o.gm.ip_mean_ma, o.gm.grid_rms_v, o.gm.hz, o.gm.cycles,
                   o.gm.samples, o.gm.duration_us, o.gm.current_residual_ma, frame->gm_scale.grid_v_per_code,
                   frame->gm_scale.current_ma_per_code, frame->gm_scale.current_zero_code, frame->gm_scale.current_offset_ma,
                   test_state.gm_average.shown, test_state.gm_average.n);
        if (test_state.gas_complete && test_state.result_valid)
            printf(POD_TEST_PROFILE " GAS baseline_t=%lld second_t=%lld delta_bias_V=%+.6f delta_shunt_Ip_mA=%+.6f delta_valid=0x%lx | grid_current=UNMEASURED factory_pass_fail=MANUAL\n",
                   (long long)test_state.baseline.end_us, (long long)o.end_us, test_state.delta_bias_v,
                   (test_state.delta_valid & (1u << COND_IP)) ? test_state.delta_ip_ma : NAN,
                   (unsigned long)test_state.delta_valid);
    }
}
#endif

static void report(const reading_frame_t *frame, bool show)
{
    const reading_t *r = frame->readings;
    unsigned replies = 0;
    bool all_zero = true, all_full = true, spi_error = false;
    for (unsigned ch = 0; ch < POD_CHANNEL_COUNT; ++ch) {
        if (!r[ch].taken) continue;
        replies += r[ch].moments.n;
        all_zero &= r[ch].moments.n && r[ch].max == 0;
        all_full &= r[ch].moments.n && r[ch].min == ADC_MAX_CODE;
        spi_error |= r[ch].spi_error;
    }
    const char *bus_fault = NULL;
    if (!replies) bus_fault = spi_error ? "SPI ERROR" : no_reply_status;
    else if (all_zero || all_full) bus_fault = "BUS FAULT";

    static TickType_t last_log;
    static unsigned scans; /* drawn since the last report */
    ++scans;
    const TickType_t now = xTaskGetTickCount();
    log_scan = !last_log || now - last_log >= LOG_TICKS;
    if (log_scan) {
        printf("POD INPUTS | %s | %.2f scans/s | conversion %u us, max %u | %u us of each ms, %u late\n",
               bus_fault ? bus_fault : "MCP3208 responding",
               last_log ? scans * 1000.0 / pdTICKS_TO_MS(now - last_log) : 0.0,
               frame->convert_us, frame->convert_max_us, frame->used_max_us, frame->late_ticks);
        last_log = now;
        scans = 0;
    }
    channel_eval_t eval[POD_CHANNEL_COUNT] = {0};
    pod_cal_sample_t samples[POD_CHANNEL_COUNT] = {0};
    for (unsigned ch = 0; ch < POD_CHANNEL_COUNT; ++ch) {
        samples[ch] = (pod_cal_sample_t){.rejection = "NOT SAMPLED", .expected = sample_count(ch)};
        if (!r[ch].taken) continue;
        eval[ch] = evaluate_channel(ch, &r[ch], bus_fault, frame->line_ac && ch == POD_LINE_CHANNEL);
        samples[ch] = eval[ch].sample;
    }
    if (!show) {
        if (frame->full) pod_cal_ui_frame(samples, frame->started);
        return;
    }

#ifdef POD_REV_B
    const unsigned bias_ch = frame->bias_ch, fil_ch = frame->fil_ch;
    bias_hi_active = bias_ch == POD_BIAS_HI_CHANNEL;
    fil_hi_active = fil_ch == POD_FIL_HI_CHANNEL;
#else
    const unsigned bias_ch = select_bias_channel(&eval[0], &eval[1]);
#endif
#ifdef POD_REV_B
#elif defined(POD_OBSOLETE_INTERNAL)
    const unsigned fil_ch = select_filament_channel(&eval[2], &eval[3]);
#else
    const unsigned fil_ch = 2u;
#endif
#ifdef POD_COMPUTED_GM
    report_test(frame, eval, bias_ch, fil_ch);
#endif
#ifdef POD_CURRENT_CHANNEL
#ifdef POD_COMPUTED_GM
    if (test_state.result_valid && test_state.result.gm.valid &&
        (test_state.result.press.mask == TEST_P4NL || test_state.result.press.mask == TEST_P4L)) {
        channel_eval_t held = {.sample.valid = true, .volts = test_state.result.gm.ip_mean_ma, .calibrated = true};
        draw_tile(TILE_CURRENT, POD_CURRENT_CHANNEL, &held);
    } else if (test_state.ip_live) {
        /* A rejected Gm must not hide a good plate-current reading. */
        draw_tile(TILE_CURRENT, POD_CURRENT_CHANNEL, &eval[POD_CURRENT_CHANNEL]);
    } else
#endif
#ifdef POD_A_CURRENT
    {
        channel_eval_t unavailable = eval[POD_CURRENT_CHANNEL];
        unavailable.sample.valid = false;
        /* No current is expected until P4 has settled, so show dashes. Report
         * a missing waveform only when the frame lies inside a P4 press. */
        const uint8_t mask = test_state.press.mask;
        const bool expected = test_state.press.ok && (mask == TEST_P4NL || mask == TEST_P4L) && test_state.status &&
                              strcmp(test_state.status, "SETTLING") && strcmp(test_state.status, "NO VALID CAPTURE");
        if (!unavailable.fault || (!expected && !strcmp(unavailable.fault, "NO IP WAVEFORM")))
            unavailable.fault = no_reply_status;
        draw_tile(TILE_CURRENT, POD_CURRENT_CHANNEL, &unavailable);
    }
#else
    draw_tile(TILE_CURRENT, POD_CURRENT_CHANNEL, &eval[POD_CURRENT_CHANNEL]);
#endif
#endif
#ifdef POD_COMPUTED_GM
    draw_test();
#endif
    draw_tile(TILE_BIAS, bias_ch, &eval[bias_ch]);
    draw_tile(TILE_FILAMENT, fil_ch, &eval[fil_ch]);
    draw_tile(TILE_GRID, POD_GRID_CHANNEL, &eval[POD_GRID_CHANNEL]);
    draw_tile(TILE_PLATE, 5u, &eval[5]);
    draw_tile(TILE_SCREEN, 6u, &eval[6]);
    draw_tile(TILE_LINE, POD_LINE_CHANNEL, &eval[POD_LINE_CHANNEL]);
    draw_line_frequency(frame->line_ac, eval[POD_LINE_CHANNEL].sample.valid, r[POD_LINE_CHANNEL].line.frequency_hz);

    if (bus_fault && bus_fault != no_reply_status) draw_status(bus_fault, true);
#ifdef POD_REV_B
    else if (!bus_fault && pod_vped_low) draw_status("PEDESTAL RAIL LOW", true);
    else if (!bus_fault && pod_selftest_fault) draw_status(pod_selftest_fault, true);
#endif
#ifdef POD_COMPUTED_GM
    else if (test_state.status) draw_status(pod_message(test_state.status),
                                             !test_state.result_valid && !pod_message_quiet(test_state.status));
#endif
    else if (!pod_cal_ui_touch_ready()) draw_status("Hold 5s to align", false);
    else if (bus_fault) draw_status(bus_fault, true);
    else {
        bool any_cal = false;
        for (unsigned i = 0; i < DISPLAY_TILE_COUNT; ++i) any_cal |= previous_cal[i] == 1;
        draw_status(any_cal ? "* calibrated" : "Nominal", false);
    }
}

static bool IRAM_ATTR sample_period(gptimer_handle_t timer, const gptimer_alarm_event_data_t *event, void *task)
{
    (void)timer;
    (void)event;
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(task, &woken);
    return woken == pdTRUE;
}

/* The RTOS tick is counted on core 0 and wakes a task on core 1 too late to
 * fit eight conversions before the next one. Use a timer whose interrupt is
 * on the calling task's own core. */
static void start_sample_timer(void)
{
    gptimer_handle_t timer;
    const gptimer_config_t config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT, .direction = GPTIMER_COUNT_UP, .resolution_hz = 1000000,
    };
    const gptimer_alarm_config_t alarm = {.alarm_count = 1000, .flags.auto_reload_on_alarm = true};
    const gptimer_event_callbacks_t callbacks = {.on_alarm = sample_period};
    ESP_ERROR_CHECK(gptimer_new_timer(&config, &timer));
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(timer, &callbacks, xTaskGetCurrentTaskHandle()));
    ESP_ERROR_CHECK(gptimer_set_alarm_action(timer, &alarm));
    ESP_ERROR_CHECK(gptimer_enable(timer));
    ESP_ERROR_CHECK(gptimer_start(timer));
}

static void acquire(void *arg)
{
    start_sample_timer();
    QueueHandle_t frames = arg;
    /* The Pod is the only device on this bus. Holding it saves the driver
     * claiming and releasing it around every conversion. */
    ESP_ERROR_CHECK(spi_device_acquire_bus(pod, portMAX_DELAY));
    static reading_frame_t frame; /* too large for this task's stack */
#ifdef POD_REV_B
    pod_range_t bias_range, fil_range;
    pod_range_init(&bias_range, &bias_limits);
    pod_range_init(&fil_range, &fil_limits);
    TickType_t check_tick = xTaskGetTickCount();
    bool check_bias = false;
    bool selftest_done = false;
    TickType_t selftest_tick = 0;
#endif
    for (;;) {
#ifdef POD_REV_B
        /* Run the self-test as soon as the Pod answers. While it shows a
         * fault, run it again every 30 s, so a fault caused by conditions at
         * power-up clears by itself and a real one stays. */
        if (!selftest_done || (pod_selftest_fault && xTaskGetTickCount() - selftest_tick >=
                                                         pdMS_TO_TICKS(POD_SELFTEST_RETRY_MS))) {
            selftest_done = pod_selftest();
            selftest_tick = xTaskGetTickCount();
        }
        if (selftest_done) pod_monitor();
#endif
        /* Scans run back to back, about 0.3 s each. The sampling windows pace them. */
        frame = (reading_frame_t){.started = xTaskGetTickCount(), .line_ac = pod_cal_line_enabled(), .full = true};
#ifdef POD_COMPUTED_GM
        frame.full = want_full;
        frame.test.press = test_snapshot();
        frame.test.start_us = esp_timer_get_time();
#endif
#ifdef POD_REV_B
        frame.range_epoch = range_epoch;
        const bool check = xTaskGetTickCount() - check_tick >= RANGE_CHECK_TICKS;
        if (check) {
            check_tick = xTaskGetTickCount();
            check_bias = !check_bias;
        }
        const double line_hz = read_mains_group(&frame, fil_range.high ? POD_FIL_HI_CHANNEL : POD_FIL_LO_CHANNEL);
        frame.fil_ch = settle_range(&frame, &fil_range, &fil_limits, POD_FIL_HI_CHANNEL,
                                    POD_FIL_LO_CHANNEL, line_hz, check && !check_bias);
        read_dc_group(&frame, bias_range.high ? POD_BIAS_HI_CHANNEL : POD_BIAS_LO_CHANNEL, NO_CHANNEL);
        frame.bias_ch = settle_range(&frame, &bias_range, &bias_limits, POD_BIAS_HI_CHANNEL,
                                     POD_BIAS_LO_CHANNEL, 0, check && check_bias);
#else
        read_mains_group(&frame, POD_FIL_HI_CHANNEL);
        read_dc_group(&frame, 0u, 1u);
#endif
#ifdef POD_COMPUTED_GM
        frame.test.end_us = esp_timer_get_time();
        const pod_test_stamp_t end = test_snapshot();
        frame.test.uninterrupted = end.ok && end.epoch == frame.test.press.epoch && !frame.late_ticks &&
            frame.test.start_us-frame.test.press.polled_us <= POD_TEST_POLL_US &&
            frame.test.end_us-end.polled_us <= POD_TEST_POLL_US;
#ifdef POD_REV_B
        frame.test.uninterrupted &= range_epoch == frame.range_epoch;
#endif
#endif
        xQueueOverwrite(frames, &frame);
    }
}

void app_main(void)
{
    lcd_backlight_start_on();
    init_pins();
    lcd_init(LCD_DEFAULT_ROT ^ 2u, LCD_DEFAULT_BGR, LCD_DEFAULT_INVERT);
    pod_switches_init();
    esp_err_t err = pod_cal_init();
    if (err != ESP_OK) printf("Pod calibration unavailable: %s\n", esp_err_to_name(err));
    pod_cal_ui_init();
    pod_net_start();
#if !defined(POD_OBSOLETE_INTERNAL) && !defined(POD_INTEGRATED) && !defined(POD_A_CURRENT)
    printf("DEPRECATED voltage-only Pod Rev A | Filament FIL_HI only | Plate current --- mA | Transconductance (Gm) --- umho\n");
#endif

    pod_switches_state_t sw_state = pod_switches_read();
    log_switches(sw_state);
#ifdef POD_COMPUTED_GM
    printf(POD_TEST_PROFILE " computed effective Gm provisional; no factory scaling. Selectors/contact closure/current routing unverified. Plate-cap bypass possible. No protection cutoff.\n");
    sensed_switches = sw_state;
    pod_test_sensor(&test_stamp, sw_state.status == POD_SW_OK, sw_state.pressed_mask, esp_timer_get_time(), false);
    pod_test_sensed(&test_state, test_stamp, esp_timer_get_time(), false);
    if (xTaskCreatePinnedToCore(sense_switches, "pod_switches", 2048, NULL, 5, NULL, 0) != pdPASS) {
        draw_status("SWITCH TASK FAILED", true);
        return;
    }
#endif
    draw_layout(sw_state);

    err = init_pod();
    if (err != ESP_OK) {
        printf("Pod SPI initialization failed: %s\n", esp_err_to_name(err));
        draw_status("SPI INIT FAILED", true);
        return;
    }

    QueueHandle_t frames = xQueueCreate(1, sizeof(reading_frame_t));
    /* Sampling busy-waits through most of each tick. Keep it on core 1,
     * away from the display, touch and button work that app_main runs on core 0. */
#ifdef POD_COMPUTED_GM
    const unsigned acquire_stack = 12288; /* harmonic fit workspace and math library */
#else
    const unsigned acquire_stack = 4096;
#endif
    if (!frames || xTaskCreatePinnedToCore(acquire, "pod_acquire", acquire_stack, frames, 4, NULL, 1) != pdPASS) {
        if (frames) vQueueDelete(frames);
        draw_status("ACQ FAILED", true);
        return;
    }

    bool showing = true;
    for (;;) {
#ifdef POD_COMPUTED_GM
        portENTER_CRITICAL(&test_mux);
        const pod_switches_state_t next_sw = sensed_switches;
        const pod_test_stamp_t stamp = test_stamp;
        portEXIT_CRITICAL(&test_mux);
#else
        const pod_switches_state_t next_sw = pod_switches_read();
#endif
        if (switches_changed(next_sw, sw_state)) {
            sw_state = next_sw;
            log_switches(sw_state);
            pod_cal_ui_note_activity();
        }
        pod_cal_ui_poll();
        const bool show = pod_cal_ui_show_readings();
        if (show && !showing) {
            draw_layout(sw_state);
        } else if (show) {
            draw_switches(sw_state, false);
        }
        showing = show;
#ifdef POD_COMPUTED_GM
        want_full = !show;
        const uint32_t old_epoch = test_state.press.epoch;
        pod_test_sensed(&test_state, stamp, esp_timer_get_time(),
                       test_inhibited());
        if (old_epoch != test_state.press.epoch) {
            printf(POD_TEST_PROFILE " EVENT t=%lld epoch=%lu mask=0x%02x state=%s | %s\n", (long long)test_state.press.polled_us,
                   (unsigned long)test_state.press.epoch, test_state.press.mask, test_state.status,
                   pod_test_context(test_state.press.mask));
        }
        if (show) draw_test();
#endif
#ifdef POD_REV_B
        /* No frames arrive during the self-test, so say why the readings have stopped. */
        if (show && pod_selftest_running) draw_status("Self-test running", false);
#endif
#ifdef POD_COMPUTED_GM
        static reading_frame_t frame; /* leave room for reporting on the main task's 3584-byte stack */
#else
        reading_frame_t frame;
#endif
        if (xQueueReceive(frames, &frame, pdMS_TO_TICKS(15)) == pdTRUE &&
            frame.line_ac == pod_cal_line_enabled()) report(&frame, show);
    }
}
