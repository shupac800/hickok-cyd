#include "pod_cal_sample.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    char raw[40];
    pod_cal_sample_t s={.valid=true,.calibratable=true,.nominal_v=.254,
                        .raw_min=1923,.raw_max=2173,.count=400,.expected=400};
    pod_cal_sample_raw(raw,sizeof(raw),&s);
    assert(!strcmp(raw,"ADC 1923..2173 400/400") && strlen(raw)<=22);
    assert(!strcmp(pod_cal_sample_reason(&s),"INPUT OK"));
    s.count=399; assert(!strcmp(pod_cal_sample_reason(&s),"MISSING SAMPLES"));
    s.count=0; s.raw_min=4095; s.raw_max=0;
    pod_cal_sample_raw(raw,sizeof(raw),&s);
    assert(!strcmp(raw,"ADC ----..---- 0/400"));
    s.rejection="GRID LOCK UNSTABLE"; assert(!strcmp(pod_cal_sample_reason(&s),s.rejection));
    s=(pod_cal_sample_t){0}; assert(!strcmp(pod_cal_sample_reason(&s),"NOT SAMPLED"));
    puts("pod_cal_sample: raw/count evidence, missing and explicit rejection formatting PASS");
}
