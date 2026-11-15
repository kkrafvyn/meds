#ifndef MDP_AI_H_
#define MDP_AI_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_AI_MAX_MODELS
#define CONFIG_MDP_AI_MAX_MODELS 8U
#endif
#ifndef CONFIG_MDP_AI_MAX_FEATURES
#define CONFIG_MDP_AI_MAX_FEATURES 64U
#endif
#ifndef CONFIG_MDP_AI_MAX_OUTPUTS
#define CONFIG_MDP_AI_MAX_OUTPUTS 8U
#endif

enum mdp_ai_state {
    MDP_AI_STATE_NOT_INITIALIZED = 0,
    MDP_AI_STATE_UNAVAILABLE,
    MDP_AI_STATE_READY,
    MDP_AI_STATE_FAULT
};

enum mdp_ai_model_flag {
    MDP_AI_MODEL_FLAG_NONE = 0U,
    MDP_AI_MODEL_FLAG_RESEARCH_ONLY = 1U << 0,
    MDP_AI_MODEL_FLAG_REQUIRE_CONFIDENCE = 1U << 1
};

enum mdp_ai_result_flag {
    MDP_AI_RESULT_FLAG_NONE = 0U,
    MDP_AI_RESULT_FLAG_RESEARCH_ONLY = 1U << 0,
    MDP_AI_RESULT_FLAG_LOW_CONFIDENCE = 1U << 1,
    MDP_AI_RESULT_FLAG_INVALID_INPUT = 1U << 2,
    MDP_AI_RESULT_FLAG_INVALID_OUTPUT = 1U << 3,
    MDP_AI_RESULT_FLAG_TIME_BUDGET_EXCEEDED = 1U << 4
};

/* Range arrays, when supplied, have feature_count/output_count elements.
 * The manifest and all pointed-to strings/arrays must have static lifetime. */
struct mdp_ai_model_info {
    const char *model_id;
    const char *model_version;
    const char *purpose;
    uint32_t input_schema_version;
    size_t feature_count;
    size_t output_count;
    const float *feature_min;
    const float *feature_max;
    const float *output_min;
    const float *output_max;
    float minimum_confidence;
    uint32_t max_inference_time_ms;
    uint32_t flags;
};

struct mdp_ai_result {
    int32_t status_code;
    float score; /* Compatibility shorthand for outputs[0], when present. */
    float confidence;
    uint32_t result_flags;
    uint32_t inference_time_ms;
    size_t output_count;
    float outputs[CONFIG_MDP_AI_MAX_OUTPUTS];
};

struct mdp_ai_backend_ops {
    int (*init)(void *context);
    int (*prepare_model)(void *context, const struct mdp_ai_model_info *model);
    int (*infer)(void *context,
                 const struct mdp_ai_model_info *model,
                 const float *features,
                 size_t feature_count,
                 float *outputs,
                 size_t output_count,
                 float *confidence);
};

struct mdp_ai_backend {
    const char *name;
    const char *version;
    const struct mdp_ai_backend_ops *ops;
    void *context;
    size_t max_features;
    size_t max_outputs;
};

int mdp_ai_register_backend(const struct mdp_ai_backend *backend);
int mdp_ai_register_model(const struct mdp_ai_model_info *model);
int mdp_ai_init(void);
enum mdp_ai_state mdp_ai_get_state(void);
int mdp_ai_run(const struct mdp_ai_model_info *model,
               const float *features,
               size_t feature_count,
               struct mdp_ai_result *result);

#ifdef __cplusplus
}
#endif

#endif /* MDP_AI_H_ */
