/* Host test: cc -std=c11 -Wall -Wextra -Werror -I main tests/pod_grid_test.c main/pod_line.c -lm -o /tmp/pod_grid_test && /tmp/pod_grid_test */
#include "pod_line.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

#define TAU 6.283185307179586
#define STEP (3.0 / 4096.0 * 2e6 / 510e3)
#define N 400
static pod_line_sample_t s[N];

// Separate sample windows and unrelated starting phases for LINE and GRID_SIG.
static double reference(double hz)
{
    for (unsigned i = 0; i < N; ++i) {
        unsigned t = 500*i + (unsigned)(15*(1 + sin(0.7*i)));
        s[i] = (pod_line_sample_t){t, (unsigned)lround(2048 + 760*sin(TAU*hz*t*1e-6 + 0.41))};
    }
    pod_line_signal_t line;
    assert(pod_line_measure(s, N, &line));
    return line.frequency_hz;
}

static void grid(double hz, double phase, double drive, double bias)
{
    for (unsigned i = 0; i < N; ++i) {
        unsigned t = 500*i + (unsigned)(15*(1 + sin(i*1.27 + phase)));
        double angle = TAU*hz*t*1e-6 + phase;
        double ripple = (TAU/4 * fabs(sin(angle + 0.37)) - 1) * bias;
        double v = sqrt(2.0)*drive*sin(angle) - ripple;
        double code = 2060 + v/STEP;
        assert(code >= 8 && code <= 4087);
        s[i] = (pod_line_sample_t){t, (unsigned)lround(code)};
    }
}

int main(void)
{
    const double freq[] = {49.8, 50, 50.2, 59.8, 60, 60.2};
    const double cases[][2] = {{0.25, 1}, {0.50, 3}, {2.5, 1}, {0, 4}, {0.25, 5}};
    pod_wave_signal_t w;
    double fundamental;
    for (size_t j = 0; j < sizeof(cases)/sizeof(cases[0]); ++j) {
        const double drive = cases[j][0], bias = cases[j][1];
        double worst = 0;
        unsigned failures = 0;
        for (size_t f = 0; f < sizeof(freq)/sizeof(freq[0]); ++f) {
            double ref = reference(freq[f]);
            for (int p = 0; p < 360; ++p) {
                grid(freq[f], p*TAU/360, drive, bias);
                if (!pod_grid_measure(s, N, ref, &w, &fundamental)) { ++failures; continue; }
                worst = fmax(worst, fabs(fundamental*STEP - drive));
                assert(w.rms_counts*STEP > drive);
            }
        }
        printf("%.2f V drive, %.1f V bias: %u rejects, max error %.5f V\n", drive, bias, failures, worst);
        assert(!failures && worst < 0.005);
    }

    // A clean bench reference and DC-only input both work without LineSense.
    grid(60, 1.1, 1, 0);
    assert(pod_grid_measure(s, N, 0, &w, &fundamental));
    assert(fabs(fundamental*STEP - 1) < 0.001);
    for (int i = 0; i < N; ++i) s[i].code = 2056;
    assert(pod_grid_measure(s, N, 0, &w, &fundamental) && fundamental == 0);
    assert(pod_grid_measure(s, N, 60, &w, &fundamental) && fundamental == 0);

    // A rail hit, missing sample, bad reference or abrupt change invalidates the result.
    grid(60, 0, 0.25, 1);
    assert(!pod_grid_measure(s, N, NAN, &w, &fundamental));
    assert(!pod_grid_measure(s, N, 120, &w, &fundamental));
    assert(!pod_grid_measure(s, 127, 60, &w, &fundamental));
    s[50].at_us += 600;
    assert(!pod_grid_measure(s, N, 60, &w, &fundamental));
    s[50].at_us -= 600;
    s[50].code = 4095;
    assert(!pod_grid_measure(s, N, 60, &w, &fundamental));
    s[50].code = 0;
    assert(!pod_grid_measure(s, N, 60, &w, &fundamental));
    grid(60, 0, 0.25, 1);
    for (int i = N/2; i < N; ++i) s[i].code = 2048;
    assert(!pod_grid_measure(s, N, 60, &w, &fundamental));

    // A strong 120 Hz component must remain visible to the full AC overload guard.
    for (int i = 0; i < N; ++i) {
        double a = TAU*120*i/2000 + 0.1;
        double v = 6.3 * (sin(a) + 0.2*sin(3*a));
        s[i] = (pod_line_sample_t){500*i, (unsigned)lround(2048 + v/STEP)};
    }
    assert(pod_grid_measure(s, N, 60, &w, &fundamental));
    assert(w.rms_counts*STEP > 4.2 && fundamental*STEP < 0.005);
    // Even a square wave that fails the lock check must still report overload.
    for (int i = 0; i < N; ++i)
        s[i] = (pod_line_sample_t){500*i, sin(TAU*120*i/2000 + 0.1) > 0 ? 3800u : 296u};
    (void)pod_grid_measure(s, N, 60, &w, &fundamental);
    assert(w.rms_counts*STEP > 4.2);
    puts("PASS");
}
