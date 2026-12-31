#pragma once

#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "pod_calibration.h"
#include "pod_cal_sample.h"

typedef struct {
    uint16_t bg, rule, text, dim, warn, label, digits, button, button_edge;
    uint16_t sw_hi_bg, sw_hi_fg;
} pod_ui_theme_t;

void pod_cal_ui_init(void);
void pod_cal_ui_draw_home_controls(void);
const pod_ui_theme_t *pod_cal_ui_theme(void);
const char *pod_cal_ui_channel_name(unsigned channel);
bool pod_cal_ui_touch_ready(void);
bool pod_cal_ui_show_readings(void);
void pod_cal_ui_poll(void);
void pod_cal_ui_note_activity(void);
void pod_cal_ui_frame(const pod_cal_sample_t samples[POD_CHANNEL_COUNT], TickType_t started);
