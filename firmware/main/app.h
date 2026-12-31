#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#define MAX_POINTS 16

typedef enum { ST_WAIT, ST_OK, ST_NOSIG, ST_RANGE, ST_ASYM, ST_CLIP } status_t;
extern const char *const STATUS_NAME[];

typedef struct {
    unsigned windows;       /* completed since start */
    double rms_1s;          /* counts, from the last 5 windows */
    double rms_2s;          /* counts, from the last 10 windows */
    double rms_disp;        /* 300 whole cycles when ready; fast value while collecting */
    double rms_5s, rms_10s; /* 300/600 cycles: about 5/10 s at 60 Hz */
    unsigned precision_cycles;
    bool precision_ready, cal_ready;
    double spread_2s;       /* (max - min) / mean of window RMS over 2 s */
    double mean;            /* counts, last window */
    double peak;            /* counts, half the peak-to-peak, noise-resistant */
    int min, max;           /* counts, last second, stray samples ignored */
    double hz;              /* 0 when unknown */
    double sample_hz;       /* measured; 0 until known */
    unsigned window_n;      /* samples per window */
    status_t status;
} live_t;

typedef struct {
    double ref_v, rms;      /* meter reading, and the ADC RMS seen with it */
} cal_point_t;

typedef struct {
    uint32_t magic;
    uint8_t cal_valid, rot, bgr, invert, touch_valid, log, npoints, dark;   /* dark 0 = light colour scheme */
    double gain;            /* volts per count */
    double offset;          /* volts */
    double fit_err;         /* worst disagreement with the saved points, V */
    float tc[6];            /* touch: X = tc0*rx + tc1*ry + tc2, Y likewise */
    cal_point_t points[MAX_POINTS];
    /* Added December 3, 2026; older stored settings end before this. The
     * "was_dc" fields held a DC calibration that no longer exists; they stay
     * so that settings already stored keep their layout. */
    uint8_t was_dc[2];
    uint8_t saver;          /* screensaver delay: 0 30 s, 1 1 min, 2 5 min, 3 15 min, 4 off */
    uint8_t ac_method;      /* replaces reserved byte; preserves NVS layout */
    uint8_t pad2[4];
    double was_dc_fit[3];
    cal_point_t was_dc_points[8];
} settings_t;

extern settings_t g_set;
extern volatile bool g_orient_dirty;    /* redraw after rot/bgr/invert change */
extern volatile bool g_align_request;   /* console asked for touch alignment */
extern volatile int g_touch_z;          /* last touch pressure, for "get" */

void acq_start(void);
/* Copies the next n consecutive raw samples (n up to 256); false on timeout. */
bool acq_capture(uint16_t *out, unsigned n);
live_t app_snapshot(void);
bool app_readable(const live_t *st);
double app_line_volts(double rms);
/* The line voltage to show, or false when there is none to show: no AC
 * signal, a signal that cannot be measured, or no calibration. */
bool app_shown_volts(const live_t *st, double *volts);
/* Volts at the pin for a raw code, from the chip's factory data. */
double app_nominal_volts(double code);
esp_err_t app_settings_save(void);
/* Saves a line-voltage calibration point at the present signal level and
 * refits. msg gets one or two lines of at most 22 characters, split by a
 * newline. */
bool app_add_point(double ref_v, char *msg, size_t n);
void app_clear_cal(void);
void app_set_rot(unsigned rot);

void ui_task(void *arg);
