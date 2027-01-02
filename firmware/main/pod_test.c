#include "pod_test.h"
#include <math.h>

static bool p4(uint8_t m) { return m == TEST_P4NL || m == TEST_P4L; }
void pod_test_sensor(pod_test_stamp_t *p, bool ok, uint8_t mask, int64_t now, bool inhibited)
{
    if (!p->epoch || p->ok != ok || p->mask != mask || p->inhibited != inhibited ||
        now-p->polled_us > POD_TEST_POLL_US) {
        ++p->epoch;
        p->since_us = now;
    }
    p->ok = ok;
    p->mask = mask;
    p->polled_us = now;
    p->inhibited = inhibited;
}

void pod_test_sensed(pod_test_t *s, pod_test_stamp_t p, int64_t now, bool inhibited)
{
    const bool lost = s->press.epoch && p.epoch != s->press.epoch &&
                      (p.epoch != s->press.epoch+1 || p.mask == s->press.mask);
    if (lost) {
        s->gm_diagnostic = false;
        s->result_valid = s->live = s->hold = s->gas_baseline = s->gas_complete = false;
        s->delta_valid = 0;
    }
    /* The independent reader, rather than the display loop, establishes gaps. */
    s->press.polled_us = p.polled_us;
    pod_test_poll(s, p.ok && now-p.polled_us <= POD_TEST_POLL_US, p.mask, now, inhibited || p.inhibited);
    s->press = p;
    if (lost && !inhibited && !p.inhibited && p.ok) s->status = "NO VALID CAPTURE";
}
static bool supported(uint8_t m)
{
    return p4(m) || m == TEST_P1 || m == TEST_P2 || m == TEST_P3 ||
           m == TEST_P5 || m == (TEST_P5|TEST_P6) || m == TEST_P7 || m == 0;
}
const char *pod_test_context(uint8_t m)
{
    switch (m) {
    case 0: return "IDLE / manual controls unsensed";
    case TEST_P1: return "P1 delicate detector / shunt path unverified; use stock scale; no Gm";
    case TEST_P2: return "P2 cold-cathode / shunt path unverified; use stock scale; no Gm";
    case TEST_P3: return "P3 rectifier / shunt path unverified; use stock scale; no Gm";
    case TEST_P4NL: return "P4NL momentary / actuator sensed; contacts and current path unverified";
    case TEST_P4L: return "P4L locking / actuator sensed; release manually; no software cutoff";
    case TEST_P5: return "P5 gas baseline / actuator only; no grid-current or pass/fail inference";
    case TEST_P5|TEST_P6: return "P5+P6 gas second / signed bias and shunt-Ip changes only";
    case TEST_P7: return "P7 stock incoming-mains indication / Pod measures separate adjusted primary";
    default: return "Ambiguous simultaneous actuators / unsupported sequence";
    }
}

void pod_test_poll(pod_test_t *s, bool ok, uint8_t mask, int64_t now, bool inhibited)
{
    /* Manual section 9: NL mechanically releases L. Its optical indication
     * during that action must never become a new momentary measurement.
     * Require a settled all-up interval before a subsequent NL can re-arm. */
    if (ok && mask == TEST_P4L) s->lock_cycle = true;
    if (s->lock_cycle) {
        if (ok && mask == 0) {
            if (!s->unlock_released_us) s->unlock_released_us = now;
            if (now-s->unlock_released_us >= POD_TEST_SETTLE_US) s->lock_cycle = false;
        } else s->unlock_released_us = 0;
    }
    const bool gap = s->press.polled_us && now-s->press.polled_us > POD_TEST_POLL_US;
    const bool changed = !s->press.epoch || s->press.ok != ok || s->press.mask != mask || gap || inhibited != s->inhibited;
    s->inhibited = inhibited;
    s->press.polled_us = now;
    if (changed) {
        s->gm_diagnostic = false;
        const uint8_t old = s->press.mask;
        const bool release = ok && !mask && p4(old) && s->result_valid &&
                             now-s->result.end_us <= POD_TEST_FRESH_US && !gap && !inhibited;
        const bool gas_second = ok && old == TEST_P5 && mask == (TEST_P5|TEST_P6) &&
                                s->gas_baseline && now-s->baseline.end_us <= POD_TEST_FRESH_US && !gap && !inhibited;
        const bool gas_release = ok && !mask && s->gas_complete &&
                                 old == (TEST_P5|TEST_P6) && !gap && !inhibited;
        ++s->press.epoch;
        s->press.mask = mask;
        s->press.ok = ok;
        s->press.since_us = now;
        s->live = false;
        s->hold = release || gas_release;
        s->result_valid = s->hold;
        if (!gas_second && !gas_release) {
            s->gas_baseline = s->gas_complete = false;
            s->delta_valid = 0;
        }
        s->status = s->hold ? "HOLD provisional" : mask ? "SETTLING" :
                    (p4(old) ? "NO VALID CAPTURE" : old & (TEST_P5|TEST_P6) ? "GAS INCOMPLETE" : "IDLE");
        if (gas_release) s->status = "GAS HOLD";
        if (mask == (TEST_P5|TEST_P6) && !gas_second) s->status = "P5 FIRST REQUIRED";
    }
    if (!ok || inhibited || gap) {
        s->gm_diagnostic = false;
        s->live = s->hold = s->result_valid = s->gas_baseline = s->gas_complete = false;
        s->delta_valid = 0;
        s->status = !ok ? "SWITCH FAULT" : inhibited ? "TEST INHIBITED" : "POLL GAP";
    } else if (!supported(mask)) {
        s->gm_diagnostic = false;
        s->status = "AMBIGUOUS BUTTONS";
        s->result_valid = s->hold = false;
    } else if ((s->live || s->gm_diagnostic) && now-s->result.end_us > POD_TEST_FRESH_US) {
        s->gm_diagnostic = false;
        s->result_valid = s->live = false;
        s->status = "STALE CAPTURE";
        s->gas_baseline = s->gas_complete = false;
    }
    if (s->lock_cycle && (mask == TEST_P4NL || mask == (TEST_P4NL|TEST_P4L))) {
        s->gm_diagnostic = false;
        s->result_valid = s->live = s->hold = false;
        s->status = "P4 UNLOCK: NO GM";
    }
}

/* Start again with each press. Two readings in a row on the same side, more
 * than 3% (at least 30 uS) from the mean, are a real change such as a line or
 * bias adjustment, so restart from those two. One stray reading is averaged. */
void pod_gm_average(pod_gm_average_t *a, double us, int64_t at, uint32_t epoch)
{
    if (a->epoch != epoch) *a = (pod_gm_average_t){.epoch = epoch};
    unsigned drop = 0;
    while (drop < a->n && at-a->at[drop] > POD_GM_AVERAGE_US) ++drop;
    if (a->n && drop < a->n) {
        const double d = us-a->shown;
        const int side = fabs(d) <= fmax(30, .03*fabs(a->shown)) ? 0 : d > 0 ? 1 : -1;
        if (side && side == a->shifted) {
            drop = a->n-1;
            a->shifted = 0;
        } else a->shifted = side;
    } else a->shifted = 0;
    if (a->n-drop == POD_GM_AVERAGE) ++drop;
    a->n -= drop;
    for (unsigned k = 0; k < a->n; ++k) { a->us[k] = a->us[k+drop]; a->at[k] = a->at[k+drop]; }
    a->us[a->n] = us;
    a->at[a->n++] = at;
    a->shown = 0;
    for (unsigned k = 0; k < a->n; ++k) a->shown += a->us[k]/a->n;
}

void pod_test_frame(pod_test_t *s, const pod_test_observation_t *o, int64_t now)
{
    const uint8_t m = s->press.mask;
    s->ip_live = false;
    s->gm_diagnostic = false;
    if (s->lock_cycle && m != TEST_P4L) return;
    if (!s->press.ok || !m || !supported(m)) return;
    const char *fault = o->fault;
    if (o->press.epoch != s->press.epoch || o->press.mask != m || !o->press.ok ||
        !o->uninterrupted || o->start_us < s->press.since_us+POD_TEST_SETTLE_US ||
        o->end_us <= o->start_us || now < o->end_us || now-o->end_us > POD_TEST_FRESH_US)
        fault = "NO VALID CAPTURE";
    else s->ip_live = p4(m) && !s->inhibited && !o->press.inhibited &&
                      (o->valid & o->calibrated & (1u << COND_IP));
    if (fault) {
        s->status = fault;
        s->result_valid = s->live = false;
        /* Crossing/settling frames are expected after P6. Sensor faults in a
         * new, settled second observation require a fresh baseline. */
        if (m == (TEST_P5|TEST_P6) && o->fault && o->press.epoch == s->press.epoch)
            s->gas_baseline = s->gas_complete = false;
        s->delta_valid = 0;
        return;
    }
    if (p4(m) && !o->gm.valid) {
        s->result_valid = s->live = false;
        s->status = o->gm.reason;
        return;
    }
    if (p4(m) && o->gm.no_response) {
        s->result = *o; /* preserve numeric fit and conditions as diagnostic evidence */
        s->result_valid = s->live = s->hold = false;
        s->gm_diagnostic = true;
        s->gm_average = (pod_gm_average_t){0};
        s->status = "CURRENT PATH UNVERIFIED";
        return;
    }
    if (m == (TEST_P5|TEST_P6) && !s->gas_baseline) {
        s->status = "P5 FIRST REQUIRED";
        s->result_valid = false;
        return;
    }
    s->result = *o;
    if (p4(m)) pod_gm_average(&s->gm_average, o->gm.us, o->end_us, s->press.epoch);
    s->result_valid = s->live = true;
    s->hold = false;
    s->status = p4(m) ? (m == TEST_P4L ? "LIVE P4L computed" : "LIVE P4NL computed") :
                m == TEST_P7 ? "P7 PRIMARY ONLY" : m == TEST_P1 ? "P1 PATH UNVERIF" :
                m == TEST_P2 ? "P2 PATH UNVERIF" : m == TEST_P3 ? "P3 PATH UNVERIF" : "P5 BASELINE";
    if (m == TEST_P5) {
        if (!(o->valid & (1u << COND_BIAS))) {
            s->status = "GAS BIAS INVALID";
            s->result_valid = s->gas_baseline = false;
            return;
        }
        s->baseline = *o;
        s->gas_baseline = true;
    } else if (m == (TEST_P5|TEST_P6)) {
        const uint32_t both = o->valid & s->baseline.valid & o->calibrated & s->baseline.calibrated;
        s->delta_valid = both & ((1u << COND_BIAS)|(1u << COND_IP));
        if (!(s->delta_valid & (1u << COND_BIAS))) {
            s->status = "GAS BIAS INVALID";
            s->result_valid = s->gas_baseline = s->gas_complete = false;
            return;
        }
        s->delta_bias_v = o->conditions[COND_BIAS]-s->baseline.conditions[COND_BIAS];
        s->delta_ip_ma = o->conditions[COND_IP]-s->baseline.conditions[COND_IP];
        s->gas_complete = true;
        s->status = "GAS DELTA READY";
    }
}
