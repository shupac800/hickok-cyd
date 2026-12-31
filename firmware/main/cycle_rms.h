/* Shared, host-testable AC-only RMS accumulator. No ESP-IDF dependencies.
 * Each entry is one actual rising-crossing-to-rising-crossing interval.
 * Keep raw moments: sqrt(sum(x*x)/N - (sum(x)/N)^2), never average RMS.
 * Boundaries are at sample resolution (50 us nominal); no sine assumption.
 */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define LINE_PRECISION_CYCLES 300u
#define LINE_HISTORY_CYCLES 600u
#define LINE_AC_METHOD 2u

typedef struct {
    uint32_t n;
    uint64_t sum, square;
} line_moments_t;

typedef struct {
    line_moments_t ring[LINE_HISTORY_CYCLES], current;
    unsigned head, have;
    bool started;
} line_cycle_rms_t;

static inline void line_cycle_reset(line_cycle_rms_t *s)
{
    memset(s, 0, sizeof(*s));
}

static inline double line_moments_rms(line_moments_t m)
{
    if (!m.n) return 0;
    double mean = (double)m.sum / m.n;
    double power = (double)m.square / m.n - mean * mean;
    return sqrt(power > 0 ? power : 0);
}

static inline double line_cycle_value(const line_cycle_rms_t *s, unsigned cycles)
{
    line_moments_t total = {0};
    unsigned have = s->have < cycles ? s->have : cycles;
    for (unsigned k = 0; k < have; ++k) {
        const line_moments_t *m = &s->ring[(s->head + LINE_HISTORY_CYCLES - 1 - k) % LINE_HISTORY_CYCLES];
        total.n += m->n;
        total.sum += m->sum;
        total.square += m->square;
    }
    return line_moments_rms(total);
}

/* Returns true when a complete, plausible 40--70 Hz cycle was stored.
 * A missing/extra crossing discards all precision history rather than
 * silently stitching across a gap. sample_hz must be positive. */
static inline bool line_cycle_push(line_cycle_rms_t *s, unsigned v, bool rising, double sample_hz)
{
    bool complete = false;
    if (rising) {
        if (s->started) {
            unsigned n = s->current.n;
            if (n >= sample_hz / 70.0 && n <= sample_hz / 40.0) {
                s->ring[s->head] = s->current;
                s->head = (s->head + 1) % LINE_HISTORY_CYCLES;
                if (s->have < LINE_HISTORY_CYCLES) ++s->have;
                complete = true;
            } else line_cycle_reset(s);
        }
        s->started = true;
        s->current = (line_moments_t){0};
    }
    if (s->started) {
        ++s->current.n;
        s->current.sum += v;
        s->current.square += (uint64_t)v * v;
        if (s->current.n > sample_hz / 40.0) line_cycle_reset(s);
    }
    return complete;
}

static inline bool line_cal_ready(bool in_range, unsigned cycles, double fast, double settled,
                                  double spread)
{
    return in_range && cycles >= LINE_PRECISION_CYCLES && settled > 0 &&
           fabs(fast - settled) / settled <= 0.002 && spread <= 0.01;
}

typedef struct { int first, second; bool below; } line_crossing_t;
static inline void line_crossing_reset(line_crossing_t *s, int midpoint)
{
    *s = (line_crossing_t){.first = midpoint * 8, .second = midpoint * 8};
}
static inline bool line_crossing_push(line_crossing_t *s, int v, int ref, int hyst)
{
    s->first += v - s->first / 8;
    s->second += s->first / 8 - s->second / 8;
    int fv = s->second / 8;
    if (fv < ref - hyst) s->below = true;
    else if (s->below && fv > ref + hyst) { s->below = false; return true; }
    return false;
}
static inline bool line_step_changed(double *ref, int *away, double rms)
{
    if (*ref <= 0) *ref = rms;
    double dev = *ref > 0 ? (rms - *ref) / *ref : 0;
    if (fabs(dev) > 0.01) {
        int side = dev > 0 ? 1 : -1;
        if (*away == side) { *ref = rms; *away = 0; return true; }
        *away = side;
    } else { *away = 0; *ref += (rms - *ref) / 15.0; }
    return false;
}
