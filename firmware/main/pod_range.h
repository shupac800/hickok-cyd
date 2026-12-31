#pragma once

#include <stdbool.h>

/* Choice between a high and a low range that share one ADC input, so that
 * only the range in use is read on most scans. Values are magnitudes. */
typedef struct {
    double up;   /* the low range hands over at or above this */
    double down; /* the high range hands back below this */
    double dead; /* a low reading below this needs a look at the high range */
} pod_range_limits_t;

typedef struct {
    bool high;
    bool dead_checked;
    double low_below; /* return to the low range only below this */
} pod_range_t;

typedef enum { POD_RANGE_KEEP, POD_RANGE_CHECK, POD_RANGE_SWITCH } pod_range_action_t;

void pod_range_init(pod_range_t *r, const pod_range_limits_t *lim);

/* After a low-range reading. CHECK and SWITCH both ask for a high-range
 * reading in the same scan, which goes to pod_range_compare(). */
pod_range_action_t pod_range_low(pod_range_t *r, const pod_range_limits_t *lim,
                                 bool valid, bool clipped, double low);
void pod_range_compare(pod_range_t *r, const pod_range_limits_t *lim, pod_range_action_t action,
                       bool low_valid, double low, bool high_valid, double high);

/* After a high-range reading while the high range is in use. */
void pod_range_high(pod_range_t *r, const pod_range_limits_t *lim, bool valid, double high);
