#include <errno.h>
#include <float.h>

#include "mdp/mdp_dsp.h"

int mdp_dsp_dc_tracker_init(struct mdp_dsp_dc_tracker *tracker, float alpha)
{
    if (tracker == NULL || alpha <= 0.0f || alpha > 1.0f ||
        alpha != alpha || alpha > FLT_MAX) {
        return -EINVAL;
    }

    tracker->alpha = alpha;
    tracker->estimate = 0.0f;
    tracker->initialized = false;
    return 0;
}

void mdp_dsp_dc_tracker_reset(struct mdp_dsp_dc_tracker *tracker)
{
    if (tracker == NULL) {
        return;
    }
    tracker->estimate = 0.0f;
    tracker->initialized = false;
}

int mdp_dsp_dc_tracker_process(struct mdp_dsp_dc_tracker *tracker,
                               float input,
                               float *dc,
                               float *ac)
{
    if (tracker == NULL || dc == NULL || ac == NULL ||
        (!tracker->initialized && (tracker->alpha <= 0.0f || tracker->alpha > 1.0f))) {
        return -EINVAL;
    }
    if (input != input || input > FLT_MAX || input < -FLT_MAX) {
        return -ERANGE;
    }

    if (!tracker->initialized) {
        tracker->estimate = input;
        tracker->initialized = true;
    } else {
        tracker->estimate += tracker->alpha * (input - tracker->estimate);
    }

    *dc = tracker->estimate;
    *ac = input - tracker->estimate;
    return 0;
}
