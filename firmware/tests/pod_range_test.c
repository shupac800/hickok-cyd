/* Host test: cc -std=c11 -Wall -Wextra -Werror -I main tests/pod_range_test.c main/pod_range.c -lm -o /tmp/pod_range_test && /tmp/pod_range_test */
#include "pod_range.h"

#include <assert.h>
#include <stdio.h>

static const pod_range_limits_t lim = {.up = 14.0, .down = 13.5, .dead = 0.5};
static unsigned extra; /* high reads added to scans that began on the low range */

/* One scan at true value v. The low range reads v * low_gain and clips at 21. */
static bool scan(pod_range_t *r, double v, double low_gain)
{
    if (r->high) {
        pod_range_high(r, &lim, true, v);
        return true;
    }
    const double low = v * low_gain;
    const bool clipped = low > 21;
    const pod_range_action_t action = pod_range_low(r, &lim, !clipped, clipped, low);
    if (action != POD_RANGE_KEEP) {
        ++extra;
        pod_range_compare(r, &lim, action, !clipped, low, true, v);
    }
    return r->high;
}

int main(void)
{
    pod_range_t r;
    pod_range_init(&r, &lim);
    assert(scan(&r, 6.3, 1)); /* first scan on the high range, then the low one */
    extra = 0;
    for (int i = 0; i < 100; ++i) assert(!scan(&r, 6.3, 1));
    assert(extra == 0);

    /* Rising past the threshold or into clipping shows the high range in the same scan. */
    assert(scan(&r, 14.2, 1) && extra == 1);
    for (int i = 0; i < 100; ++i) assert(scan(&r, 13.6, 1));
    scan(&r, 6.3, 1);
    assert(!scan(&r, 6.3, 1));
    assert(scan(&r, 117, 1));
    scan(&r, 6.3, 1);
    assert(!r.high);

    /* Ranges that disagree by 5% must not alternate at any steady input. */
    for (int k = 0; k < 2; ++k) for (double v = 12; v < 16; v += 0.01) {
        const double gain = k ? 1.05 : 0.95;
        pod_range_init(&r, &lim);
        for (int i = 0; i < 5; ++i) scan(&r, v, gain);
        const bool settled = r.high;
        for (int i = 0; i < 50; ++i) { scan(&r, v, gain); assert(r.high == settled); }
    }

    /* A true zero costs one extra high read, not one per scan. */
    pod_range_init(&r, &lim);
    scan(&r, 0, 1);
    extra = 0;
    for (int i = 0; i < 100; ++i) assert(!scan(&r, 0, 1));
    assert(extra == 1);

    /* A dead low path never shows zero for a live input, and the choice holds. */
    pod_range_init(&r, &lim);
    for (int i = 0; i < 100; ++i) assert(scan(&r, 6.3 - 0.02 * i, 0));

    /* An unstable window keeps the range. The periodic check catches a low
     * range that reads far too little. */
    pod_range_init(&r, &lim);
    scan(&r, 6.3, 1);
    assert(pod_range_low(&r, &lim, false, false, 0) == POD_RANGE_KEEP);
    pod_range_compare(&r, &lim, POD_RANGE_CHECK, true, 6.3, true, 6.2);
    assert(!r.high);
    pod_range_compare(&r, &lim, POD_RANGE_CHECK, true, 5, true, 20);
    assert(r.high);
    puts("PASS");
}
