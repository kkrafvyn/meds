#ifndef MDP_WAVEFORM_VIEW_H_
#define MDP_WAVEFORM_VIEW_H_

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "mdp/mdp_sensor.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_WAVEFORM_VIEW_POINTS
#define CONFIG_MDP_WAVEFORM_VIEW_POINTS 256
#endif
#define MDP_WAVEFORM_VIEW_POINTS ((size_t)CONFIG_MDP_WAVEFORM_VIEW_POINTS)

enum mdp_waveform_channel {
    MDP_WAVEFORM_ECG_I = 0,
    MDP_WAVEFORM_ECG_II,
    MDP_WAVEFORM_ECG_III,
    MDP_WAVEFORM_PPG_RED,
    MDP_WAVEFORM_PPG_IR,
    MDP_WAVEFORM_PLETH,
    MDP_WAVEFORM_RESPIRATION,
    MDP_WAVEFORM_AUXILIARY,
    MDP_WAVEFORM_CHANNEL_COUNT
};

/* Explicit engineering conversion: engineering = (raw - raw_zero) *
 * gain_numerator / gain_denominator + engineering_offset. Calibration is
 * device/channel-specific and must come from a controlled calibration record. */
struct mdp_waveform_calibration {
    int32_t raw_zero;
    int32_t gain_numerator;
    int32_t gain_denominator;
    int32_t engineering_offset;
    enum mdp_unit engineering_unit;
    uint32_t calibration_revision;
    bool valid;
};

struct mdp_waveform_metadata {
    enum mdp_unit unit;
    enum mdp_quality quality;
    uint32_t sample_rate_hz;
    uint64_t first_sample_timestamp_us;
    uint32_t sequence;
    size_t sample_count;
    int32_t minimum;
    int32_t maximum;
    uint64_t last_sample_timestamp_us;
    uint32_t sample_period_us;
    uint32_t sequence_gap_count;
    bool history_wrapped;
    bool calibrated;
    enum mdp_unit engineering_unit;
    uint32_t calibration_revision;
};

/* This is a measurement visualization buffer only. It does not calculate
 * diagnoses, alarms, SpO2, arrhythmia or any other clinical interpretation.
 * `sequence` must increase once per submitted batch. Gaps are counted for
 * display diagnostics only; they are not an acquisition integrity monitor. */
int mdp_waveform_view_init(void);
int mdp_waveform_view_push(enum mdp_waveform_channel channel,
                           const int32_t *samples, size_t sample_count,
                           uint32_t sample_rate_hz, enum mdp_unit unit,
                           enum mdp_quality quality,
                           uint64_t first_sample_timestamp_us,
                           uint32_t sequence);
int mdp_waveform_view_snapshot(enum mdp_waveform_channel channel,
                               int32_t *samples, size_t capacity,
                               size_t *sample_count,
                               struct mdp_waveform_metadata *metadata);
int mdp_waveform_view_clear(enum mdp_waveform_channel channel);
int mdp_waveform_calibration_set(enum mdp_waveform_channel channel,
                                 const struct mdp_waveform_calibration *calibration);
int mdp_waveform_calibration_get(enum mdp_waveform_channel channel,
                                 struct mdp_waveform_calibration *calibration);
/* Render only with a valid explicit calibration. min/max are engineering
 * units in the calibration's integer representation, never auto-normalized. */
int mdp_waveform_view_render_calibrated_rgb565(
    enum mdp_waveform_channel channel, uint16_t *canvas, uint16_t width,
    uint16_t height, uint16_t pitch_pixels, size_t canvas_bytes,
    int32_t engineering_min, int32_t engineering_max,
    uint16_t background, uint16_t grid, uint16_t trace);

/* Render a trace into an RGB565 caller-owned canvas. min/max define the
 * engineering display range; callers must provide a validated range. */
int mdp_waveform_view_render_rgb565(enum mdp_waveform_channel channel,
                                    uint16_t *canvas, uint16_t width,
                                    uint16_t height, uint16_t pitch_pixels,
                                    size_t canvas_bytes, int32_t min_value,
                                    int32_t max_value, uint16_t background,
                                    uint16_t grid, uint16_t trace);

#ifdef __cplusplus
}
#endif

#endif /* MDP_WAVEFORM_VIEW_H_ */
