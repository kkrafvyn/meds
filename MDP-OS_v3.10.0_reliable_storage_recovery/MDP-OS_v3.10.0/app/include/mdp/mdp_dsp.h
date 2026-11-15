#ifndef MDP_DSP_H_
#define MDP_DSP_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Small, allocation-free DSP primitives shared by MDP product profiles.
 * These primitives are not, by themselves, validated medical algorithms.
 */
struct mdp_dsp_biquad_coefficients {
    float b0;
    float b1;
    float b2;
    float a1;
    float a2;
};

struct mdp_dsp_biquad {
    struct mdp_dsp_biquad_coefficients coefficients;
    float z1;
    float z2;
    bool initialized;
};

struct mdp_dsp_dc_tracker {
    float alpha;
    float estimate;
    bool initialized;
};

struct mdp_dsp_peak_detector {
    float minimum_peak;
    uint64_t minimum_interval_us;
    float previous_sample;
    float candidate_peak;
    uint64_t previous_timestamp_us;
    uint64_t candidate_timestamp_us;
    uint64_t last_peak_timestamp_us;
    bool initialized;
    bool rising;
    bool has_last_peak;
};

struct mdp_dsp_peak_event {
    bool detected;
    float amplitude;
    uint64_t timestamp_us;
};

struct mdp_dsp_window_stats {
    int32_t minimum;
    int32_t maximum;
    double mean;
    size_t count;
};

int mdp_dsp_biquad_init(struct mdp_dsp_biquad *filter,
                        const struct mdp_dsp_biquad_coefficients *coefficients);
void mdp_dsp_biquad_reset(struct mdp_dsp_biquad *filter);
float mdp_dsp_biquad_process(struct mdp_dsp_biquad *filter, float input);

int mdp_dsp_dc_tracker_init(struct mdp_dsp_dc_tracker *tracker, float alpha);
void mdp_dsp_dc_tracker_reset(struct mdp_dsp_dc_tracker *tracker);
int mdp_dsp_dc_tracker_process(struct mdp_dsp_dc_tracker *tracker,
                               float input,
                               float *dc,
                               float *ac);

int mdp_dsp_peak_detector_init(struct mdp_dsp_peak_detector *detector,
                               float minimum_peak,
                               uint64_t minimum_interval_us);
void mdp_dsp_peak_detector_reset(struct mdp_dsp_peak_detector *detector);
int mdp_dsp_peak_detector_process(struct mdp_dsp_peak_detector *detector,
                                  float sample,
                                  uint64_t timestamp_us,
                                  struct mdp_dsp_peak_event *event);

int mdp_dsp_window_stats_compute(const int32_t *samples,
                                 size_t count,
                                 struct mdp_dsp_window_stats *stats);

#ifdef __cplusplus
}
#endif

#endif /* MDP_DSP_H_ */
