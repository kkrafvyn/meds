#ifndef MDP_AI_MONITOR_H_
#define MDP_AI_MONITOR_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S05 AI-012 / AI-014 — latency monitoring and coarse OOD gate. */

struct mdp_ai_latency_sample {
    uint32_t inference_ms;
    uint32_t budget_ms;
    bool over_budget;
};

int mdp_ai_monitor_reset(void);
int mdp_ai_monitor_note_latency(uint32_t inference_ms, uint32_t budget_ms,
                                struct mdp_ai_latency_sample *out);
uint32_t mdp_ai_monitor_over_budget_count(void);

/* Feature outside [min,max] => OOD; returns true if in-distribution. */
bool mdp_ai_monitor_feature_in_distribution(float value, float min_v, float max_v);

#ifdef __cplusplus
}
#endif

#endif /* MDP_AI_MONITOR_H_ */
