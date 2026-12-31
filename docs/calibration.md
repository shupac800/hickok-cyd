# Calibration and interpretation

## Independent per-channel references and conditional effective transconductance

**Scope:** Modified Rev A prototype and Rev B engineering firmware.<br>
**Prerequisite:** Complete the applicable electrical qualification before applying any stimulus.

## Executive summary

Calibrate against the voltage or current measured by an independent reference instrument at the same terminals, not against a sticking analog pointer or a nominal dial value. The recorded prototype procedure uses a Fluke reference meter and calibrates channels separately. Calibration establishes scale and offset under its test conditions; it cannot establish isolation, current routing, peak coverage or universal agreement with the Hickok bridge.

## 1. Safe calibration arrangement

Disconnect the tester and all hazardous sources, verify discharge, and identify every return and isolation boundary before attaching a floating, current-limited reference source. Use the actual board/profile/harness drawing. Do not carry over Rev B current coefficients to Rev A. A qualified isolated low-voltage fixture can establish electrical scaling; it cannot validate high-voltage/common-mode behavior. Do not attach PC USB to a tester-connected system, and do not assume a Variac provides isolation.

Record board identity, fitted shunt, input component values, meter model/calibration status, stimulus, reference uncertainty, date, temperature and independent check points. Store those records privately without network credentials. The screen's asterisk indicates a saved fit, not an accuracy or safety certificate.

## 2. Capture and verify coefficients

1. On the isolated bench, connect the reference across the selected input's proper differential terminals. Bias uses its specified Pod return; other channels need their own correct pair. Keep host ground separate from Pod and shunt high-side grounds.
2. Open Calibration, select the channel and enter the actual reference reading. Keep the source stable through SAVE POINT; three complete steady acquisitions are required. Diagnostic rejection reasons, raw-code limits and sample counts remain visible when saving fails.
3. DC channels need separated references for gain and offset. AC channels require a steady sine and sufficient amplitude to establish gain. The fitter requires at least 16 ADC codes of usable span, with rail headroom. Do not force a fit from nearly identical points.
4. Verify independent intermediate and near-endpoint points, both polarities where applicable, and realistic waveform/common-mode conditions. Repeat after changing hardware, shunt, Pod or calibration source. Record residuals rather than adjusting the pointer to agree.

| Channel | Bench reference approach | Additional verification |
| --- | --- | --- |
| Bias high and low | Independent DC points, each gain calibrated separately | Signed grid-to-cathode behavior, AC superimposed, transitions and loading |
| Filament high (Rev A) / both ranges (Rev B) | Floating isolated 50/60 Hz sine, practical level around 5–6.3 V RMS where within range | Low taps, distortion, range switching, disconnected/unpowered loading |
| Grid | Clean line-frequency sine near 1 V RMS, within actual channel span | Pulsating bias, loaded amplitude, fundamental phase and gain |
| Plate / screen | Independent DC points within safe fixture span | Real pulsating high-voltage transfer and common-mode limits |
| Plate current | True zero and a second current point, plus independent checks and reversed polarity | Mean and instantaneous crest, shunt burden, output polarity, high-side routing |
| Line Adj | Two stable qualified AC setpoints measured at the same adjusted-primary pair | Sensor ratio, burden, clipping, loaded operating point and independent mid-point |

Rev A current calibration uses a semantic 2 ohm source record, independent of old FIL_LO voltage data. The input accepts references within +/-110 mA, with a nominal instantaneous linear span of +/-125 mA. Rev B's 0.5 ohm current profile accepts references within +/-410 mA and has a nominal instantaneous span of +/-500 mA. These are firmware/design limits, not permission to generate those currents in an unqualified assembly. Calibration cannot legalize clipped crests or peaks missed between samples.

For Line Adj in LINE AC mode, use actual primary RMS voltage, not transformer-secondary volts; the interface accepts the existing profile's guarded reference range. Existing Rev A guidance uses 115 and 125 VAC and an independent check near 120 VAC. These are example references, not an established loaded operating setpoint for every tester. Guard and qualify the entire line-voltage fixture before use. Bench DC mode is a separate calibration path for low-voltage input checks. Internal `LINE_AUX` storage identifiers stay unchanged.

## 3. Effective Gm and synchronized acquisition

The current and grid waveforms are sampled in the same nominal 200 ms window, 400 timestamped samples each at about 2 kSPS per input. Their conversion slots are staggered; the estimator fits at each signal's actual sample times over common complete line cycles. Environmental bias/plate/screen observations follow in a separate group and are not simultaneous with that waveform window.

The estimator fits the fundamental and selected harmonics to separate alternating response from DC and rectifier ripple. If the calibrated grid fundamental coefficients are $g_s,g_c$ in volts and current coefficients are $i_s,i_c$ in mA, then:

$$
G_{\mathrm{eff}}=1000\frac{i_s g_s+i_c g_c}{g_s^2+g_c^2}\quad[\mu\mathrm{S}],
\qquad
G_{\mathrm{quad}}=1000\frac{i_c g_s-i_s g_c}{g_s^2+g_c^2}\quad[\mu\mathrm{S}].
$$

The factor 1000 converts mA/V to microsiemens (numerically micromhos). It is not a fitted stock-meter factor. Mean current is a separate calibrated cycle-mean quantity. Average current divided by grid RMS cannot recover the alternating response and is not this estimator.

P4 must be active and settled, current and grid calibrated and valid, excitation adequate, sample timing complete and optical epoch uninterrupted. Function F has no intended Gm excitation, but absence of drive does not identify the selector. Suppression, OVERLOAD and UNSTABLE are meaningful states. A held result is explicitly distinct from a live measurement. The function selector and electrical contact closure are not sensed.

## 4. Compare without forcing agreement

Use the same warmed tube/section, loaded line setting, bias, filament, plate/screen conditions and independently noted function range. Record the stock pointer, measured grid amplitude, mean current, G_eff, quadrature, residuals and capture state. Repeat identical P4 captures, then alternate tube order or repeat on another day to expose drift. Preserve disagreement before investigating rectifier balance, shunt routing, loaded excitation and analog phase.

The prototype observations in the README involve only one 6L6GC and one 12AU7 section. A loaded grid amplitude below the bridge's nominal assumed excitation can produce different numeric results without either instrument being arbitrarily rescaled. An unequal rectifier background can also contain a fundamental indistinguishable from tube response. Harmonic fitting cannot solve that ambiguity. Analog filter phase, calibration error, aliasing, tube nonlinearity and screen-current interaction require physical characterization. No automatic bridge correction, datasheet equivalence or universal accuracy claim is established.
