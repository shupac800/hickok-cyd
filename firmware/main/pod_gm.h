#pragma once
#include "pod_line.h"

/* Signed, grid-correlated effective response, NOT a factory-meter conversion.
 * Input units are ADC codes with independently calibrated V/code and mA/code.
 * Both arrays must share the same time origin (individual timestamps retained). */
typedef struct {
    double grid_v_per_code, current_ma_per_code, current_zero_code, current_offset_ma;
    double current_nominal_ma_per_code; /* physical amplifier span before software calibration */
    unsigned rail_low, rail_high;
    double max_grid_peak_v, max_current_peak_ma;
} pod_gm_scale_t;
typedef struct {
    bool valid;
    bool no_response; /* numeric fit retained; not a qualified capture */
    const char *reason;
    double us, quadrature_us, grid_rms_v, ip_mean_ma, current_residual_ma;
    double grid_ripple_rms_v, grid_other_rms_v; /* even harmonics; odd plus unexplained */
    double hz, duration_us;
    double current_fundamental_ma, response_floor_ma; /* peak amplitude and diagnostic floor */
    unsigned cycles, samples;
} pod_gm_result_t;
pod_gm_result_t pod_gm_measure(const pod_line_sample_t *grid, size_t ng,
                             const pod_line_sample_t *current, size_t ni,
                             double hz, const pod_gm_scale_t *scale);
