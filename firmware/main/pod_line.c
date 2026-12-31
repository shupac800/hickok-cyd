#include "pod_line.h"

#include <math.h>

/* Nominal 500 us spacing: four inputs share 8 kSPS. One late sample may stretch
 * an interval to 850 us, but the whole window must average close to 2 kSPS. */
static bool interval_ok(const pod_line_sample_t *s, size_t i)
{
    const uint32_t dt = s[i].at_us - s[i - 1].at_us;
    return dt >= 250 && dt <= 850;
}

static bool rate_ok(const pod_line_sample_t *s, size_t n)
{
    const uint32_t span = s[n - 1].at_us - s[0].at_us;
    return span >= 440 * (n - 1) && span <= 580 * (n - 1);
}

/* The shared line-test RMS approach uses complete rising-crossing intervals
 * and removes the mean before applying RMS. With 2 kSPS per input, use
 * sample timestamps and interpolate the two window boundaries. */
bool pod_line_measure(const pod_line_sample_t *samples, size_t count, pod_line_signal_t *out)
{
    if (!out || !samples || count < 128) return false;
    unsigned low = 4095, high = 0;
    double total = 0;
    for (size_t i = 0; i < count; ++i) {
        const unsigned code = samples[i].code;
        if (code < 8 || code > 4087) return false;
        if (i && !interval_ok(samples, i)) return false;
        if (code < low) low = code;
        if (code > high) high = code;
        total += code;
    }
    if (high - low < 120 || !rate_ok(samples, count)) return false;
    const double center = total / (double)count;

    bool armed = false;
    unsigned cycles = 0;
    double start = 0, end = 0, shortest = INFINITY, longest = 0;
    for (size_t i = 1; i < count; ++i) {
        const double x0 = samples[i - 1].code - center;
        const double x1 = samples[i].code - center;
        if (x0 < -8) armed = true;
        if (armed && x0 <= 0 && x1 > 0) {
            const double t0 = samples[i - 1].at_us, t1 = samples[i].at_us;
            const double crossing = t0 - x0 * (t1 - t0) / (x1 - x0);
            if (end > 0) {
                const double period = crossing - end;
                if (period < 1e6 / 66.0 || period > 1e6 / 45.0) return false;
                shortest = fmin(shortest, period);
                longest = fmax(longest, period);
                ++cycles;
            } else start = crossing;
            end = crossing;
            armed = false;
        }
    }
    if (cycles < 7 || longest - shortest > 0.03 * (end - start) / cycles) return false;

    double sum = 0, squares = 0;
    for (size_t i = 1; i < count; ++i) {
        const double t0 = samples[i - 1].at_us, t1 = samples[i].at_us;
        const double from = fmax(t0, start), to = fmin(t1, end);
        if (to <= from) continue;
        const double x0 = samples[i - 1].code - center;
        const double x1 = samples[i].code - center;
        const double span = to - from;
        const double midpoint = ((from + to) * 0.5 - t0) / (t1 - t0);
        /* Trapezoidal integration of the signal and of its sampled square. */
        sum += span * (x0 + (x1 - x0) * midpoint);
        squares += span * (x0 * x0 + (x1 * x1 - x0 * x0) * midpoint);
    }
    const double time = end - start;
    const double mean = sum / time;
    const double variance = squares / time - mean * mean;
    if (variance < 1000) return false;
    const double rms = sqrt(variance);
    const double positive = high - (center + mean), negative = center + mean - low;
    const double peak = fmax(positive, negative);
    if (fmin(positive, negative) < 0.75 * peak || peak < 1.15 * rms || peak > 2.0 * rms) return false;

    *out = (pod_line_signal_t){.rms_counts = rms, .frequency_hz = 1e6 * cycles / time};
    return true;
}

/* Compare the waveform with a delayed copy, interpolating at the actual
 * timestamps. A repeated signal survives even if noise moves individual
 * zero crossings. Two independent 2-count noise samples differ by about
 * 2.8 counts RMS, against 6.1 counts RMS for the lowest 0.6 V tap. */
static bool repeats_after(const pod_line_sample_t *s, size_t n, double delay_us,
                          double rms)
{
    double error = 0;
    size_t j = 1, pairs = 0;
    for (size_t i = 1; i < n; ++i) {
        const double t = s[i].at_us - delay_us;
        if (t < s[0].at_us) continue;
        while (j < i && s[j].at_us < t) ++j;
        const double fraction = (t - s[j-1].at_us) / (s[j].at_us - s[j-1].at_us);
        const double earlier = s[j-1].code + fraction * ((double)s[j].code - s[j-1].code);
        const double diff = s[i].code - earlier;
        error += diff * diff;
        ++pairs;
    }
    return pairs && error <= pairs * (0.60 * rms) * (0.60 * rms);
}

/* Timestamped integration for filament AC and rectified DC. The latter
 * uses two successive ripple periods to include both rectifier half-cycles.
 * Small signals (including a disconnected filament or steady bench DC) use
 * the whole time window; significant nonperiodic signals are rejected. */
static bool measure_wave(const pod_line_sample_t *samples, size_t count,
                         bool rectified, double line_hz, pod_wave_signal_t *out)
{
    if (!out || !samples || count < 128) return false;
    unsigned low = 4095, high = 0;
    for (size_t i = 0; i < count; ++i) {
        const unsigned code = samples[i].code;
        if (code < 8 || code > 4087) return false;
        if (i && !interval_ok(samples, i)) return false;
        if (code < low) low = code;
        if (code > high) high = code;
    }
    if (!rate_ok(samples, count)) return false;
    const double center = (low + high) * 0.5;
    double start = samples[0].at_us, end = samples[count - 1].at_us;
    unsigned cycles = 0;
    if (line_hz != 0) {
        if (!(line_hz >= 45 && line_hz <= 66) || end <= start) return false;
        const double period = 1e6 / line_hz;
        cycles = (unsigned)((end - start) / period);
        if (cycles < 7) return false;
        // Whole cycles need a period, not the phase of the earlier LINE scan.
        start += 0.5 * (end - start - cycles * period);
        end = start + cycles * period;
    } else if (high - low > (rectified ? 8u : 4u)) {
        const double hyst = fmax(0.5, fmin(8.0, (high - low) * 0.04));
        bool armed = false;
        unsigned crossings = 0, periods_per_cycle = 1;
        double previous = 0, pair_start = 0;
        double shortest = INFINITY, longest = 0;
        /* Time the crossings on a moving average over 5 samples (~2 ms), so
         * that noise on a slow crossing does not trip it early. The
         * integration uses the raw samples. */
        enum { SMOOTH = 5 };
        double window = 0, times = 0;
        for (size_t i = 0; i < SMOOTH; ++i) {
            window += samples[i].code - center;
            times += samples[i].at_us;
        }
        for (size_t i = SMOOTH; i < count; ++i) {
            const double x0 = window / SMOOTH;
            window += (double)samples[i].code - samples[i - SMOOTH].code;
            const double x1 = window / SMOOTH;
            const double t0 = times / SMOOTH;
            times += (double)samples[i].at_us - samples[i - SMOOTH].at_us;
            const double t1 = times / SMOOTH;
            if (x0 < -hyst) armed = true;
            if (!armed || x0 > 0 || x1 <= 0) continue;
            const double crossing = t0 - x0 * (t1 - t0) / (x1 - x0);
            if (!crossings) {
                start = pair_start = crossing;
            } else {
                const double interval = crossing - previous;
                if (rectified && crossings == 1 && interval <= 1e6 / 75.0) periods_per_cycle = 2;
                if (periods_per_cycle == 2 && (interval < 1e6 / 155.0 || interval > 1e6 / 75.0)) return false;
                if (crossings % periods_per_cycle == 0) {
                    const double period = crossing - pair_start;
                    if (period < 1e6 / 66.0 || period > 1e6 / 45.0) return false;
                    shortest = fmin(shortest, period);
                    longest = fmax(longest, period);
                    end = pair_start = crossing;
                    ++cycles;
                }
            }
            previous = crossing;
            ++crossings;
            armed = false;
        }
        /* PLATE and SCREEN use a 100 ms window, the others 200 ms. */
        if (cycles < (rectified ? 3u : 7u) || longest - shortest > 0.08 * (end - start) / cycles) return false;
    }
    double sum = 0, squares = 0;
    for (size_t i = 1; i < count; ++i) {
        const double t0 = samples[i - 1].at_us, t1 = samples[i].at_us;
        const double from = fmax(t0, start), to = fmin(t1, end);
        if (to <= from) continue;
        const double x0 = samples[i - 1].code - center;
        const double x1 = samples[i].code - center;
        const double span = to - from;
        const double midpoint = ((from + to) * 0.5 - t0) / (t1 - t0);
        sum += span * (x0 + (x1 - x0) * midpoint);
        squares += span * (x0 * x0 + (x1 * x1 - x0 * x0) * midpoint);
    }
    const double time = end - start;
    if (time <= 0) return false;
    const double mean = sum / time;
    const double rms = sqrt(fmax(0, squares / time - mean * mean));
    if (line_hz != 0 && high - low > 4) {
        // Catch both cycle-to-cycle glitches and slower changes within a scan.
        const double period = 1e6 / line_hz;
        if (!repeats_after(samples, count, period, rms) ||
            !repeats_after(samples, count, (cycles / 2) * period, rms)) return false;
    }
    *out = (pod_wave_signal_t){.mean_counts = center + mean,
                              .rms_counts = rms,
                              .frequency_hz = 1e6 * cycles / time,
                              .cycles = cycles};
    return true;
}

bool pod_wave_measure(const pod_line_sample_t *samples, size_t count,
                      bool rectified, pod_wave_signal_t *out)
{
    return measure_wave(samples, count, rectified, 0, out);
}

bool pod_filament_measure(const pod_line_sample_t *samples, size_t count,
                          double line_hz, pod_wave_signal_t *out)
{
    if (line_hz != 0) return measure_wave(samples, count, false, line_hz, out);
    if (pod_wave_measure(samples, count, false, out)) return true;
    if (!samples || !out || count < 128) return false;

    // No LINE and raw crossings failed. Smooth only the timing estimate
    // over 9 samples (~4 ms). Validate and integrate the original samples.
    enum { SMOOTH = 9 };
    double mean = 0;
    for (size_t i = 0; i < count; ++i) mean += samples[i].code;
    mean /= count;
    double sum = 0, first = 0, last = 0;
    bool armed = false;
    unsigned crossings = 0;
    for (size_t i = 0; i < count; ++i) {
        const double prev = sum;
        sum += samples[i].code - mean;
        if (i < SMOOTH) continue;
        sum -= samples[i-SMOOTH].code - mean;
        if (prev < -SMOOTH * 2.0) armed = true;
        if (!armed || prev > 0 || sum <= 0) continue;
        const double t0 = samples[i-SMOOTH/2-1].at_us, t1 = samples[i-SMOOTH/2].at_us;
        last = t0 - prev * (t1 - t0) / (sum - prev);
        if (!crossings) first = last;
        ++crossings;
        armed = false;
    }
    if (crossings < 8 || last <= first) return false;
    const double hz = 1e6 * (crossings - 1) / (last - first);
    return measure_wave(samples, count, false, hz, out);
}

/* Quadrature lock-in at the measured mains frequency. J5 includes bias
 * ripple, so its own midpoint crossings need not mark mains cycles.
 * Use actual sample times and trapezoidal weights. Two Hann windows let
 * us check that the fundamental persists through both halves of the scan.
 * The sine and cosine references share an origin across the two windows. */
bool pod_grid_measure(const pod_line_sample_t *s, size_t n, double hz,
                      pod_wave_signal_t *wave, double *fundamental_counts)
{
    if (!s || n < 128 || !wave || !fundamental_counts) return false;
    *wave = (pod_wave_signal_t){0};
    *fundamental_counts = 0;
    if (!rate_ok(s, n)) return false;
    double sum = 0, squares = 0;
    for (size_t i = 0; i < n; ++i) {
        if (s[i].code < 8 || s[i].code > 4087) return false;
        if (!i) continue;
        if (!interval_ok(s, i)) return false;
        const uint32_t dt = s[i].at_us - s[i-1].at_us;
        const double a = s[i-1].code - 2048.0, b = s[i].code - 2048.0;
        sum += 0.5 * dt * (a + b);
        squares += 0.5 * dt * (a*a + b*b);
    }
    const double duration = s[n-1].at_us - s[0].at_us;
    const double mean = sum / duration;
    wave->mean_counts = 2048.0 + mean;
    wave->rms_counts = sqrt(fmax(0, squares / duration - mean * mean));

    // With no external reference, retain bench calibration on a clean
    // 50/60 Hz source. Never assume a frequency or reuse an older frame.
    if (hz == 0) {
        pod_wave_signal_t bench;
        if (!pod_wave_measure(s, n, false, &bench)) return false;
        if (!bench.cycles) return true; // quiet input
        hz = bench.frequency_hz;
    }
    if (!(hz >= 45 && hz <= 66)) return false;
    const unsigned half_cycles = (unsigned)(duration * hz / 2e6);
    if (half_cycles < 4) return false;
    wave->frequency_hz = hz;
    wave->cycles = 2 * half_cycles;
    const double start = (duration - wave->cycles * 1e6 / hz) * 0.5;
    const float tau = 6.28318530718f;
    double in[2] = {0}, quad[2] = {0}, weight[2] = {0};
    for (size_t i = 1; i + 1 < n; ++i) {
        const double cycles = ((s[i].at_us - s[0].at_us) - start) * hz * 1e-6;
        if (cycles <= 0 || cycles >= wave->cycles) continue;
        const unsigned k = cycles >= half_cycles;
        const float phase = tau * (float)cycles;
        const double w = (1.0 - cosf(phase / half_cycles)) * (s[i+1].at_us - s[i-1].at_us);
        const double v = (s[i].code - wave->mean_counts) * w;
        in[k] += v * cosf(phase);
        quad[k] += v * sinf(phase);
        weight[k] += w;
    }
    for (unsigned k = 0; k < 2; ++k) {
        if (weight[k] <= 0) return false;
        in[k] *= sqrt(2.0) / weight[k];
        quad[k] *= sqrt(2.0) / weight[k];
    }
    const double rms = 0.5 * hypot(in[0] + in[1], quad[0] + quad[1]);
    // Allow a small absolute noise floor for zero drive and sampling jitter.
    if (hypot(in[0] - in[1], quad[0] - quad[1]) > 6.0 + 0.10 * rms) return false;
    *fundamental_counts = rms;
    return true;
}
