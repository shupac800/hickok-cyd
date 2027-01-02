#include "pod_gm.h"
#include <math.h>
#include <string.h>

#define TAU 6.2831853071795864769
#define MAX_HARMONIC 12
/* Rectifier ripple is entirely even, so carry its even terms further out. */
static const unsigned char orders[] = {1, 2, 3, 4, 5, 6, 8, 10, 12};
#define HARMONICS (sizeof(orders) / sizeof(orders[0]))
#define TERMS (1 + 2 * HARMONICS)

/* One sine and cosine per sample; the rest follow by angle addition. */
static void basis(double phase, double v[TERMS])
{
    const double s1 = sin(phase), c1 = cos(phase);
    double sn = s1, cn = c1;
    unsigned term = 0;
    v[0] = 1;
    for (unsigned h = 1; h <= MAX_HARMONIC; ++h) {
        if (term < HARMONICS && orders[term] == h) {
            v[2*term+1] = sn;
            v[2*term+2] = cn;
            ++term;
        }
        const double next = sn*c1 + cn*s1;
        cn = cn*c1 - sn*s1;
        sn = next;
    }
}

/* Harmonic regression at actual sample times. The constant and the higher
 * terms prevent finite-window rectified background leaking into the fundamental.
 * Workspace is supplied by caller's stack; no shared mutable estimator state. */
static bool fit(const pod_line_sample_t *s, size_t n, double hz, double start,
                double end, double out[TERMS], double *residual)
{
    double a[TERMS][TERMS + 1] = {0};
    double v[TERMS];
    unsigned used = 0;
    for (size_t k = 0; k < n; ++k) {
        if (s[k].at_us < start || s[k].at_us > end) continue;
        const double phase = TAU * hz * (s[k].at_us - start) * 1e-6;
        basis(phase, v);
        /* Voronoi time weights, clipped to the common whole-cycle interval. */
        const double left = k ? .5 * (s[k-1].at_us + (double)s[k].at_us) : start;
        const double right = k+1 < n ? .5 * (s[k].at_us + (double)s[k+1].at_us) : end;
        const double w = (fmin(end, right) - fmax(start, left)) / 500;
        for (unsigned i = 0; i < TERMS; ++i) {
            const double wv = w*v[i];
            for (unsigned j = i; j < TERMS; ++j) a[i][j] += wv*v[j];
            a[i][TERMS] += wv*s[k].code;
        }
        ++used;
    }
    for (unsigned i = 1; i < TERMS; ++i)
        for (unsigned j = 0; j < i; ++j) a[i][j] = a[j][i];
    if (used < 200) return false;
    for (unsigned i = 0; i < TERMS; ++i) {
        unsigned pivot = i;
        for (unsigned k = i+1; k < TERMS; ++k)
            if (fabs(a[k][i]) > fabs(a[pivot][i])) pivot = k;
        if (fabs(a[pivot][i]) < 1e-8) return false;
        for (unsigned j = i; j <= TERMS; ++j) {
            double t = a[i][j]; a[i][j] = a[pivot][j]; a[pivot][j] = t;
        }
        const double d = a[i][i];
        for (unsigned j = i; j <= TERMS; ++j) a[i][j] /= d;
        for (unsigned k = 0; k < TERMS; ++k) {
            if (k == i) continue;
            const double f = a[k][i];
            for (unsigned j = i; j <= TERMS; ++j) a[k][j] -= f*a[i][j];
        }
    }
    for (unsigned i = 0; i < TERMS; ++i) out[i] = a[i][TERMS];
    double ss = 0;
    for (size_t k = 0; k < n; ++k) {
        if (s[k].at_us < start || s[k].at_us > end) continue;
        const double phase = TAU * hz * (s[k].at_us - start) * 1e-6;
        double y = 0;
        basis(phase, v);
        for (unsigned i = 0; i < TERMS; ++i) y += out[i]*v[i];
        ss += (s[k].code-y)*(s[k].code-y);
    }
    *residual = sqrt(ss/used);
    return true;
}

static bool timing(const pod_line_sample_t *s, size_t n, unsigned lo, unsigned hi)
{
    if (!s || n != 400) return false;
    for (size_t k = 0; k < n; ++k) {
        if (s[k].code < lo || s[k].code > hi) return false;
        if (k && (s[k].at_us <= s[k-1].at_us ||
                  s[k].at_us-s[k-1].at_us < 300 || s[k].at_us-s[k-1].at_us > 700)) return false;
    }
    const double dt = (s[n-1].at_us-s[0].at_us)/(double)(n-1);
    return dt >= 440 && dt <= 580;
}

pod_gm_result_t pod_gm_measure(const pod_line_sample_t *g, size_t ng,
                             const pod_line_sample_t *i, size_t ni,
                             double hz, const pod_gm_scale_t *s)
{
    pod_gm_result_t r = {.reason = "SAMPLES/CLIP"};
    if (!s || !isfinite(s->grid_v_per_code) || s->grid_v_per_code <= 0 ||
        !isfinite(s->current_ma_per_code) || s->current_ma_per_code <= 0 ||
        !isfinite(s->current_nominal_ma_per_code) || s->current_nominal_ma_per_code <= 0 ||
        !isfinite(s->current_zero_code) || !isfinite(s->current_offset_ma) ||
        !isfinite(s->max_grid_peak_v) || s->max_grid_peak_v <= 0 ||
        !isfinite(s->max_current_peak_ma) || s->max_current_peak_ma <= 0) return r;
    if (!timing(g, ng, s->rail_low, s->rail_high) || !timing(i, ni, s->rail_low, s->rail_high)) return r;
    r.reason = "NO FREQUENCY";
    if (!isfinite(hz) || hz < 45 || hz > 65) return r;
    const double start = fmax(g[0].at_us, i[0].at_us);
    const double end = fmin(g[ng-1].at_us, i[ni-1].at_us);
    r.reason = "WINDOW MISMATCH";
    if (end-start < 160000) return r;
    r.cycles = (unsigned)floor((end-start)*1e-6*hz);
    if (r.cycles < 8) return r;
    r.duration_us = r.cycles*1e6/hz;
    double gf[TERMS], ip[TERMS], gr, ir;
    if (!fit(g, ng, hz, start, start+r.duration_us, gf, &gr) ||
        !fit(i, ni, hz, start, start+r.duration_us, ip, &ir)) return r;
    r.reason = "INPUT OVERLOAD";
    for (size_t k = 0; k < ni; ++k) {
        if (fabs((i[k].code-s->current_zero_code)*s->current_nominal_ma_per_code) > s->max_current_peak_ma ||
            fabs((i[k].code-s->current_zero_code)*s->current_ma_per_code+s->current_offset_ma) > s->max_current_peak_ma ||
            fabs((g[k].code-gf[0])*s->grid_v_per_code) > s->max_grid_peak_v) return r;
    }
    const double gs = gf[1]*s->grid_v_per_code, gc = gf[2]*s->grid_v_per_code;
    const double power = gs*gs+gc*gc;
    r.grid_rms_v = sqrt(power/2);
    r.reason = "N/A: NO DRIVE"; /* F cannot be identified from unsensed selector. */
    if (r.grid_rms_v < .05 || sqrt(gf[1]*gf[1]+gf[2]*gf[2]) < 16) return r;
    r.reason = "GRID DISTORTION";
    /* J5 normally carries full-wave bias ripple, often larger than the drive.
     * Its even harmonics are orthogonal to the fundamental, and mixing with
     * the even plate envelope yields only even products. Report them, but
     * reject only odd harmonics and energy the periodic model cannot explain. */
    double even = 0, odd = 0;
    for (unsigned k = 1; k < HARMONICS; ++k) {
        const double p = gf[2*k+1]*gf[2*k+1] + gf[2*k+2]*gf[2*k+2];
        if (orders[k] & 1) odd += p; else even += p;
    }
    r.grid_ripple_rms_v = sqrt(even/2)*s->grid_v_per_code;
    r.grid_other_rms_v = sqrt(odd/2+gr*gr)*s->grid_v_per_code;
    if (r.grid_other_rms_v > .2*r.grid_rms_v) return r;
    r.us = 1000*s->current_ma_per_code*(ip[1]*gs+ip[2]*gc)/power;
    r.quadrature_us = 1000*s->current_ma_per_code*(ip[2]*gs-ip[1]*gc)/power;
    r.ip_mean_ma = (ip[0]-s->current_zero_code)*s->current_ma_per_code+s->current_offset_ma;
    r.current_residual_ma = ir*s->current_ma_per_code;
    r.hz = hz;
    r.samples = (unsigned)ng;
    r.reason = "COMPUTED PROVISIONAL";
    r.valid = isfinite(r.us) && isfinite(r.quadrature_us) && isfinite(r.ip_mean_ma);
    /* A fitted zero cannot distinguish a nonresponding tube from an open or
     * unsensed current path. Use a three-sigma regression diagnostic floor,
     * with at least ideal quantization noise, rather than a tube Gm cutoff.
     * Even a detected response does not prove the physical path is correct. */
    r.current_fundamental_ma = hypot(ip[1], ip[2])*s->current_ma_per_code;
    const double fitted_samples = r.duration_us / ((i[ni-1].at_us-i[0].at_us)/(double)(ni-1));
    r.response_floor_ma = 3*s->current_ma_per_code*fmax(ir, 1/sqrt(12))*sqrt(2/fitted_samples);
    r.no_response = r.valid && r.current_fundamental_ma <= r.response_floor_ma;
    if (r.no_response) r.reason = "NO MEASURABLE RESPONSE";
    return r;
}
