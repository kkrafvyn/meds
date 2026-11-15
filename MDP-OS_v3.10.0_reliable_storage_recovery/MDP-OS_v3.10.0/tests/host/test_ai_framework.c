#include <assert.h>
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_ai.h"

struct fake_backend_state {
    unsigned int init_calls;
    unsigned int prepare_calls;
    unsigned int infer_calls;
    float confidence;
    float output;
    int infer_error;
};

static int fake_init(void *context)
{
    struct fake_backend_state *state = context;
    state->init_calls++;
    return 0;
}

static int fake_prepare(void *context, const struct mdp_ai_model_info *model)
{
    struct fake_backend_state *state = context;
    assert(model != NULL);
    state->prepare_calls++;
    return 0;
}

static int fake_infer(void *context,
                      const struct mdp_ai_model_info *model,
                      const float *features,
                      size_t feature_count,
                      float *outputs,
                      size_t output_count,
                      float *confidence)
{
    struct fake_backend_state *state = context;
    assert(model != NULL);
    assert(features != NULL);
    assert(feature_count == 3U);
    assert(output_count == 1U);
    state->infer_calls++;
    if (state->infer_error != 0) return state->infer_error;
    outputs[0] = state->output;
    *confidence = state->confidence;
    return 0;
}

static const struct mdp_ai_backend_ops fake_ops = {
    .init = fake_init,
    .prepare_model = fake_prepare,
    .infer = fake_infer
};

static float feature_min[] = {-2.0F, 0.0F, 0.0F};
static float feature_max[] = { 2.0F, 100.0F, 1.0F};
static float output_min[] = {0.0F};
static float output_max[] = {1.0F};
static const struct mdp_ai_model_info model = {
    .model_id = "test-risk-model",
    .model_version = "0.1.0-test",
    .purpose = "Host test only",
    .input_schema_version = 1U,
    .feature_count = 3U,
    .output_count = 1U,
    .feature_min = feature_min,
    .feature_max = feature_max,
    .output_min = output_min,
    .output_max = output_max,
    .minimum_confidence = 0.7F,
    .max_inference_time_ms = 100U,
    .flags = MDP_AI_MODEL_FLAG_RESEARCH_ONLY | MDP_AI_MODEL_FLAG_REQUIRE_CONFIDENCE
};

static void test_ai_framework(void)
{
    struct fake_backend_state state = {
        .confidence = 0.95F,
        .output = 0.75F
    };
    const struct mdp_ai_backend backend = {
        .name = "fake-host-backend",
        .version = "test-1",
        .ops = &fake_ops,
        .context = &state,
        .max_features = 8U,
        .max_outputs = 2U
    };
    struct mdp_ai_result result;
    const float features[] = {0.2F, 72.0F, 0.4F};
    const float invalid_features[] = {3.0F, 72.0F, 0.4F};
    struct mdp_ai_model_info duplicate = model;

    assert(mdp_ai_init() == -ENOTSUP);
    assert(mdp_ai_get_state() == MDP_AI_STATE_UNAVAILABLE);
    assert(mdp_ai_register_backend(&backend) == 0);
    assert(mdp_ai_register_model(&model) == 0);
    assert(mdp_ai_register_model(&duplicate) == -EALREADY);
    assert(mdp_ai_init() == 0);
    assert(mdp_ai_get_state() == MDP_AI_STATE_READY);
    assert(state.init_calls == 1U);
    assert(state.prepare_calls == 1U);

    assert(mdp_ai_run(&model, features, 3U, &result) == 0);
    assert(result.status_code == 0);
    assert(result.output_count == 1U);
    assert(result.outputs[0] == 0.75F);
    assert(result.score == 0.75F);
    assert(result.confidence == 0.95F);
    assert((result.result_flags & MDP_AI_RESULT_FLAG_RESEARCH_ONLY) != 0U);

    const unsigned int calls_before_invalid = state.infer_calls;
    assert(mdp_ai_run(&model, invalid_features, 3U, &result) == -ERANGE);
    assert((result.result_flags & MDP_AI_RESULT_FLAG_INVALID_INPUT) != 0U);
    assert(state.infer_calls == calls_before_invalid);

    state.confidence = 0.4F;
    assert(mdp_ai_run(&model, features, 3U, &result) == -EAGAIN);
    assert((result.result_flags & MDP_AI_RESULT_FLAG_LOW_CONFIDENCE) != 0U);

    state.confidence = 0.95F;
    state.output = NAN;
    assert(mdp_ai_run(&model, features, 3U, &result) == -EBADMSG);
    assert((result.result_flags & MDP_AI_RESULT_FLAG_INVALID_OUTPUT) != 0U);

    state.output = 0.75F;
    state.infer_error = -EIO;
    assert(mdp_ai_run(&model, features, 3U, &result) == -EIO);
    assert(mdp_ai_get_state() == MDP_AI_STATE_FAULT);
}

int main(void)
{
    test_ai_framework();
    puts("ai_framework: PASS");
    return 0;
}
