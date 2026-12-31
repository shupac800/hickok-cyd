#include "pod_cal_sample.h"
#include <stdio.h>

const char *pod_cal_sample_reason(const pod_cal_sample_t *s)
{
    if (s->rejection) return s->rejection;
    if (!s->expected) return "NOT SAMPLED";
    if (!s->count) return "NO ADC REPLY";
    if (s->count != s->expected) return "MISSING SAMPLES";
    if (!s->valid) return "INVALID INPUT";
    return s->calibratable ? "INPUT OK" : "NOT CALIBRATABLE";
}

void pod_cal_sample_raw(char *text, size_t size, const pod_cal_sample_t *s)
{
    if (s->count)
        snprintf(text, size, "ADC %u..%u %u/%u", s->raw_min, s->raw_max, s->count, s->expected);
    else snprintf(text, size, "ADC ----..---- 0/%u", s->expected);
}
