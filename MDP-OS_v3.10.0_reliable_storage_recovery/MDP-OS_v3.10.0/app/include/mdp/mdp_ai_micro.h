#ifndef MDP_AI_MICRO_H_
#define MDP_AI_MICRO_H_
#include <stddef.h>
#include <stdint.h>
#include "mdp/mdp_ai.h"
#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_AI_MICRO_MAX_LAYERS
#define CONFIG_MDP_AI_MICRO_MAX_LAYERS 4U
#endif
#define MDP_AI_MICRO_ACT_LINEAR 0U
#define MDP_AI_MICRO_ACT_RELU   1U

/* Small static int8 dense-network runtime. Weights are row-major [out][in].
 * This is a real bounded inference backend, not a TFLite/ONNX interpreter. */
struct mdp_ai_micro_layer {
    uint16_t input_count;
    uint16_t output_count;
    const int8_t *weights;
    const int32_t *bias;
    float input_scale;
    float weight_scale;
    float output_scale;
    uint8_t activation;
};
/* Optional optimized kernel hook. A CMSIS-NN, vendor DSP, or NPU adapter can
 * implement this contract without changing model registration. Return 0 only
 * when the entire layer was computed; -ENOTSUP requests the deterministic
 * scalar fallback. Other errors fail the inference closed. The callback must
 * not retain any pointers and must obey the supplied output bounds. */
typedef int (*mdp_ai_micro_dense_kernel_fn)(
    void *context, const struct mdp_ai_micro_layer *layer,
    const int8_t *input, int8_t *output, size_t output_capacity);

struct mdp_ai_micro_accelerator {
    const char *name;
    mdp_ai_micro_dense_kernel_fn dense;
    void *context;
};

struct mdp_ai_micro_runtime_stats {
    uint32_t inference_count;
    uint32_t accelerated_layers;
    uint32_t scalar_layers;
    uint32_t failed_accelerated_layers;
};

struct mdp_ai_micro_model {
    const char *model_id;
    const struct mdp_ai_micro_layer *layers;
    size_t layer_count;
};
int mdp_ai_micro_register_accelerator(const struct mdp_ai_micro_accelerator *accelerator);
int mdp_ai_micro_get_runtime_stats(struct mdp_ai_micro_runtime_stats *stats);
int mdp_ai_micro_bind_model(const struct mdp_ai_micro_model *model);
int mdp_ai_micro_register_backend(void);
#ifdef __cplusplus
}
#endif
#endif
