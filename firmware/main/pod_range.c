#include "pod_range.h"

#include <math.h>

/* The high range must see this much before a near-zero low range is called broken. */
#define BROKEN_LOW_MIN 2.0

void pod_range_init(pod_range_t *r, const pod_range_limits_t *lim)
{
    *r = (pod_range_t){.high = true, .low_below = lim->down};
}

pod_range_action_t pod_range_low(pod_range_t *r, const pod_range_limits_t *lim,
                                 bool valid, bool clipped, double low)
{
    if (clipped || (valid && low >= lim->up)) return POD_RANGE_SWITCH;
    /* An unstable window or a missing reply says nothing about the range. */
    if (!valid) return POD_RANGE_KEEP;
    if (low >= lim->dead) {
        r->dead_checked = false;
        return POD_RANGE_KEEP;
    }
    return r->dead_checked ? POD_RANGE_KEEP : POD_RANGE_CHECK;
}

void pod_range_compare(pod_range_t *r, const pod_range_limits_t *lim, pod_range_action_t action,
                       bool low_valid, double low, bool high_valid, double high)
{
    const double band = lim->up - lim->down;
    if (action == POD_RANGE_SWITCH) {
        /* If the ranges disagree, the high one may already read below "down".
         * Ask for a further full band, so that they cannot alternate. */
        r->high = true;
        r->low_below = high_valid ? fmin(lim->down, high - band) : lim->down;
        return;
    }
    if (!low_valid || !high_valid) return;
    if (low < lim->dead) {
        r->dead_checked = true;
        if (high > BROKEN_LOW_MIN) {
            r->high = true;
            r->low_below = BROKEN_LOW_MIN;
            return;
        }
    }
    if (high >= lim->up + band) {
        r->high = true;
        r->low_below = lim->down;
    }
}

void pod_range_high(pod_range_t *r, const pod_range_limits_t *lim, bool valid, double high)
{
    if (!valid || high >= r->low_below) return;
    r->high = false;
    r->dead_checked = false;
    r->low_below = lim->down;
}
