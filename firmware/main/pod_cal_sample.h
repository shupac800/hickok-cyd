#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* One acquisition window's calibration input, including failed windows.
 * nominal_v is usable only when valid; raw counts remain diagnostic evidence. */
typedef struct {
    double nominal_v;
    bool valid, calibratable;
    const char *rejection;
    uint16_t raw_min, raw_max, count, expected;
} pod_cal_sample_t;

const char *pod_cal_sample_reason(const pod_cal_sample_t *sample);
void pod_cal_sample_raw(char *text, size_t size, const pod_cal_sample_t *sample);
