/* The blue buttons, 3x4 keypad, outlined DMM field, SAVE POINT workflow,
 * and four-cross touch alignment are adapted from line-test/firmware/main/ui.c. */
#include "pod_cal_ui.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"
#include "esp_app_desc.h"
#include "freertos/task.h"
#include "lcd.h"
#include "pod_line.h"
#include "saver.h"
#include "touch.h"

#define COLS 39
#define CAPTURE_WINDOWS 3

static const pod_ui_theme_t dark = {
    .bg = RGB565(12, 22, 33), .rule = RGB565(47, 63, 79),
    .text = RGB565(240, 247, 252), .dim = RGB565(153, 183, 202),
    .warn = RGB565(255, 187, 99), .label = RGB565(255, 160, 48), .digits = RGB565(96, 255, 96),
    .button = RGB565(25, 75, 145), .button_edge = RGB565(122, 158, 209),
    .sw_hi_bg = RGB565(96, 255, 96), .sw_hi_fg = RGB565(12, 22, 33),
};
static const pod_ui_theme_t light = {
    .bg = RGB565(245, 248, 251), .rule = RGB565(182, 200, 214),
    .text = RGB565(18, 32, 45), .dim = RGB565(65, 87, 109),
    .warn = RGB565(148, 55, 10), .label = RGB565(65, 87, 109), .digits = RGB565(18, 32, 45),
    .button = RGB565(220, 236, 251), .button_edge = RGB565(105, 147, 182),
    .sw_hi_bg = RGB565(24, 150, 62), .sw_hi_fg = RGB565(255, 255, 255),
};
static const pod_ui_theme_t *theme = &dark;
#define C_BG (theme->bg)
#define C_TEXT (theme->text)
#define C_DIM (theme->dim)
#define C_WARN (theme->warn)
#define C_BTN (theme->button)
#define C_BTN_EDGE (theme->button_edge)

typedef enum { LIVE, SETTINGS, CHANNELS, ENTRY, SAVER } screen_t;
enum { BACK = 1, ALIGN, POINT, SIGN, CLEAR, LINE_MODE,
       THEME, FLIP_DISPLAY, OPEN_CAL, OPEN_SETTINGS, SAVER_DELAY, CHANNEL = 20, KEY = 100 };
static const char KEYS[] = "123456789.0<";
static const struct {
    unsigned seconds;
    const char *label;
} saver_choices[] = {
    {30, "30 seconds"}, {60, "1 minute"}, {300, "5 minutes"}, {900, "15 minutes"}, {0, "Off"},
};
#define SAVER_CHOICES (sizeof(saver_choices) / sizeof(saver_choices[0]))
#define DEFAULT_SAVER_CHOICE 2u /* 5 minutes */

typedef struct {
    int x, y, w, h, id;
    lcd_font_t font;
    char label[20];
} button_t;

static screen_t screen;
static button_t buttons[20];
static unsigned nbuttons;
static uint8_t saver_choice = DEFAULT_SAVER_CHOICE;
static TickType_t last_activity;
static bool touch_aligned, confirm_clear, display_flipped;
static float touch_transform[6];
static unsigned selected;
static char entry[8], message[COLS + 1];
static TickType_t entry_started;
static pod_cal_sample_t last_sample;
static bool diagnostic_latched;
static struct {
    TickType_t requested;
    unsigned count;
    bool active;
    double reference, sum, low, high;
} capture;

static unsigned calibration_channel(unsigned channel)
{
    return channel == POD_LINE_CHANNEL && pod_cal_line_enabled() ? POD_LINE_CAL_CHANNEL : channel;
}

const char *pod_cal_ui_channel_name(unsigned channel)
{
    static const char *const labels[POD_CHANNEL_COUNT] = {
        "Bias_Hi", "Bias_Lo", "Fil_Hi",
#ifdef POD_CURRENT_CHANNEL
        "Plate mA",
#elif defined(POD_OBSOLETE_INTERNAL)
        "Fil_Lo",
#else
        NULL,
#endif
        "Grid_Sig", "Plate", "Screen",
#ifdef POD_REV_B
        "Fil_Lo",
#endif
        "Line Adj",
    };
    return labels[channel];
}

const pod_ui_theme_t *pod_cal_ui_theme(void) { return theme; }
bool pod_cal_ui_touch_ready(void) { return touch_aligned; }

static void draw_btn(const button_t *b, bool pressed)
{
    if (b->id == THEME) {
        const bool is_light = theme == &light;
        const int x = b->x + b->w - 78, y = b->y + (b->h - 26) / 2;
        const uint16_t track = is_light ? C_BTN_EDGE : C_BTN;
        /* Chamfer the switch ends to soften the outline on the small LCD. */
        lcd_fill(x + 4, y, 66, 26, track);
        lcd_fill(x, y + 4, 74, 18, track);
        lcd_fill(x + (is_light ? 48 : 6), y + 4, 20, 18, RGB565(246, 249, 252));
        lcd_text(FONT_SMALL, b->x + 12, b->y + (b->h - 24) / 2, b->label, C_TEXT, C_BG);
        return;
    }
    uint16_t fill = pressed ? C_TEXT : C_BTN;
    uint16_t fg = pressed ? C_BG : C_TEXT;
    lcd_fill(b->x, b->y, b->w, b->h, C_BTN_EDGE);
    lcd_fill(b->x + 2, b->y + 2, b->w - 4, b->h - 4, fill);
    const int fw = lcd_font_width(b->font), fh = lcd_font_height(b->font);
    lcd_text(b->font, b->x + (b->w - (int)strlen(b->label) * fw) / 2,
             b->y + (b->h - fh) / 2, b->label, fg, fill);
}

static void add_btn(int id, int x, int y, int w, int h, lcd_font_t font, const char *label)
{
    if (nbuttons == sizeof(buttons) / sizeof(buttons[0])) return;
    button_t *b = &buttons[nbuttons++];
    *b = (button_t){.x = x, .y = y, .w = w, .h = h, .id = id, .font = font};
    snprintf(b->label, sizeof(b->label), "%s", label);
    draw_btn(b, false);
}

static void draw_entry(void)
{
    char shown[10], padded[9];
    snprintf(shown, sizeof(shown), "%s_", entry);
    snprintf(padded, sizeof(padded), "%-8.8s", shown);
    lcd_text(FONT_MEDIUM, 14, 110, padded, C_TEXT, C_BG);
}

static void text_line(int x, int y, int width, const char *text, uint16_t color)
{
    char padded[COLS + 1];
    snprintf(padded, sizeof(padded), "%-*.*s", width, width, text);
    lcd_text(FONT_SMALL, x, y, padded, color, C_BG);
}

static void set_message(const char *text)
{
    snprintf(message, sizeof(message), "%s", text);
    if (screen != LIVE) text_line(6, 240, COLS, message, C_WARN);
}

static void draw_sample_panel(const pod_cal_sample_t *sample, const char *headline, bool warning)
{
    const unsigned cal_channel = calibration_channel(selected);
    char line[48];
    if (headline) snprintf(line, sizeof(line), "%s", headline);
    else if (!sample->valid) snprintf(line, sizeof(line), "NO VALID READING");
    else if (cal_channel == POD_LINE_CAL_CHANNEL) {
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
        snprintf(line, sizeof(line), "T1: %.4f VAC", sample->nominal_v / POD_LINE_NOMINAL_SCALE);
#else
        snprintf(line, sizeof(line), "J8: %.4f VAC", sample->nominal_v / POD_LINE_NOMINAL_SCALE);
#endif
    } else {
        const bool ac = pod_channels[selected].ac;
        const int decimals = ac ? 4 : fabs(sample->nominal_v) >= 100 ? 1 : 2;
        snprintf(line, sizeof(line), "Nominal: %.*f %s", decimals, sample->nominal_v, pod_unit(selected, ac));
    }
    text_line(6, 164, 22, line, warning || !sample->valid ? C_WARN : C_DIM);
    pod_cal_sample_raw(line, sizeof(line), sample);
    text_line(6, 188, 22, line, C_DIM);
    text_line(6, 212, 22, pod_cal_sample_reason(sample), warning || !sample->valid ? C_WARN : C_DIM);
}

/* Preserve the exact failed SAVE window until edit/retry/channel change.
 * The headline distinguishes this snapshot from a live valid measurement. */
static void capture_diagnostic(const char *headline, const char *reason, pod_cal_sample_t sample, bool warning)
{
    sample.rejection = reason;
    diagnostic_latched = true;
    draw_sample_panel(&sample, headline, warning);
    char raw[40];
    pod_cal_sample_raw(raw, sizeof(raw), &sample);
    printf("POD CAL %s | %s | %s | %s | nominal=%+.8g reference=%+.8g\n",
           pod_channels[selected].name, headline, reason, raw,
           sample.valid ? sample.nominal_v : NAN, capture.reference);
}

static void draw_capture_progress(void)
{
    const unsigned cal_channel = calibration_channel(selected);
    const unsigned saved_count = pod_cal_point_count(cal_channel);
    char label[24];
    snprintf(label, sizeof(label), "%2u/%u points", saved_count, POD_CAL_MAX_POINTS);
    lcd_text(FONT_SMALL, 318, 2, label, C_DIM, C_BG);
    if (cal_channel == POD_LINE_CAL_CHANNEL) {
#if defined(POD_REV_B)
        snprintf(label, sizeof(label), "J1 pins 1 and 2");
#elif defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
        snprintf(label, sizeof(label), "Guarded J7 / J8-J9");
#else
        if (saved_count >= 2) snprintf(label, sizeof(label), "Aim for 115-125 VAC");
        else snprintf(label, sizeof(label), "Aim for %u VAC", saved_count ? 125u : 115u);
#endif
        text_line(6, 76, 22, label, C_DIM);
    }
}

static void enter_screen(screen_t next)
{
    screen = next;
    nbuttons = 0;
    confirm_clear = false;
    message[0] = '\0';
    if (next == LIVE) return;

    lcd_fill(0, 0, lcd_width(), lcd_height(), C_BG);
    if (next == SETTINGS) {
        lcd_text(FONT_SMALL, 12, 17, "Display theme", theme->label, C_BG);
        add_btn(THEME, 248, 8, 220, 42, FONT_SMALL, theme == &light ? "Light" : "Dark");
        lcd_text(FONT_SMALL, 12, 63, "Screen saver", theme->label, C_BG);
        add_btn(SAVER_DELAY, 248, 54, 220, 42, FONT_SMALL, saver_choices[saver_choice].label);
        lcd_text(FONT_SMALL, 12, 109, "Line Adj mode", theme->label, C_BG);
#ifdef POD_REV_B
        lcd_text(FONT_SMALL, 248, 109, "Rev B E24 AC", theme->label, C_BG);
#elif defined(POD_INTEGRATED)
        lcd_text(FONT_SMALL, 248, 109, "C1 E24 AC", theme->label, C_BG);
#elif defined(POD_OBSOLETE_INTERNAL)
        lcd_text(FONT_SMALL, 248, 109, "B1 E24 AC", theme->label, C_BG);
#else
        add_btn(LINE_MODE, 248, 100, 220, 42, FONT_SMALL,
                pod_cal_line_enabled() ? "Line AC" : "Bench DC");
#endif
        lcd_text(FONT_SMALL, 12, 155, "Orientation", theme->label, C_BG);
        add_btn(FLIP_DISPLAY, 248, 146, 220, 42, FONT_SMALL, "Flip Display");
        lcd_text(FONT_SMALL, 12, 201, "Touchscreen", theme->label, C_BG);
        add_btn(ALIGN, 248, 192, 220, 42, FONT_SMALL, "Align touch");
        add_btn(BACK, 6, 266, 120, 52, FONT_SMALL, "Back");
        const esp_app_desc_t *firmware = esp_app_get_description();
        char revision[32];
        if (strlen(firmware->version) > 24)
            snprintf(revision, sizeof(revision), "FW %.21s...", firmware->version);
        else snprintf(revision, sizeof(revision), "FW %.24s", firmware->version);
        lcd_text(FONT_SMALL, lcd_width() - 12 - (int)strlen(revision) * lcd_font_width(FONT_SMALL),
                 lcd_height() - 2 - lcd_font_height(FONT_SMALL), revision, C_DIM, C_BG);
        return;
    }
    if (next == CHANNELS) {
        lcd_text(FONT_SMALL, 6, 2, "CALIBRATE AGAINST YOUR METER", C_DIM, C_BG);
        for (unsigned ch = 0; ch < POD_CHANNEL_COUNT; ++ch) {
            if (!pod_channel_enabled(ch)) continue;
            char label[20];
            snprintf(label, sizeof(label), "%s%s", pod_cal_ui_channel_name(ch),
                     pod_cal_valid(calibration_channel(ch)) ? " *" : "");
#ifdef POD_REV_B
            // Nine channels need a fifth row above the BACK button.
            const int pitch = 46, height = 42;
#else
            const int pitch = 51, height = 47;
#endif
            add_btn(CHANNEL + ch, 6 + (ch % 2) * 238, 32 + (ch / 2) * pitch,
                    230, height, FONT_SMALL, label);
        }
        add_btn(BACK, 6, 266, 120, 52, FONT_SMALL, "BACK");
        lcd_text(FONT_SMALL, 324, 294, "* calibrated", C_DIM, C_BG);
        return;
    }

    const pod_channel_t *ch = &pod_channels[selected];
    entry_started = xTaskGetTickCount();
    last_sample = (pod_cal_sample_t){.rejection = "NOT SAMPLED"};
    diagnostic_latched = false;
    const unsigned cal_channel = calibration_channel(selected);
    const bool line_ac = cal_channel == POD_LINE_CAL_CHANNEL;
    const char *unit = pod_unit(selected, ch->ac || line_ac);
    char label[56];
    snprintf(label, sizeof(label), "CALIBRATE %s", pod_cal_ui_channel_name(selected));
    lcd_text(FONT_SMALL, 6, 2, label, C_DIM, C_BG);
    draw_capture_progress();

    lcd_text(FONT_SMALL, 6, 28, line_ac ? "Enter primary VAC" : "Enter meter reading", C_TEXT, C_BG);
#ifdef POD_REV_B
    lcd_text(FONT_SMALL, 6, 52, line_ac ? "Hazardous line voltage" : "then touch SAVE POINT.", line_ac ? C_WARN : C_TEXT, C_BG);
#else
    lcd_text(FONT_SMALL, 6, 52, "then touch SAVE POINT.", C_TEXT, C_BG);
#endif
    lcd_fill(6, 106, 264, 56, C_TEXT);
    lcd_fill(8, 108, 260, 52, C_BG);
    lcd_text(FONT_SMALL, 210, 122, unit, C_TEXT, C_BG);
    draw_entry();
    for (unsigned i = 0; i < sizeof(KEYS) - 1; ++i) {
        char key_label[2] = {KEYS[i], 0};
        const bool del = KEYS[i] == '<';
        add_btn(KEY + i, 276 + (i % 3) * 68, 32 + (i / 3) * 52, 64, 48,
                del ? FONT_SMALL : FONT_MEDIUM, del ? "DEL" : key_label);
    }
    if (!ch->ac && !line_ac) add_btn(SIGN, 6, 76, 52, 28, FONT_SMALL, "+/-");
    add_btn(BACK, 6, 266, 90, 52, FONT_SMALL, "BACK");
    add_btn(CLEAR, 102, 266, 150, 52, FONT_SMALL, "CLEAR CAL");
    add_btn(POINT, 258, 266, 218, 52, FONT_SMALL, "SAVE POINT");
    draw_sample_panel(&last_sample, "WAITING FOR SAMPLES", true);
}

/* Keep the saved transform in the original landscape coordinates. */
static void flip_touch_transform(float transform[6])
{
    transform[0] = -transform[0];
    transform[1] = -transform[1];
    transform[2] = (lcd_width() - 1) - transform[2];
    transform[3] = -transform[3];
    transform[4] = -transform[4];
    transform[5] = (lcd_height() - 1) - transform[5];
}

static bool sample_tap(int *rx, int *ry)
{
    const TickType_t release = xTaskGetTickCount();
    unsigned ups = 0;
    while (ups < 3) {
        if (xTaskGetTickCount() - release >= pdMS_TO_TICKS(5000)) return false;
        int x, y, z;
        ups = touch_raw(&x, &y, &z) == 0 ? ups + 1 : 0;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    const TickType_t start = xTaskGetTickCount();
    int sx = 0, sy = 0, n = 0;
    while (xTaskGetTickCount() - start < pdMS_TO_TICKS(30000)) {
        int x, y, z;
        const int state = touch_raw(&x, &y, &z);
        if (state == 2) {
            if (n >= 2) { sx += x; sy += y; }
            if (++n == 6) {
                *rx = sx / 4;
                *ry = sy / 4;
                return true;
            }
        } else if (state == 0) {
            n = sx = sy = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
    return false;
}

/* Three crosses solve the affine mapping. The fourth checks the result. */
static bool align_touch(void)
{
    static const int target[4][2] = {{40, 40}, {440, 160}, {240, 280}, {240, 120}};
    int rx[4], ry[4];
    for (unsigned i = 0; i < 4; ++i) {
        char label[40];
        lcd_fill(0, 0, lcd_width(), lcd_height(), C_BG);
        snprintf(label, sizeof(label), "TOUCH ALIGNMENT, cross %u of 4", i + 1);
        lcd_text(FONT_SMALL, 6, 184, label, C_TEXT, C_BG);
        lcd_text(FONT_SMALL, 6, 211, "Hold a stylus on the cross center.", C_TEXT, C_BG);
        lcd_fill(target[i][0] - 15, target[i][1] - 1, 31, 3, C_TEXT);
        lcd_fill(target[i][0] - 1, target[i][1] - 15, 3, 31, C_TEXT);
        if (!sample_tap(&rx[i], &ry[i])) return false;
    }
    const double det = (double)(rx[0] - rx[2]) * (ry[1] - ry[2]) -
                       (double)(rx[1] - rx[2]) * (ry[0] - ry[2]);
    if (fabs(det) < 3e5) return false;
    float transform[6];
    for (int k = 0; k < 2; ++k) {
        const double a = ((target[0][k] - target[2][k]) * (double)(ry[1] - ry[2]) -
                          (target[1][k] - target[2][k]) * (double)(ry[0] - ry[2])) / det;
        const double b = ((rx[0] - rx[2]) * (double)(target[1][k] - target[2][k]) -
                          (rx[1] - rx[2]) * (double)(target[0][k] - target[2][k])) / det;
        transform[k * 3] = (float)a;
        transform[k * 3 + 1] = (float)b;
        transform[k * 3 + 2] = (float)(target[0][k] - a * rx[0] - b * ry[0]);
    }
    const float x = transform[0] * rx[3] + transform[1] * ry[3] + transform[2];
    const float y = transform[3] * rx[3] + transform[4] * ry[3] + transform[5];
    if (fabsf(x - target[3][0]) > 30 || fabsf(y - target[3][1]) > 30) return false;
    memcpy(touch_transform, transform, sizeof(transform));
    touch_aligned = true;
    if (!display_flipped) flip_touch_transform(transform);
    const esp_err_t err = pod_cal_save_touch(transform);
    if (err != ESP_OK) printf("Pod touch alignment save failed: %s\n", esp_err_to_name(err));
    return true;
}

static void reset_entry(void)
{
    entry[0] = '\0';
    capture.active = false;
    diagnostic_latched = false;
}

static void begin_capture(void)
{
    char *end;
    const double ref = strtod(entry, &end);
    capture.reference = ref;
    if (end == entry || *end || !isfinite(ref) || (pod_channels[selected].ac && ref <= 0.0)) {
        capture_diagnostic("INPUT ERROR", pod_channels[selected].ac ? "AC REF MUST BE >0" : "ENTER DC REFERENCE", last_sample, true);
        set_message(pod_channels[selected].ac ? "INPUT: enter positive AC RMS." : "INPUT: enter a DC reference.");
        return;
    }
    const unsigned cal_channel = calibration_channel(selected);
#ifdef POD_CURRENT_CHANNEL
    if (cal_channel == POD_CURRENT_CHANNEL && fabs(ref) > POD_CURRENT_CAL_MAX_MA) {
        capture_diagnostic("INPUT ERROR", "IP REFERENCE LIMIT", last_sample, true);
        char limit[48];
        snprintf(limit, sizeof(limit), "Use a reference within +/-%.0f mA.", POD_CURRENT_CAL_MAX_MA);
        set_message(limit);
        return;
    }
#endif
    if (cal_channel == POD_LINE_CAL_CHANNEL) {
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
        if (ref < 80.0 || ref > 130.0) {
            capture_diagnostic("INPUT ERROR", "LINE REF 80..130 V", last_sample, true);
            set_message("Guarded AC only, 80 to 130 VAC.");
            return;
        }
#else
        const unsigned saved_count = pod_cal_point_count(cal_channel);
        const double low = saved_count == 1 ? 120.0 : 110.0;
        const double high = saved_count ? 130.0 : 120.0;
        if (ref < low || ref > high) {
            capture_diagnostic("INPUT ERROR", "LINE REFERENCE LIMIT", last_sample, true);
            set_message(saved_count >= 2 ? "Enter 110 to 130 VAC." :
                        saved_count ? "Enter meter reading near 125 VAC." : "Enter meter reading near 115 VAC.");
            return;
        }
#endif
    }
    capture.requested = xTaskGetTickCount();
    capture.count = 0;
    capture.sum = 0.0;
    capture.reference = ref;
    capture.active = true;
    diagnostic_latched = false;
    const pod_cal_sample_t waiting = {.rejection = "WAIT FRESH FRAME", .expected = last_sample.expected};
    draw_sample_panel(&waiting, "WAIT FRESH FRAME", true);
    set_message("Saving...");
}

static void action(int id)
{
    if (capture.active && id != BACK && id != CLEAR) return;
    if (id != CLEAR) confirm_clear = false;
    if (id >= KEY && id < KEY + (int)(sizeof(KEYS) - 1)) {
        diagnostic_latched = false;
        set_message("");
        const char c = KEYS[id - KEY];
        const size_t len = strlen(entry);
        if (c == '<') {
            if (len) entry[len - 1] = '\0';
        } else if (len < sizeof(entry) - 1 && !(c == '.' && strchr(entry, '.'))) {
            entry[len] = c;
            entry[len + 1] = '\0';
        }
        draw_entry();
        return;
    }
    if (id >= CHANNEL && id < CHANNEL + POD_CHANNEL_COUNT) {
        selected = (unsigned)(id - CHANNEL);
        reset_entry();
        enter_screen(ENTRY);
        return;
    }
    switch (id) {
    case OPEN_CAL: enter_screen(CHANNELS); break;
    case OPEN_SETTINGS: enter_screen(SETTINGS); break;
    case BACK:
        reset_entry();
        enter_screen(screen == CHANNELS || screen == SETTINGS ? LIVE : CHANNELS);
        break;
    case ALIGN: {
        const bool aligned = align_touch();
        enter_screen(SETTINGS);
        if (!aligned) set_message("Alignment not saved. Try again.");
        break;
    }
    case THEME: {
        const bool enabled = theme == &dark;
        const esp_err_t err = pod_cal_save_light_theme(enabled);
        if (err == ESP_OK) theme = enabled ? &light : &dark;
        enter_screen(SETTINGS);
        if (err != ESP_OK) set_message("Could not save the display theme.");
        break;
    }
    case FLIP_DISPLAY: {
        const bool flipped = !display_flipped;
        const esp_err_t err = pod_cal_save_flip(flipped);
        if (err == ESP_OK) {
            display_flipped = flipped;
            lcd_orient(LCD_DEFAULT_ROT ^ (display_flipped ? 0u : 2u), LCD_DEFAULT_BGR, LCD_DEFAULT_INVERT);
            if (touch_aligned) flip_touch_transform(touch_transform);
        }
        enter_screen(SETTINGS);
        if (err != ESP_OK) set_message("Could not save the display orientation.");
        break;
    }
    case SAVER_DELAY: {
        const uint8_t choice = (saver_choice + 1) % SAVER_CHOICES;
        const esp_err_t err = pod_cal_save_saver(choice);
        if (err == ESP_OK) saver_choice = choice;
        enter_screen(SETTINGS);
        if (err != ESP_OK) set_message("Could not save the screen saver delay.");
        break;
    }
    case LINE_MODE: {
        const bool enabled = !pod_cal_line_enabled();
        const esp_err_t err = pod_cal_set_line_enabled(enabled);
        enter_screen(SETTINGS);
        if (err != ESP_OK) set_message("Could not save the J8 mode.");
        break;
    }
    case POINT: begin_capture(); break;
    case SIGN: {
        diagnostic_latched = false;
        set_message("");
        const size_t len = strlen(entry);
        if (entry[0] == '-') memmove(entry, entry + 1, len);
        else if (len < sizeof(entry) - 1) {
            memmove(entry + 1, entry, len + 1);
            entry[0] = '-';
        }
        draw_entry();
        break;
    }
    case CLEAR: {
        const unsigned cal_channel = calibration_channel(selected);
        const bool has_saved = pod_cal_valid(cal_channel) || pod_cal_point_count(cal_channel) > 0;
        capture.active = false;
        if (has_saved && !confirm_clear) {
            confirm_clear = true;
            set_message("Tap CLEAR CAL again to erase points.");
            break;
        }
        if (has_saved && pod_cal_clear(cal_channel) != ESP_OK) {
            confirm_clear = false;
            set_message("Could not clear saved calibration.");
            break;
        }
        reset_entry();
        enter_screen(ENTRY);
        if (has_saved) set_message("Saved calibration cleared.");
        break;
    }
    default: break;
    }
}

void pod_cal_ui_init(void)
{
    bool light_enabled = false;
    if (pod_cal_load_light_theme(&light_enabled) == ESP_OK && light_enabled) theme = &light;
    bool flipped = false;
    if (pod_cal_load_flip(&flipped) == ESP_OK) display_flipped = flipped;
    if (display_flipped) lcd_orient(LCD_DEFAULT_ROT, LCD_DEFAULT_BGR, LCD_DEFAULT_INVERT);
    uint8_t choice;
    if (pod_cal_load_saver(&choice) == ESP_OK && choice < SAVER_CHOICES) saver_choice = choice;
    last_activity = xTaskGetTickCount();
    touch_init();
    touch_aligned = pod_cal_load_touch(touch_transform) == ESP_OK;
    if (touch_aligned && !display_flipped) flip_touch_transform(touch_transform);
    printf("Pod dashboard | landscape %s | %s theme | touch %s\n",
           display_flipped ? "0" : "180",
           theme == &light ? "light" : "dark", touch_aligned ? "aligned" : "needs alignment");
}

void pod_cal_ui_draw_home_controls(void)
{
    nbuttons = 0;
    add_btn(OPEN_CAL, 6, 2, 144, 42, FONT_SMALL, "Calibration");
    add_btn(OPEN_SETTINGS, 364, 2, 110, 42, FONT_SMALL, "Settings");
}

bool pod_cal_ui_show_readings(void) { return screen == LIVE; }

void pod_cal_ui_note_activity(void)
{
    last_activity = xTaskGetTickCount();
    if (screen == SAVER) {
        enter_screen(LIVE);
        printf("Pod screen saver | awake (switch)\n");
    }
}

void pod_cal_ui_poll(void)
{
    static bool down, ignore_release;
    static unsigned valid, ups, wake_samples;
    static int last_rx, last_ry;
    static TickType_t pressed_at;
    const TickType_t now = xTaskGetTickCount();
    if (capture.active && now - capture.requested > pdMS_TO_TICKS(6500)) {
        capture.active = false;
        const pod_cal_sample_t timeout = {.rejection = "CAPTURE TIMEOUT", .expected = last_sample.expected};
        capture_diagnostic("NO FRESH FRAME", "CAPTURE TIMEOUT", timeout, true);
        set_message("Timed out waiting for fresh readings.");
    }
    int rx, ry, z;
    const int state = touch_raw(&rx, &ry, &z);
    if (state) last_activity = now;
    if (screen == SAVER) {
        wake_samples = state ? wake_samples + 1 : 0;
        if (wake_samples >= 2) {
            enter_screen(LIVE);
            printf("Pod screen saver | awake\n");
            down = ignore_release = true;
            ups = 0;
        } else {
            saver_animate();
        }
        return;
    }
    const unsigned saver_seconds = saver_choices[saver_choice].seconds;
    if (screen == LIVE && !state && !down && saver_seconds &&
        now - last_activity >= pdMS_TO_TICKS(saver_seconds * 1000)) {
        last_activity = now;
        if (saver_start()) {
            wake_samples = 0;
            screen = SAVER;
            printf("Pod screen saver | active\n");
            return;
        }
    }
    if (state) {
        if (!down) {
            down = true;
            pressed_at = now;
            valid = 0;
        }
        ups = 0;
        if (state == 2) {
            last_rx = rx;
            last_ry = ry;
            ++valid;
        }
        if (screen == LIVE && !ignore_release && now - pressed_at >= pdMS_TO_TICKS(5000)) {
            ignore_release = true;
            const bool aligned = align_touch();
            enter_screen(CHANNELS);
            if (!aligned) set_message("Alignment not saved. Try again.");
        }
        return;
    }
    if (!down || ++ups < 3) return;
    down = false;
    if (ignore_release) {
        ignore_release = false;
        if (!touch_aligned && screen != LIVE) enter_screen(LIVE);
        return;
    }
    if (!touch_aligned || valid < 2) return;
    const int x = (int)lroundf(touch_transform[0] * last_rx + touch_transform[1] * last_ry + touch_transform[2]);
    const int y = (int)lroundf(touch_transform[3] * last_rx + touch_transform[4] * last_ry + touch_transform[5]);
    for (unsigned i = 0; i < nbuttons; ++i) {
        const button_t *b = &buttons[i];
        if (x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h) {
            action(b->id);
            return;
        }
    }
}

void pod_cal_ui_frame(const pod_cal_sample_t samples[POD_CHANNEL_COUNT], TickType_t started)
{
    if (screen != ENTRY) return;
    const pod_cal_sample_t sample = samples[selected];
    const unsigned cal_channel = calibration_channel(selected);
    const bool line_ac = cal_channel == POD_LINE_CAL_CHANNEL;
    const bool rms_only = pod_channels[selected].ac;
    const bool stale = (int32_t)(started - entry_started) <= 0 ||
                       (capture.active && (int32_t)(started - capture.requested) <= 0);
    if (stale) {
        if (!diagnostic_latched) {
            const pod_cal_sample_t waiting = {.rejection = "WAIT FRESH FRAME", .expected = sample.expected};
            draw_sample_panel(&waiting, "WAIT FRESH FRAME", true);
        }
        return;
    }
    last_sample = sample;
    if (!diagnostic_latched) draw_sample_panel(&sample, NULL, false);

    /* The whole acquisition frame must have begun after the operator tapped. */
    if (!capture.active || (int32_t)(started - capture.requested) <= 0) return;
    if (!sample.valid || !sample.calibratable) {
        capture.active = false;
        capture_diagnostic("LAST SAVE: REJECTED", pod_cal_sample_reason(&sample), sample, true);
        set_message("INPUT rejected. Edit or retry to resume.");
        return;
    }
    if (!capture.count) capture.low = capture.high = sample.nominal_v;
    if (sample.nominal_v < capture.low) capture.low = sample.nominal_v;
    if (sample.nominal_v > capture.high) capture.high = sample.nominal_v;
    capture.sum += sample.nominal_v;
    if (++capture.count < CAPTURE_WINDOWS) return;
    capture.active = false;
    const double nominal = capture.sum / CAPTURE_WINDOWS;
    const double lsb = POD_VOLTS_PER_CODE * pod_channels[selected].gain;
    const double tolerance = line_ac ? 0.3 : fmax(2.0 * lsb, fabs(nominal) * 0.005);
    if (capture.high - capture.low > tolerance) {
        capture_diagnostic("LAST SAVE: REJECTED", "CAPTURE DRIFT LIMIT", sample, true);
        printf("POD CAL %s drift=%.8g tolerance=%.8g low=%.8g high=%.8g\n", pod_channels[selected].name,
               capture.high-capture.low, tolerance, capture.low, capture.high);
        set_message("Reading moved. Let the source settle.");
        return;
    }
    const pod_cal_point_t point = {.nominal_v = nominal, .reference_v = capture.reference};
    bool fit_updated;
    const char *detail;
    const esp_err_t err = pod_cal_add_point_diagnostic(cal_channel, point, &fit_updated, &detail);
    if (err == ESP_OK) {
        reset_entry();
        draw_capture_progress();
        draw_entry();
        capture_diagnostic(fit_updated ? "LAST SAVE: FIT UPDATED" : "POINT SAVED; FIT HELD", detail, sample, !fit_updated);
        const unsigned count = pod_cal_point_count(cal_channel);
        printf("Pod calibration point saved: %s | %u points | %s\n", pod_channels[selected].name,
               count, fit_updated ? "fit updated" : "fit unchanged");
        set_message(fit_updated ? "Point saved. Calibration updated." :
                    count == 1 && !rms_only ? "Point saved. Add another reference." : "Point saved. Previous fit retained.");
    } else {
        capture_diagnostic(err == ESP_ERR_INVALID_ARG ? "POINT INPUT REJECTED" : "SAVE FAILED", detail, sample, true);
        printf("Pod calibration point rejected: %s | %s\n", esp_err_to_name(err), detail);
        if (err == ESP_ERR_INVALID_ARG) set_message("POINT INPUT rejected. Fit unchanged.");
        else {
            char error[48];
            snprintf(error, sizeof(error), "STORE: %s", esp_err_to_name(err));
            set_message(error);
        }
    }
}
