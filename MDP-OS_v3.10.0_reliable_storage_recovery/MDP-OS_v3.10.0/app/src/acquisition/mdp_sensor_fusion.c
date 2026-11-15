#include <errno.h>
#include <string.h>

#include "mdp/mdp_sensor_fusion.h"

int mdp_sensor_fusion_reset(void)
{
    return 0;
}

int mdp_sensor_fusion_run(const struct mdp_fusion_input *in, struct mdp_fusion_result *out)
{
    float sum = 0.0f;
    size_t used = 0U;
    enum mdp_parameter param = MDP_PARAM_UNKNOWN;
    const char *unit = NULL;
    const char *source = "fusion";

    if (in == NULL || out == NULL) {
        return -EINVAL;
    }
    memset(out, 0, sizeof(*out));
    if (in->measurements == NULL || in->count == 0U) {
        return -ENODATA;
    }

    for (size_t i = 0U; i < in->count; ++i) {
        const struct mdp_measurement *m = &in->measurements[i];
        if (mdp_measurement_validate(m) != 0 || m->quality < MDP_QUALITY_ACCEPTABLE) {
            continue;
        }
        if (param == MDP_PARAM_UNKNOWN) {
            param = m->parameter;
            unit = m->unit;
        } else if (m->parameter != param) {
            continue; /* same-parameter average only in this scaffold */
        }
        sum += m->value;
        used++;
    }
    if (used == 0U) {
        return -EBADMSG;
    }

    out->fused.parameter = param;
    out->fused.quality = MDP_QUALITY_ACCEPTABLE;
    out->fused.value = sum / (float)used;
    out->fused.unit = unit;
    out->fused.source = source;
    out->fused.timestamp_uptime_ms = in->measurements[0].timestamp_uptime_ms;
    out->fused.sequence = in->measurements[0].sequence;
    out->confidence = (float)used / (float)in->count;
    out->valid = true;
    return 0;
}
