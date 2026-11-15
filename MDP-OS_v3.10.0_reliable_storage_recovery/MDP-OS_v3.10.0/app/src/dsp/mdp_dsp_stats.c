#include <errno.h>
#include <float.h>

#include "mdp/mdp_dsp.h"

int mdp_dsp_window_stats_compute(const int32_t *samples,
                                 size_t count,
                                 struct mdp_dsp_window_stats *stats)
{
    double sum = 0.0;

    if (samples == NULL || stats == NULL || count == 0U) {
        return -EINVAL;
    }

    stats->minimum = samples[0];
    stats->maximum = samples[0];
    for (size_t i = 0U; i < count; ++i) {
        if (samples[i] < stats->minimum) {
            stats->minimum = samples[i];
        }
        if (samples[i] > stats->maximum) {
            stats->maximum = samples[i];
        }
        sum += (double)samples[i];
    }

    stats->mean = sum / (double)count;
    stats->count = count;
    return (stats->mean <= DBL_MAX && stats->mean >= -DBL_MAX) ? 0 : -ERANGE;
}
