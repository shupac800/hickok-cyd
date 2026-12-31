/* Host test: cc -std=c11 -Wall -Wextra -Werror -I main tests/pod_filament_test.c main/pod_line.c -lm -o /tmp/pod_filament_test && /tmp/pod_filament_test */
#include "pod_line.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

#define TAU 6.283185307179586
#define STEP (3.0 / 4096 * 2e6 / 15e3)
#define N 400
static pod_line_sample_t s[N];

static double uniform(void)
{
    static uint32_t seed = 539;
    seed = 1664525u * seed + 1013904223u;
    return (seed + 0.5) / 4294967296.0;
}

static double line_reference(double hz)
{
    for (unsigned i = 0; i < N; ++i) {
        unsigned t = 500*i + (unsigned)(uniform()*30);
        s[i] = (pod_line_sample_t){t, (unsigned)lround(2048 + 700*sin(TAU*hz*t*1e-6 + 0.7))};
    }
    pod_line_signal_t line;
    assert(pod_line_measure(s, N, &line));
    return line.frequency_hz;
}

static void filament(double hz, double volts, double third, double noise)
{
    const double phase = TAU * uniform();
    for (unsigned i = 0; i < N; ++i) {
        unsigned t = 700 + 500*i + (unsigned)(uniform()*60);
        const double theta = TAU*hz*t*1e-6 + phase;
        const double v = sqrt(2.0) * (volts*sin(theta) + third*sin(3*theta + 0.4));
        const double gaussian = sqrt(-2*log(uniform())) * cos(TAU*uniform());
        const double code = 2053.4 + v/STEP + noise*gaussian;
        assert(code > 8 && code < 4087);
        s[i] = (pod_line_sample_t){t, (unsigned)lround(code)};
    }
}

int main(void)
{
    const double freq[] = {49.8, 50, 50.2, 59.8, 60, 60.2};
    const double taps[] = {0.6, 1.1, 1.5, 4.4, 5.8, 6.3, 12.6, 117};
    pod_wave_signal_t w;
    for (size_t k = 0; k < sizeof taps / sizeof *taps; ++k) {
        const double v = taps[k];
        const double noise = v < 2 ? 2 : 0;
        unsigned old_rejects = 0, rejects = 0, local_rejects = 0;
        double worst = 0, mean = 0;
        for (unsigned i = 0; i < 600; ++i) {
            const double hz = freq[i % 6];
            const double ref = line_reference(hz);
            filament(hz, v, 0, noise);
            if (!pod_wave_measure(s, N, false, &w)) ++old_rejects;
            if (!pod_filament_measure(s, N, 0, &w)) ++local_rejects;
            else {
                assert(fabs(w.frequency_hz - hz) < 0.6);
                assert(fabs(w.rms_counts*STEP - v) < (noise ? 0.09 : 0.015));
            }
            if (!pod_filament_measure(s, N, ref, &w)) { ++rejects; continue; }
            assert(w.cycles >= 7 && fabs(w.frequency_hz - ref) < 1e-6);
            mean += w.rms_counts * STEP;
            worst = fmax(worst, fabs(w.rms_counts*STEP - v));
        }
        printf("%.1f V: rejected %u -> %u of 600, mean %.4f V, max error %.4f V\n",
               v, old_rejects, rejects, mean/600, worst);
        printf("Without a LINE reference: %u rejects\n", local_rejects);
        assert(!rejects && !local_rejects && worst < (noise ? 0.09 : 0.015));
        /* Plain crossings may fail at the lowest taps, which the fallback must recover. */
        assert(noise || !old_rejects);
    }

    // AC RMS retains the third harmonic and removes the ADC pedestal.
    filament(59.9, 0.8, 0.6, 0);
    assert(pod_filament_measure(s, N, 59.9, &w) && fabs(w.rms_counts*STEP - 1) < 0.01);
    filament(60, 6.3, 0, 0);
    assert(pod_filament_measure(s, N, 0, &w) && fabs(w.rms_counts*STEP - 6.3) < 0.01);
    assert(!pod_filament_measure(s, N, NAN, &w));
    assert(!pod_filament_measure(s, N, 120, &w));
    assert(!pod_filament_measure(s, N, 50, &w));
    assert(!pod_filament_measure(s, 160, 60, &w));
    s[17].at_us += 700;
    assert(!pod_filament_measure(s, N, 60, &w));
    assert(!pod_filament_measure(s, N, 0, &w));
    s[17].at_us -= 700;
    s[0].code = 4095;
    assert(!pod_filament_measure(s, N, 60, &w));
    assert(!pod_filament_measure(s, N, 0, &w));
    filament(60, 1.1, 0, 0);
    for (unsigned i = N/2; i < N; ++i) s[i].code = 2053;
    assert(!pod_filament_measure(s, N, 60, &w));
    assert(!pod_filament_measure(s, N, 0, &w));
    filament(60, 0, 0, 2);
    assert(!pod_filament_measure(s, N, 60, &w));
    assert(!pod_filament_measure(s, N, 0, &w));
    filament(60, 0, 0, 0);
    assert(pod_filament_measure(s, N, 60, &w) && w.rms_counts == 0);
    puts("PASS");
}
