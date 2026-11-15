#include <errno.h>
#include <limits.h>
#include <string.h>
#include "mdp/mdp_sensor_health.h"
int mdp_sensor_health_init(struct mdp_sensor_health *h)
{ if (h == NULL) return -EINVAL; memset(h, 0, sizeof(*h)); h->state = MDP_SENSOR_HEALTH_UNKNOWN; return 0; }
int mdp_sensor_health_observe(struct mdp_sensor_health *h, uint32_t seq, uint64_t ts)
{
    uint32_t delta;
    if (h == NULL || seq == 0U || ts == 0U) return -EINVAL;
    if (h->initialized && ts <= h->last_sample_timestamp_us) return -ERANGE;
    if (h->initialized) {
        delta = seq - h->last_sequence;
        if (delta == 0U || delta >= UINT32_C(0x80000000)) { h->state = MDP_SENSOR_HEALTH_SEQUENCE_ERROR; return -EILSEQ; }
        if (delta > 1U) { uint32_t lost = delta - 1U; h->missed_sequences = (UINT32_MAX - h->missed_sequences < lost) ? UINT32_MAX : h->missed_sequences + lost; }
    }
    h->last_sequence = seq; h->last_sample_timestamp_us = ts; h->initialized = true; h->state = MDP_SENSOR_HEALTH_ONLINE; return 0;
}
int mdp_sensor_health_check_timeout(struct mdp_sensor_health *h, uint64_t now, uint64_t timeout)
{
    if (h == NULL || timeout == 0U || now == 0U) return -EINVAL;
    if (!h->initialized) { h->state = MDP_SENSOR_HEALTH_UNKNOWN; return -ENODATA; }
    if (now < h->last_sample_timestamp_us) return -ERANGE;
    if (now - h->last_sample_timestamp_us > timeout) {
        if (h->state != MDP_SENSOR_HEALTH_STALE && h->stale_transitions != UINT32_MAX) h->stale_transitions++;
        h->state = MDP_SENSOR_HEALTH_STALE; return -ETIMEDOUT;
    }
    return 0;
}
