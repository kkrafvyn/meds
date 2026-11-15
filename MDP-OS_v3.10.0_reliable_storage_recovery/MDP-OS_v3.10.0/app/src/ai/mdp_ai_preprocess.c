#include <errno.h>

#include "mdp/mdp_ai_preprocess.h"

int mdp_ai_preprocess_normalize(const float *input,
                                size_t input_count,
                                const struct mdp_ai_preprocess_config *config,
                                uint32_t expected_schema,
                                float *output,
                                size_t output_capacity)
{
    if (config == NULL || output == NULL || (input == NULL && input_count != 0U)) {
        return -EINVAL;
    }
    if (config->schema_version != expected_schema) {
        return -ENOTSUP;
    }
    if (input_count != config->feature_count || output_capacity < input_count) {
        return -EINVAL;
    }
    for (size_t i = 0U; i < input_count; ++i) {
        output[i] = (input[i] * config->scale) + config->offset;
    }
    return 0;
}
