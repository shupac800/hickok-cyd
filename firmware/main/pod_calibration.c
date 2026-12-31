/* Saved calibration uses the Pod's nominal volts and reference voltage. */
#include "pod_calibration.h"

#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "nvs.h"
#include "nvs_flash.h"

#define CAL_MAGIC 0x504F4443u
#define CAL_VERSION 1u
#define HISTORY_VERSION 1u
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
#ifdef POD_REV_B
#define CAL_NAMESPACE "pod_cal_revb_l0"
#elif defined(POD_INTEGRATED)
#define CAL_NAMESPACE "pod_cal_revb_l0"
#else
#define CAL_NAMESPACE "pod_cal_revb_l0"
#endif
#else
#define CAL_NAMESPACE "pod_cal"
#endif

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t valid;
    pod_cal_coefficients_t channel[POD_CHANNEL_COUNT];
} calibration_blob_t;

typedef struct {
    uint32_t version;
    uint32_t count;
    pod_cal_coefficients_t coefficients;
    pod_cal_point_t points[POD_CAL_MAX_POINTS];
} calibration_history_t;

static calibration_history_t history[POD_LINE_CAL_CHANNEL + 1];
static atomic_bool line_enabled = true;
#ifdef POD_A_CURRENT
/* This semantic record cannot be mistaken for legacy J4 volts/FIL_LO.
 * The integer topology signature must match before any mA fit is accepted. */
typedef struct {
    uint32_t magic, source_version, shunt_milliohm, amp_gain_milli, pod_gain_num, pod_gain_den;
    calibration_history_t history;
} current_a_record_t;
static bool current_a_source(const current_a_record_t *r)
{
    return r->magic == 0x41324950u && r->source_version == 1 && r->shunt_milliohm == 2000 &&
           r->amp_gain_milli == 8200 && r->pod_gain_num == 2 && r->pod_gain_den == 3;
}
#endif

static bool valid_coefficients(unsigned channel, pod_cal_coefficients_t cal)
{
    if (channel == POD_LINE_CAL_CHANNEL) {
        return isfinite(cal.gain) && cal.gain >= 0.8 && cal.gain <= 1.2 &&
               isfinite(cal.offset_v) && fabs(cal.offset_v) <= 25.0;
    }
#ifdef POD_CURRENT_CHANNEL
    if (channel == POD_CURRENT_CHANNEL)
        return isfinite(cal.gain) && fabs(cal.gain - 1.0) <= 0.05 && fabs(cal.offset_v) <= POD_CURRENT_OFFSET_MAX_MA;
#endif
    return isfinite(cal.gain) && cal.gain >= 0.25 && cal.gain <= 4.0 &&
           isfinite(cal.offset_v) &&
           (pod_channels[channel].ac ? cal.offset_v == 0.0 :
            fabs(cal.offset_v) <= 0.3 * pod_channels[channel].gain);
}

static const char *storage_namespace(const char *key)
{
#ifdef POD_A_CURRENT
    if (!strcmp(key, "ip2_v1")) return POD_CURRENT_CAL_NAMESPACE;
#endif
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
    if (!strcmp(key, "touch") || !strcmp(key, "saver") || !strcmp(key, "flip_disp") ||
        !strcmp(key, "light_theme")) return "pod_cal";
#else
    (void)key;
#endif
    return CAL_NAMESPACE;
}

static esp_err_t load_blob(const char *key, void *data, size_t size)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(storage_namespace(key), NVS_READONLY, &handle);
    if (err != ESP_OK) return err;
    size_t length = size;
    err = nvs_get_blob(handle, key, data, &length);
    nvs_close(handle);
    return err == ESP_OK && length != size ? ESP_ERR_INVALID_SIZE : err;
}

static esp_err_t save_blob(const char *key, const void *data, size_t size)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(storage_namespace(key), NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    err = nvs_set_blob(handle, key, data, size);
    if (err == ESP_OK) err = nvs_commit(handle);
    nvs_close(handle);
    return err;
}

static void history_key(char key[16], unsigned channel)
{
    snprintf(key, 16, "points_%u", channel);
}

static bool valid_point(unsigned channel, pod_cal_point_t point)
{
    if (!isfinite(point.nominal_v) || !isfinite(point.reference_v)) return false;
    if (channel == POD_LINE_CAL_CHANNEL) {
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
        return point.nominal_v > 0.0 && point.reference_v >= 80.0 && point.reference_v <= 130.0;
#else
        return point.nominal_v > 0.0 && point.reference_v >= 110.0 && point.reference_v <= 130.0;
#endif
    }
#ifdef POD_CURRENT_CHANNEL
    if (channel == POD_CURRENT_CHANNEL)
        return fabs(point.reference_v) <= POD_CURRENT_CAL_MAX_MA && fabs(point.nominal_v) <= POD_CURRENT_CAL_NOMINAL_MAX_MA;
#endif
    const pod_channel_t *cell = &pod_channels[channel];
    const double min_signal = 16.0 * POD_VOLTS_PER_CODE * cell->gain;
    return !cell->ac || (point.nominal_v >= min_signal && point.reference_v > 0.0);
}

static const char *point_rejection(unsigned channel, pod_cal_point_t p)
{
    if (!isfinite(p.nominal_v) || !isfinite(p.reference_v)) return "NONFINITE POINT";
    if (channel == POD_LINE_CAL_CHANNEL) {
        if (p.nominal_v <= 0) return "LINE NOMINAL <=0";
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
        return "LINE REF 80..130 V";
#else
        return "LINE REF 110..130 V";
#endif
    }
#ifdef POD_CURRENT_CHANNEL
    if (channel == POD_CURRENT_CHANNEL)
        return fabs(p.reference_v) > POD_CURRENT_CAL_MAX_MA ? "IP REFERENCE LIMIT" : "IP NOMINAL LIMIT";
#endif
    return p.reference_v <= 0 ? "AC REF MUST BE >0" : "AC SIGNAL <16 CODES";
}

static const char *coefficient_rejection(unsigned channel, pod_cal_coefficients_t fit)
{
    if (!isfinite(fit.gain) || !isfinite(fit.offset_v)) return "NONFINITE FIT";
    if (channel == POD_LINE_CAL_CHANNEL)
        return fit.gain < .8 || fit.gain > 1.2 ? "LINE FIT GAIN .8..1.2" : "LINE FIT OFFSET >25V";
#ifdef POD_CURRENT_CHANNEL
    if (channel == POD_CURRENT_CHANNEL)
        return fabs(fit.gain-1) > .05 ? "IP FIT GAIN +/-5%" : "IP FIT OFFSET LIMIT";
#endif
    if (fit.gain < .25 || fit.gain > 4) return "FIT GAIN 0.25..4";
    return pod_channels[channel].ac ? "AC FIT OFFSET NONZERO" : "FIT OFFSET LIMIT";
}

static bool fit_history(unsigned channel, calibration_history_t *record, const char **detail)
{
    const bool line_ac = channel == POD_LINE_CAL_CHANNEL;
    const bool rms_only = !line_ac && pod_channels[channel].ac;
    if (record->count < (rms_only ? 1u : 2u)) { *detail = "NEED SECOND POINT"; return false; }

    double x_sum = 0.0, y_sum = 0.0;
    double x_low = INFINITY, x_high = -INFINITY, y_low = INFINITY, y_high = -INFINITY;
    for (unsigned i = 0; i < record->count; ++i) {
        const pod_cal_point_t p = record->points[i];
        x_sum += p.nominal_v;
        y_sum += p.reference_v;
        x_low = fmin(x_low, p.nominal_v);
        x_high = fmax(x_high, p.nominal_v);
        y_low = fmin(y_low, p.reference_v);
        y_high = fmax(y_high, p.reference_v);
    }
    if (line_ac) {
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
        if (x_high - x_low < 4.0) { *detail = "LINE NOM SPAN <4 V"; return false; }
        if (y_high - y_low < 5.0) { *detail = "LINE REF SPAN <5 V"; return false; }
#else
        if (x_high - x_low < 4.0) { *detail = "LINE NOM SPAN <4 V"; return false; }
        if (y_high - y_low < 5.0) { *detail = "LINE REF SPAN <5 V"; return false; }
        if (y_low > 120.0 || y_high < 120.0) { *detail = "LINE MUST BRACKET 120"; return false; }
#endif
    } else if (!rms_only && x_high - x_low < 16.0 * POD_VOLTS_PER_CODE * pod_channels[channel].gain) {
        *detail = "DC SPAN <16 CODES"; return false;
    }

    /* Fit DC and line primary with an intercept. For AC RMS, keep zero fixed. */
    const double x_origin = rms_only ? 0.0 : x_sum / record->count;
    const double y_origin = rms_only ? 0.0 : y_sum / record->count;
    double xx = 0.0, xy = 0.0;
    for (unsigned i = 0; i < record->count; ++i) {
        const double x = record->points[i].nominal_v - x_origin;
        xx += x * x;
        xy += x * (record->points[i].reference_v - y_origin);
    }
    if (xx <= 0.0) { *detail = "ZERO FIT SPAN"; return false; }
    const double gain = xy / xx;
    const pod_cal_coefficients_t fit = {gain, y_origin - gain * x_origin};
    if (!valid_coefficients(channel, fit)) {
        *detail = coefficient_rejection(channel, fit);
        printf("Pod calibration fit held: channel=%u gain=%.8g offset=%+.8g | %s\n",
               channel, fit.gain, fit.offset_v, *detail);
        return false;
    }
    record->coefficients = fit;
    *detail = "FIT UPDATED";
    return true;
}

static bool calibration_enabled(unsigned channel)
{
    return channel == POD_LINE_CAL_CHANNEL || pod_channel_enabled(channel);
}

esp_err_t pod_cal_init(void)
{
    /* An NVS error must leave unrelated settings on the device intact. */
    esp_err_t err = nvs_flash_init();
    if (err != ESP_OK) return err;
    memset(history, 0, sizeof(history));
    uint8_t mode;
    if (load_blob("line_mode", &mode, sizeof(mode)) == ESP_OK && mode <= 1) {
        atomic_store(&line_enabled, mode != 0);
    }
    pod_cal_coefficients_t line;
    if (load_blob("line_v1", &line, sizeof(line)) == ESP_OK &&
        valid_coefficients(POD_LINE_CAL_CHANNEL, line)) {
        history[POD_LINE_CAL_CHANNEL].coefficients = line;
    }
    calibration_blob_t loaded;
    err = load_blob("voltage", &loaded, sizeof(loaded));
    if (err == ESP_OK) {
        if (loaded.magic == CAL_MAGIC && loaded.version == CAL_VERSION) {
            for (unsigned ch = 0; ch < POD_CHANNEL_COUNT; ++ch) {
#ifdef POD_A_CURRENT
                if (ch == POD_CURRENT_CHANNEL) continue; /* never migrate old J4 coefficients */
#endif
                if (!pod_channel_enabled(ch)) continue;
                if ((loaded.valid & (1u << ch)) && valid_coefficients(ch, loaded.channel[ch])) {
                    history[ch].coefficients = loaded.channel[ch];
                }
            }
        } else {
            err = ESP_ERR_INVALID_VERSION;
        }
    }
    /* A stored empty history is a deliberate clear and supersedes legacy data. */
    for (unsigned ch = 0; ch <= POD_LINE_CAL_CHANNEL; ++ch) {
        if (!calibration_enabled(ch)) continue;
        char key[16];
        calibration_history_t record;
        history_key(key, ch);
        esp_err_t read_err;
#ifdef POD_A_CURRENT
        if (ch == POD_CURRENT_CHANNEL) {
            current_a_record_t current;
            read_err = load_blob("ip2_v1", &current, sizeof(current));
            if (read_err != ESP_OK || !current_a_source(&current)) continue;
            record = current.history;
        } else
#endif
        read_err = load_blob(key, &record, sizeof(record));
        if (read_err != ESP_OK || record.version != HISTORY_VERSION || record.count > POD_CAL_MAX_POINTS) continue;
        if (record.count) {
            unsigned valid = 0;
            for (; valid < record.count && valid_point(ch, record.points[valid]); ++valid) {}
            const pod_cal_coefficients_t fit = record.coefficients;
            const bool no_fit = fit.gain == 0.0 && fit.offset_v == 0.0;
            if (valid != record.count || (!no_fit && !valid_coefficients(ch, fit))) continue;
        } else {
            record.coefficients = (pod_cal_coefficients_t){0};
        }
        history[ch] = record;
    }
    return err == ESP_ERR_NVS_NOT_FOUND ? ESP_OK : err;
}

bool pod_cal_valid(unsigned channel)
{
    return channel <= POD_LINE_CAL_CHANNEL && history[channel].coefficients.gain > 0;
}

double pod_cal_apply(unsigned channel, double nominal_v)
{
    if (!pod_cal_valid(channel)) return nominal_v;
    const pod_cal_coefficients_t cal = history[channel].coefficients;
    return nominal_v * cal.gain + cal.offset_v;
}

unsigned pod_cal_point_count(unsigned channel)
{
    return channel <= POD_LINE_CAL_CHANNEL ? history[channel].count : 0;
}

static esp_err_t save_history(unsigned channel, const calibration_history_t *candidate)
{
    char key[16];
    history_key(key, channel);
    esp_err_t err;
#ifdef POD_A_CURRENT
    if (channel == POD_CURRENT_CHANNEL) {
        const current_a_record_t current = {0x41324950u, 1, 2000, 8200, 2, 3, *candidate};
        err = save_blob("ip2_v1", &current, sizeof(current));
    } else
#endif
    err = save_blob(key, candidate, sizeof(*candidate));
    if (err == ESP_OK) history[channel] = *candidate;
    return err;
}

esp_err_t pod_cal_add_point(unsigned channel, pod_cal_point_t point, bool *fit_updated)
{
    return pod_cal_add_point_diagnostic(channel, point, fit_updated, NULL);
}

esp_err_t pod_cal_add_point_diagnostic(unsigned channel, pod_cal_point_t point,
                                     bool *fit_updated, const char **detail)
{
    const char *reason = NULL;
    if (detail) *detail = NULL;
    if (!calibration_enabled(channel) || !fit_updated || !valid_point(channel, point)) {
        if (detail) *detail = !calibration_enabled(channel) ? "CHANNEL DISABLED" :
                              !fit_updated ? "INVALID FIT ARGUMENT" : point_rejection(channel, point);
        return ESP_ERR_INVALID_ARG;
    }
    calibration_history_t candidate = history[channel];
    candidate.version = HISTORY_VERSION;
    if (candidate.count == POD_CAL_MAX_POINTS) {
        --candidate.count;
        memmove(candidate.points, candidate.points + 1, candidate.count * sizeof(point));
    }
    candidate.points[candidate.count++] = point;
    const bool updated = fit_history(channel, &candidate, &reason);
    const esp_err_t err = save_history(channel, &candidate);
    if (err == ESP_OK) *fit_updated = updated;
    if (detail) *detail = err == ESP_OK ? reason : "STORAGE WRITE FAILED";
    return err;
}

esp_err_t pod_cal_clear(unsigned channel)
{
    if (!calibration_enabled(channel)) return ESP_ERR_INVALID_ARG;
    const calibration_history_t cleared = {.version = HISTORY_VERSION};
    return save_history(channel, &cleared);
}

esp_err_t pod_cal_load_touch(float transform[6])
{
    esp_err_t err = load_blob("touch", transform, sizeof(float) * 6);
    if (err != ESP_OK) return err;
    for (unsigned i = 0; i < 6; ++i) {
        if (!isfinite(transform[i]) || fabsf(transform[i]) > 2000.0f) return ESP_ERR_INVALID_STATE;
    }
    return fabsf(transform[0] * transform[4] - transform[1] * transform[3]) > 0.0001f ?
           ESP_OK : ESP_ERR_INVALID_STATE;
}

esp_err_t pod_cal_save_touch(const float transform[6])
{
    return save_blob("touch", transform, sizeof(float) * 6);
}

esp_err_t pod_cal_load_light_theme(bool *enabled)
{
    uint8_t value;
    const esp_err_t err = load_blob("light_theme", &value, sizeof(value));
    if (err != ESP_OK) return err;
    if (value > 1) return ESP_ERR_INVALID_STATE;
    *enabled = value != 0;
    return ESP_OK;
}

esp_err_t pod_cal_save_light_theme(bool enabled)
{
    const uint8_t value = enabled;
    return save_blob("light_theme", &value, sizeof(value));
}

esp_err_t pod_cal_load_saver(uint8_t *choice)
{
    return load_blob("saver", choice, sizeof(*choice));
}

esp_err_t pod_cal_save_saver(uint8_t choice)
{
    return save_blob("saver", &choice, sizeof(choice));
}

esp_err_t pod_cal_load_flip(bool *flipped)
{
    uint8_t value;
    const esp_err_t err = load_blob("flip_disp", &value, sizeof(value));
    if (err != ESP_OK) return err;
    if (value > 1) return ESP_ERR_INVALID_STATE;
    *flipped = value != 0;
    return ESP_OK;
}

esp_err_t pod_cal_save_flip(bool flipped)
{
    const uint8_t value = flipped;
    return save_blob("flip_disp", &value, sizeof(value));
}

bool pod_cal_line_enabled(void)
{
#if defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED)
    return true;  /* T1 and the burden are permanently connected. */
#else
    return atomic_load(&line_enabled);
#endif
}

esp_err_t pod_cal_set_line_enabled(bool enabled)
{
    const uint8_t mode = enabled;
    const esp_err_t err = save_blob("line_mode", &mode, sizeof(mode));
    if (err == ESP_OK) atomic_store(&line_enabled, enabled);
    return err;
}
