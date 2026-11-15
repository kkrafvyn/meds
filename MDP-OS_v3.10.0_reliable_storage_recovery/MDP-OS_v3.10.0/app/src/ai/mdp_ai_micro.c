#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>
#include <zephyr/sys/util.h>
#include "mdp/mdp_ai_micro.h"

static const struct mdp_ai_micro_model *bound_model;
static const struct mdp_ai_micro_accelerator *accelerator;
static struct mdp_ai_micro_runtime_stats runtime_stats;

int mdp_ai_micro_register_accelerator(const struct mdp_ai_micro_accelerator *candidate)
{
    if (candidate == NULL || candidate->name == NULL || candidate->name[0] == '\0' ||
        candidate->dense == NULL) return -EINVAL;
    if (bound_model != NULL) return -EBUSY;
    if (accelerator != NULL) return -EALREADY;
    accelerator = candidate;
    return 0;
}

int mdp_ai_micro_get_runtime_stats(struct mdp_ai_micro_runtime_stats *stats)
{
    if (stats == NULL) return -EINVAL;
    *stats = runtime_stats;
    return 0;
}
static int8_t input_q[CONFIG_MDP_AI_MAX_FEATURES];
static int8_t scratch_a[CONFIG_MDP_AI_MAX_FEATURES];
static int8_t scratch_b[CONFIG_MDP_AI_MAX_FEATURES];

static int validate_model(const struct mdp_ai_micro_model *m)
{
    if (m == NULL || m->model_id == NULL || m->layers == NULL || m->layer_count == 0U ||
        m->layer_count > CONFIG_MDP_AI_MICRO_MAX_LAYERS) return -EINVAL;
    for (size_t i = 0; i < m->layer_count; ++i) {
        const struct mdp_ai_micro_layer *l = &m->layers[i];
        if (l->input_count == 0U || l->output_count == 0U ||
            l->input_count > CONFIG_MDP_AI_MAX_FEATURES ||
            l->output_count > CONFIG_MDP_AI_MAX_FEATURES || l->weights == NULL || l->bias == NULL ||
            !isfinite(l->input_scale) || !isfinite(l->weight_scale) ||
            !isfinite(l->output_scale) || l->input_scale <= 0.0F ||
            l->weight_scale <= 0.0F || l->output_scale <= 0.0F ||
            l->activation > MDP_AI_MICRO_ACT_RELU) return -EINVAL;
        if (i > 0U && (m->layers[i - 1U].output_count != l->input_count ||
            fabsf(m->layers[i - 1U].output_scale - l->input_scale) > 0.000001F)) return -EINVAL;
    }
    return 0;
}

int mdp_ai_micro_bind_model(const struct mdp_ai_micro_model *model)
{
    int rc = validate_model(model);
    if (rc != 0) return rc;
    if (bound_model != NULL) return -EALREADY;
    bound_model = model;
    return 0;
}

static int micro_init(void *ctx) { ARG_UNUSED(ctx); return bound_model ? 0 : -ENODEV; }
static int micro_prepare(void *ctx, const struct mdp_ai_model_info *model)
{
    ARG_UNUSED(ctx);
    if (bound_model == NULL || model == NULL || strcmp(bound_model->model_id, model->model_id) != 0)
        return -ENOENT;
    if (bound_model->layers[0].input_count != model->feature_count ||
        bound_model->layers[bound_model->layer_count - 1U].output_count != model->output_count)
        return -EMSGSIZE;
    return 0;
}
static int micro_infer(void *ctx, const struct mdp_ai_model_info *model,
                       const float *features, size_t feature_count,
                       float *outputs, size_t output_count, float *confidence)
{
    ARG_UNUSED(ctx);
    if (bound_model == NULL || model == NULL || features == NULL || outputs == NULL || confidence == NULL)
        return -EINVAL;
    if (feature_count != bound_model->layers[0].input_count ||
        output_count != bound_model->layers[bound_model->layer_count - 1U].output_count) return -EMSGSIZE;
    const struct mdp_ai_micro_layer *first = &bound_model->layers[0];
    for (size_t i = 0; i < feature_count; ++i) {
        if (!isfinite(features[i])) return -ERANGE;
        long q = lroundf(features[i] / first->input_scale);
        if (q > 127L) q = 127L;
        if (q < -128L) q = -128L;
        input_q[i] = (int8_t)q;
    }
    int8_t *src = input_q;
    int8_t *dst = scratch_a;
    for (size_t li = 0; li < bound_model->layer_count; ++li) {
        const struct mdp_ai_micro_layer *l = &bound_model->layers[li];
        bool accelerated = false;
        if (accelerator != NULL) {
            int arc = accelerator->dense(accelerator->context, l, src, dst, l->output_count);
            if (arc == 0) {
                accelerated = true;
                runtime_stats.accelerated_layers++;
            } else if (arc == -ENOTSUP) {
                runtime_stats.scalar_layers++;
            } else {
                runtime_stats.failed_accelerated_layers++;
                return arc;
            }
        } else {
            runtime_stats.scalar_layers++;
        }
        if (!accelerated) {
            for (size_t o = 0; o < l->output_count; ++o) {
                int64_t acc = l->bias[o];
                for (size_t i = 0; i < l->input_count; ++i)
                    acc += (int32_t)src[i] * (int32_t)l->weights[o * l->input_count + i];
                float real = (float)acc * l->input_scale * l->weight_scale;
                if (l->activation == MDP_AI_MICRO_ACT_RELU && real < 0.0F) real = 0.0F;
                long q = lroundf(real / l->output_scale);
                if (q > 127L) q = 127L;
                if (q < -128L) q = -128L;
                dst[o] = (int8_t)q;
            }
        }
        src = dst;
        dst = (dst == scratch_a) ? scratch_b : scratch_a;
    }
    runtime_stats.inference_count++;
    const struct mdp_ai_micro_layer *last = &bound_model->layers[bound_model->layer_count - 1U];
    for (size_t i = 0; i < output_count; ++i) outputs[i] = (float)src[i] * last->output_scale;
    /* This runtime emits logits/regression outputs; it has no calibrated confidence head. */
    *confidence = 0.0F;
    return 0;
}
static const struct mdp_ai_backend_ops ops = {
    .init = micro_init, .prepare_model = micro_prepare, .infer = micro_infer
};
static const struct mdp_ai_backend backend = {
    .name = "MDP-INT8-DENSE", .version = "1.0", .ops = &ops, .context = NULL,
    .max_features = CONFIG_MDP_AI_MAX_FEATURES, .max_outputs = CONFIG_MDP_AI_MAX_OUTPUTS
};
int mdp_ai_micro_register_backend(void) { return mdp_ai_register_backend(&backend); }
