#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "pod_profile.h"

// C1 logical channel 3 (AIN4) uses mA throughout, including the legacy _v fields.
static inline const char *pod_unit(unsigned channel, bool ac)
{
#ifdef POD_CURRENT_CHANNEL
    if (channel == POD_CURRENT_CHANNEL) return "mA";
#else
    (void)channel;
#endif
    return ac ? "VAC" : "VDC";
}

/* Rev B adds a ninth logical channel: the low filament range shares AIN3 with FIL_HI. */
#ifdef POD_REV_B
#define POD_CHANNEL_COUNT 9
#define POD_FIL_LO_CHANNEL 7u
#else
#define POD_CHANNEL_COUNT 8
#endif
#define POD_LINE_CHANNEL (POD_CHANNEL_COUNT - 1)
#define POD_LINE_CAL_CHANNEL POD_CHANNEL_COUNT
#define POD_CAL_MAX_POINTS 16u
#define POD_VOLTS_PER_CODE (3.000 / 4096.0)

typedef struct {
    const char *name;
    bool ac;
    double gain;
    double zero_code;
} pod_channel_t;

extern const pod_channel_t pod_channels[POD_CHANNEL_COUNT];

// Keep ADC and saved calibration indices stable when a board reserves an input.
static inline bool pod_channel_enabled(unsigned ch)
{
    return ch < POD_CHANNEL_COUNT && pod_channels[ch].name != NULL;
}

typedef struct {
    double gain;
    double offset_v;
} pod_cal_coefficients_t;

typedef struct {
    double nominal_v;
    double reference_v;
} pod_cal_point_t;

esp_err_t pod_cal_init(void);
bool pod_cal_valid(unsigned channel);
double pod_cal_apply(unsigned channel, double nominal_v);
unsigned pod_cal_point_count(unsigned channel);
esp_err_t pod_cal_add_point(unsigned channel, pod_cal_point_t point, bool *fit_updated);
/* Same storage/fit rules, with a static reason for input rejection or a held
 * fit. A valid point may be saved while the previous fit remains unchanged. */
esp_err_t pod_cal_add_point_diagnostic(unsigned channel, pod_cal_point_t point,
                                     bool *fit_updated, const char **detail);
esp_err_t pod_cal_clear(unsigned channel);
esp_err_t pod_cal_load_touch(float transform[6]);
esp_err_t pod_cal_save_touch(const float transform[6]);
esp_err_t pod_cal_load_light_theme(bool *enabled);
esp_err_t pod_cal_save_light_theme(bool enabled);
esp_err_t pod_cal_load_saver(uint8_t *choice);
esp_err_t pod_cal_save_saver(uint8_t choice);
esp_err_t pod_cal_load_flip(bool *flipped);
esp_err_t pod_cal_save_flip(bool flipped);
bool pod_cal_line_enabled(void);
esp_err_t pod_cal_set_line_enabled(bool enabled);
