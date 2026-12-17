#include <errno.h>
#include <math.h>
#include <stddef.h>

#include "mdp/mdp_measurement.h"

int mdp_measurement_validate(const struct mdp_measurement *measurement)
{
    if (measurement == NULL) {
        return -EINVAL;
    }

    if (measurement->parameter <= MDP_PARAM_UNKNOWN || measurement->parameter > MDP_PARAM_AMBIENT_PRESSURE ||
        measurement->quality == MDP_QUALITY_UNKNOWN ||
        measurement->quality == MDP_QUALITY_INVALID ||
        measurement->quality > MDP_QUALITY_SIMULATED || measurement->unit == NULL || measurement->unit[0] == '\0' ||
        measurement->source == NULL ||
        !isfinite(measurement->value)) {
        return -EINVAL;
    }

    return 0;
}
