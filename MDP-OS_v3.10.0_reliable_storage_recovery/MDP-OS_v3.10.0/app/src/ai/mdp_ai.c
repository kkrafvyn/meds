#include <errno.h>
#include <math.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "mdp/mdp_ai.h"

LOG_MODULE_REGISTER(mdp_ai, LOG_LEVEL_INF);

static const struct mdp_ai_backend *active_backend;
static const struct mdp_ai_model_info *registered_models[CONFIG_MDP_AI_MAX_MODELS];
static size_t registered_model_count;
static enum mdp_ai_state ai_state = MDP_AI_STATE_NOT_INITIALIZED;
static struct k_mutex ai_lock;
static bool ai_lock_initialized;

static bool valid_range_arrays(const struct mdp_ai_model_info *model)
{
    if ((model->feature_min == NULL) != (model->feature_max == NULL)) return false;
    if ((model->output_min == NULL) != (model->output_max == NULL)) return false;

    if (model->feature_min != NULL) {
        for (size_t i = 0U; i < model->feature_count; ++i) {
            if (!isfinite(model->feature_min[i]) || !isfinite(model->feature_max[i]) ||
                model->feature_min[i] > model->feature_max[i]) return false;
        }
    }
    if (model->output_min != NULL) {
        for (size_t i = 0U; i < model->output_count; ++i) {
            if (!isfinite(model->output_min[i]) || !isfinite(model->output_max[i]) ||
                model->output_min[i] > model->output_max[i]) return false;
        }
    }
    return true;
}

static bool valid_model(const struct mdp_ai_model_info *model)
{
    if (model == NULL || model->model_id == NULL || model->model_id[0] == '\0' ||
        model->model_version == NULL || model->model_version[0] == '\0' ||
        model->purpose == NULL || model->purpose[0] == '\0' ||
        model->input_schema_version == 0U || model->feature_count == 0U ||
        model->feature_count > CONFIG_MDP_AI_MAX_FEATURES ||
        model->output_count == 0U || model->output_count > CONFIG_MDP_AI_MAX_OUTPUTS ||
        !isfinite(model->minimum_confidence) || model->minimum_confidence < 0.0F ||
        model->minimum_confidence > 1.0F ||
        (model->flags & ~(MDP_AI_MODEL_FLAG_RESEARCH_ONLY | MDP_AI_MODEL_FLAG_REQUIRE_CONFIDENCE)) != 0U ||
        ((model->flags & MDP_AI_MODEL_FLAG_REQUIRE_CONFIDENCE) != 0U &&
         model->minimum_confidence <= 0.0F)) return false;
    return valid_range_arrays(model);
}

static const struct mdp_ai_model_info *find_model(const struct mdp_ai_model_info *model)
{
    if (model == NULL || model->model_id == NULL) return NULL;
    for (size_t i = 0U; i < registered_model_count; ++i) {
        if (strcmp(registered_models[i]->model_id, model->model_id) == 0) {
            return registered_models[i];
        }
    }
    return NULL;
}

int mdp_ai_register_backend(const struct mdp_ai_backend *backend)
{
    if (backend == NULL || backend->name == NULL || backend->version == NULL ||
        backend->ops == NULL || backend->ops->init == NULL ||
        backend->ops->prepare_model == NULL || backend->ops->infer == NULL ||
        backend->max_features == 0U || backend->max_outputs == 0U) return -EINVAL;
    if (ai_state == MDP_AI_STATE_READY) return -EBUSY;
    if (active_backend != NULL) return -EALREADY;
    active_backend = backend;
    return 0;
}

int mdp_ai_register_model(const struct mdp_ai_model_info *model)
{
    if (!valid_model(model)) return -EINVAL;
    if (ai_state == MDP_AI_STATE_READY) return -EBUSY;
    if (find_model(model) != NULL) return -EALREADY;
    if (registered_model_count >= CONFIG_MDP_AI_MAX_MODELS) return -ENOSPC;
    registered_models[registered_model_count++] = model;
    return 0;
}

int mdp_ai_init(void)
{
    int rc;

    if (!ai_lock_initialized) {
        k_mutex_init(&ai_lock);
        ai_lock_initialized = true;
    }
    k_mutex_lock(&ai_lock, K_FOREVER);
    if (ai_state == MDP_AI_STATE_READY) {
        k_mutex_unlock(&ai_lock);
        return 0;
    }
    if (active_backend == NULL || registered_model_count == 0U) {
        ai_state = MDP_AI_STATE_UNAVAILABLE;
        LOG_WRN("No AI backend or model registered; inference unavailable");
        k_mutex_unlock(&ai_lock);
        return -ENOTSUP;
    }

    rc = active_backend->ops->init(active_backend->context);
    if (rc != 0) {
        ai_state = MDP_AI_STATE_FAULT;
        k_mutex_unlock(&ai_lock);
        return rc;
    }

    for (size_t i = 0U; i < registered_model_count; ++i) {
        const struct mdp_ai_model_info *model = registered_models[i];
        if (model->feature_count > active_backend->max_features ||
            model->output_count > active_backend->max_outputs) {
            ai_state = MDP_AI_STATE_FAULT;
            k_mutex_unlock(&ai_lock);
            return -ENOTSUP;
        }
        rc = active_backend->ops->prepare_model(active_backend->context, model);
        if (rc != 0) {
            ai_state = MDP_AI_STATE_FAULT;
            k_mutex_unlock(&ai_lock);
            return rc;
        }
    }

    ai_state = MDP_AI_STATE_READY;
    LOG_INF("AI backend ready: %s %s; models=%u", active_backend->name,
            active_backend->version, (unsigned int)registered_model_count);
    k_mutex_unlock(&ai_lock);
    return 0;
}

enum mdp_ai_state mdp_ai_get_state(void)
{
    return ai_state;
}

int mdp_ai_run(const struct mdp_ai_model_info *model,
               const float *features,
               size_t feature_count,
               struct mdp_ai_result *result)
{
    const struct mdp_ai_model_info *registered;
    uint64_t start_ms;
    uint64_t elapsed_ms;
    int rc;

    if (result == NULL) return -EINVAL;
    memset(result, 0, sizeof(*result));
    result->status_code = -ENOTSUP;
    result->confidence = NAN;

    if (ai_state != MDP_AI_STATE_READY || active_backend == NULL) return -ENOTSUP;
    if (model == NULL || features == NULL) {
        result->status_code = -EINVAL;
        result->result_flags |= MDP_AI_RESULT_FLAG_INVALID_INPUT;
        return -EINVAL;
    }

    k_mutex_lock(&ai_lock, K_FOREVER);
    registered = find_model(model);
    if (registered == NULL || registered != model || feature_count != model->feature_count) {
        result->status_code = -EINVAL;
        result->result_flags |= MDP_AI_RESULT_FLAG_INVALID_INPUT;
        k_mutex_unlock(&ai_lock);
        return -EINVAL;
    }
    for (size_t i = 0U; i < feature_count; ++i) {
        if (!isfinite(features[i]) ||
            (model->feature_min != NULL &&
             (features[i] < model->feature_min[i] || features[i] > model->feature_max[i]))) {
            result->status_code = -ERANGE;
            result->result_flags |= MDP_AI_RESULT_FLAG_INVALID_INPUT;
            k_mutex_unlock(&ai_lock);
            return -ERANGE;
        }
    }

    start_ms = (uint64_t)k_uptime_get();
    rc = active_backend->ops->infer(active_backend->context, model, features,
                                    feature_count, result->outputs,
                                    model->output_count, &result->confidence);
    elapsed_ms = (uint64_t)k_uptime_get() - start_ms;
    result->inference_time_ms = (elapsed_ms > UINT32_MAX) ? UINT32_MAX : (uint32_t)elapsed_ms;

    if (rc != 0) {
        result->status_code = rc;
        ai_state = (rc == -EIO || rc == -EFAULT) ? MDP_AI_STATE_FAULT : MDP_AI_STATE_READY;
        k_mutex_unlock(&ai_lock);
        return rc;
    }

    for (size_t i = 0U; i < model->output_count; ++i) {
        if (!isfinite(result->outputs[i]) ||
            (model->output_min != NULL &&
             (result->outputs[i] < model->output_min[i] || result->outputs[i] > model->output_max[i]))) {
            result->status_code = -EBADMSG;
            result->result_flags |= MDP_AI_RESULT_FLAG_INVALID_OUTPUT;
            k_mutex_unlock(&ai_lock);
            return -EBADMSG;
        }
    }

    if ((model->flags & MDP_AI_MODEL_FLAG_RESEARCH_ONLY) != 0U) {
        result->result_flags |= MDP_AI_RESULT_FLAG_RESEARCH_ONLY;
    }

    if ((model->flags & MDP_AI_MODEL_FLAG_REQUIRE_CONFIDENCE) != 0U) {
        if (!isfinite(result->confidence) || result->confidence < 0.0F ||
            result->confidence > 1.0F) {
            result->status_code = -EBADMSG;
            result->result_flags |= MDP_AI_RESULT_FLAG_INVALID_OUTPUT;
            k_mutex_unlock(&ai_lock);
            return -EBADMSG;
        }
        if (result->confidence < model->minimum_confidence) {
            result->status_code = -EAGAIN;
            result->result_flags |= MDP_AI_RESULT_FLAG_LOW_CONFIDENCE;
            k_mutex_unlock(&ai_lock);
            return -EAGAIN;
        }
    } else if (!isfinite(result->confidence)) {
        result->confidence = 0.0F;
    }

    if (model->max_inference_time_ms > 0U &&
        result->inference_time_ms > model->max_inference_time_ms) {
        result->status_code = -ETIMEDOUT;
        result->result_flags |= MDP_AI_RESULT_FLAG_TIME_BUDGET_EXCEEDED;
        k_mutex_unlock(&ai_lock);
        return -ETIMEDOUT;
    }

    result->output_count = model->output_count;
    result->score = result->outputs[0];
    result->status_code = 0;
    k_mutex_unlock(&ai_lock);
    return 0;
}
