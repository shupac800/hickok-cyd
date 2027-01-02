#pragma once
#include "pod_gm.h"
#include <stdint.h>

#define POD_TEST_SETTLE_US 150000
#define POD_TEST_FRESH_US 1000000
#define POD_TEST_POLL_US 100000
enum { TEST_P1=1, TEST_P2=2, TEST_P3=4, TEST_P4NL=8, TEST_P4L=16,
       TEST_P5=32, TEST_P6=64, TEST_P7=128 };
enum { COND_BIAS, COND_FIL, COND_PLATE, COND_SCREEN, COND_LINE, COND_IP, COND_GRID, COND_COUNT };
typedef struct {
    uint32_t epoch;
    uint8_t mask;
    bool ok, inhibited;
    int64_t since_us, polled_us;
} pod_test_stamp_t;
typedef struct {
    pod_test_stamp_t press;
    int64_t start_us, end_us;
    bool uninterrupted;
    uint32_t valid, calibrated;
    double conditions[COND_COUNT]; /* signed bias V, filament RMS V, plate/screen mean V,
                                   adjusted-primary RMS V, shunt mean mA, grid RMS V */
    unsigned bias_ch, fil_ch;
    pod_gm_result_t gm;
    const char *fault;
} pod_test_observation_t;
/* Displayed Gm: the mean of up to five valid readings, about 3 s at the usual
 * 0.6 s per reading. It is updated with every reading. */
#define POD_GM_AVERAGE 5
#define POD_GM_AVERAGE_US 3500000
typedef struct {
    double us[POD_GM_AVERAGE];
    int64_t at[POD_GM_AVERAGE];
    unsigned n;       /* readings held, oldest first */
    uint32_t epoch;   /* the press they belong to */
    int shifted;      /* side of the last reading that was far from the mean, or 0 */
    double shown;
} pod_gm_average_t;
void pod_gm_average(pod_gm_average_t *a, double us, int64_t at, uint32_t epoch);

typedef struct {
    pod_test_stamp_t press;
    const char *status;
    bool inhibited;
    bool lock_cycle;
    int64_t unlock_released_us;
    bool live, hold, result_valid, gas_baseline, gas_complete;
    bool gm_diagnostic; /* current no-response fit shown live, never held */
    bool ip_live; /* this frame has settled P4 plate current, whether or not Gm is valid */
    pod_test_observation_t result, baseline;
    pod_gm_average_t gm_average; /* result.gm keeps the single raw reading */
    double delta_bias_v, delta_ip_ma;
    uint32_t delta_valid;
} pod_test_t;
void pod_test_poll(pod_test_t *s, bool ok, uint8_t mask, int64_t now, bool inhibited);
/* Independent reader owns the stamp. Display imports it without treating a
 * slow render as a gap in physical sampling. Missed edges still invalidate. */
void pod_test_sensor(pod_test_stamp_t *stamp, bool ok, uint8_t mask, int64_t now, bool inhibited);
void pod_test_sensed(pod_test_t *s, pod_test_stamp_t stamp, int64_t now, bool inhibited);
void pod_test_frame(pod_test_t *s, const pod_test_observation_t *o, int64_t now);
const char *pod_test_context(uint8_t mask);
