#ifndef MDP_AI_PREPROCESS_H_
#define MDP_AI_PREPROCESS_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct mdp_ai_preprocess_config {
    uint32_t schema_version;
    size_t feature_count;
    float scale;
    float offset;
};

int mdp_ai_preprocess_normalize(const float *input,
                                size_t input_count,
                                const struct mdp_ai_preprocess_config *config,
                                uint32_t expected_schema,
                                float *output,
                                size_t output_capacity);

#ifdef __cplusplus
}
#endif

#endif /* MDP_AI_PREPROCESS_H_ */
