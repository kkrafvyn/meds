#include <errno.h>
#include <float.h>
#include <string.h>

#include "mdp/mdp_dsp.h"

int mdp_dsp_peak_detector_init(struct mdp_dsp_peak_detector *detector,
                               float minimum_peak,
                               uint64_t minimum_interval_us)
{
    if (detector == NULL || minimum_peak < 0.0f || minimum_peak != minimum_peak ||
        minimum_peak > FLT_MAX || minimum_interval_us == 0U) {
        return -EINVAL;
    }

    memset(detector, 0, sizeof(*detector));
    detector->minimum_peak = minimum_peak;
    detector->minimum_interval_us = minimum_interval_us;
    return 0;
}

void mdp_dsp_peak_detector_reset(struct mdp_dsp_peak_detector *detector)
{
    float minimum_peak;
    uint64_t minimum_interval_us;

    if (detector == NULL) {
        return;
    }

    minimum_peak = detector->minimum_peak;
    minimum_interval_us = detector->minimum_interval_us;
    memset(detector, 0, sizeof(*detector));
    detector->minimum_peak = minimum_peak;
    detector->minimum_interval_us = minimum_interval_us;
}

int mdp_dsp_peak_detector_process(struct mdp_dsp_peak_detector *detector,
                                  float sample,
                                  uint64_t timestamp_us,
                                  struct mdp_dsp_peak_event *event)
{
    if (detector == NULL || event == NULL) {
        return -EINVAL;
    }
    if (sample != sample || sample > FLT_MAX || sample < -FLT_MAX) {
        return -ERANGE;
    }

    memset(event, 0, sizeof(*event));

    if (!detector->initialized) {
        detector->initialized = true;
        detector->previous_sample = sample;
        detector->candidate_peak = sample;
        detector->previous_timestamp_us = timestamp_us;
        detector->candidate_timestamp_us = timestamp_us;
        return 0;
    }

    if (timestamp_us <= detector->previous_timestamp_us) {
        return -ERANGE;
    }

    if (sample > detector->previous_sample) {
        if (!detector->rising || sample > detector->candidate_peak) {
            detector->candidate_peak = sample;
            detector->candidate_timestamp_us = timestamp_us;
        }
        detector->rising = true;
    } else if (sample < detector->previous_sample && detector->rising) {
        uint64_t peak_time = detector->candidate_timestamp_us;
        bool outside_refractory = !detector->has_last_peak ||
            (peak_time > detector->last_peak_timestamp_us &&
             (peak_time - detector->last_peak_timestamp_us) >= detector->minimum_interval_us);

        if (detector->candidate_peak >= detector->minimum_peak && outside_refractory) {
            event->detected = true;
            event->amplitude = detector->candidate_peak;
            event->timestamp_us = peak_time;
            detector->last_peak_timestamp_us = peak_time;
            detector->has_last_peak = true;
        }
        detector->rising = false;
    }

    detector->previous_sample = sample;
    detector->previous_timestamp_us = timestamp_us;
    return 0;
}
