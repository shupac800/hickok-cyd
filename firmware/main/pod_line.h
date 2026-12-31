#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define POD_LINE_MAX_V 135.5
#define POD_LINE_NOMINAL_SCALE (120.0 / 0.397)

typedef struct {
    uint32_t at_us;
    unsigned code;
} pod_line_sample_t;

typedef struct {
    double rms_counts;
    double frequency_hz;
} pod_line_signal_t;

bool pod_line_measure(const pod_line_sample_t *samples, size_t count, pod_line_signal_t *out);

typedef struct {
    double mean_counts;
    double rms_counts;
    double frequency_hz; /* zero when no periodic reference was found */
    unsigned cycles; /* zero for low-ripple full-window integration */
} pod_wave_signal_t;

/* GRID_SIG lock-in. Supply the current scan's line frequency, or zero to
 * derive it from a clean bench sine. wave.rms_counts retains the full AC
 * for overload checks, even if the fundamental is unstable. */
bool pod_grid_measure(const pod_line_sample_t *samples, size_t count, double hz,
                      pod_wave_signal_t *wave, double *fundamental_counts);

/* 2 kHz nominal sampling per input, whole mains cycles for AC and pulsating DC. */
bool pod_wave_measure(const pod_line_sample_t *samples, size_t count,
                      bool rectified, pod_wave_signal_t *out);

/* FIL_HI AC RMS, including harmonics. Zero Hz selects local timing when
 * this scan has no valid line reference. */
bool pod_filament_measure(const pod_line_sample_t *samples, size_t count,
                          double line_hz, pod_wave_signal_t *out);
