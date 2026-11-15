#include <errno.h>
#include <stddef.h>

#include "mdp/mdp_ai_monitor.h"

static uint32_t over_budget_count;

int mdp_ai_monitor_reset(void)
{
    over_budget_count = 0U;
    return 0;
}

int mdp_ai_monitor_note_latency(uint32_t inference_ms, uint32_t budget_ms,
                                struct mdp_ai_latency_sample *out)
{
    struct mdp_ai_latency_sample sample;

    sample.inference_ms = inference_ms;
    sample.budget_ms = budget_ms;
    sample.over_budget = (budget_ms > 0U) && (inference_ms > budget_ms);
    if (sample.over_budget) {
        over_budget_count++;
    }
    if (out != NULL) {
        *out = sample;
    }
    return sample.over_budget ? -ETIMEDOUT : 0;
}

uint32_t mdp_ai_monitor_over_budget_count(void)
{
    return over_budget_count;
}

bool mdp_ai_monitor_feature_in_distribution(float value, float min_v, float max_v)
{
    if (min_v > max_v) {
        return false;
    }
    return (value >= min_v) && (value <= max_v);
}
