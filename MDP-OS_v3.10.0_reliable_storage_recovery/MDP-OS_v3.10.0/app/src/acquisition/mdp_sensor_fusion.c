#include <errno.h>
#include <string.h>

#include "mdp/mdp_sensor_fusion.h"

int mdp_sensor_fusion_reset(void) { return 0; }

int mdp_sensor_fusion_run(const struct mdp_fusion_input *in,
                          struct mdp_fusion_result *out) {
  double sum = 0.0;
  size_t used = 0U;
  enum mdp_parameter param = MDP_PARAM_UNKNOWN;
  const char *unit = NULL;
  const char *source = "fusion";
  uint64_t timestamp = 0U;
  uint32_t sequence = 0U;
  uint64_t oldest = 0U;

  if (in == NULL || out == NULL) {
    return -EINVAL;
  }
  memset(out, 0, sizeof(*out));
  if (in->measurements == NULL || in->count == 0U) {
    return -ENODATA;
  }

  for (size_t i = 0U; i < in->count; ++i) {
    const struct mdp_measurement *m = &in->measurements[i];
    if (mdp_measurement_validate(m) != 0 ||
        (m->quality != MDP_QUALITY_ACCEPTABLE &&
         m->quality != MDP_QUALITY_VALID)) {
      continue;
    }
    if (param == MDP_PARAM_UNKNOWN) {
      param = m->parameter;
      unit = m->unit;
      timestamp = m->timestamp_uptime_ms;
      oldest = timestamp;
      sequence = m->sequence;
    } else if (m->parameter != param) {
      continue; /* same-parameter average only in this scaffold */
    }
    /* No implicit unit conversion or fusion across acquisition instants. */
    if (strcmp(m->unit, unit) != 0 || m->timestamp_uptime_ms == 0U)
      return -EINVAL;
    if (m->timestamp_uptime_ms < oldest)
      oldest = m->timestamp_uptime_ms;
    if (m->timestamp_uptime_ms > timestamp)
      timestamp = m->timestamp_uptime_ms;
    if (timestamp - oldest > in->max_skew_ms)
      return -EINVAL;
    sum += (double)m->value;
    used++;
  }
  if (used == 0U) {
    return -EBADMSG;
  }

  out->fused.parameter = param;
  out->fused.quality = MDP_QUALITY_ACCEPTABLE;
  out->fused.value = (float)(sum / (double)used);
  out->fused.unit = unit;
  out->fused.source = source;
  out->fused.timestamp_uptime_ms = timestamp;
  out->fused.sequence = sequence;
  out->confidence = (float)used / (float)in->count;
  out->valid = true;
  return 0;
}
