#include <errno.h>
#include <float.h>
#include <string.h>

#include "mdp/mdp_dsp.h"

static bool finite_float(float value)
{
    return value == value && value <= FLT_MAX && value >= -FLT_MAX;
}

static bool stable_denominator(float a1, float a2)
{
    /* Jury conditions for z^2 + a1*z + a2 with real coefficients. */
    return (a2 > -1.0f) && (a2 < 1.0f) &&
           ((1.0f + a1 + a2) > 0.0f) &&
           ((1.0f - a1 + a2) > 0.0f);
}

int mdp_dsp_biquad_init(struct mdp_dsp_biquad *filter,
                        const struct mdp_dsp_biquad_coefficients *coefficients)
{
    if (filter == NULL || coefficients == NULL) {
        return -EINVAL;
    }

    if (!finite_float(coefficients->b0) || !finite_float(coefficients->b1) ||
        !finite_float(coefficients->b2) || !finite_float(coefficients->a1) ||
        !finite_float(coefficients->a2) ||
        !stable_denominator(coefficients->a1, coefficients->a2)) {
        return -ERANGE;
    }

    memset(filter, 0, sizeof(*filter));
    filter->coefficients = *coefficients;
    filter->initialized = true;
    return 0;
}

void mdp_dsp_biquad_reset(struct mdp_dsp_biquad *filter)
{
    if (filter == NULL) {
        return;
    }
    filter->z1 = 0.0f;
    filter->z2 = 0.0f;
}

float mdp_dsp_biquad_process(struct mdp_dsp_biquad *filter, float input)
{
    float output;
    float next_z1;
    float next_z2;

    if (filter == NULL || !filter->initialized) {
        return 0.0f;
    }

    /* Direct Form II Transposed, with a0 normalized to 1. */
    output = (filter->coefficients.b0 * input) + filter->z1;
    next_z1 = (filter->coefficients.b1 * input) -
              (filter->coefficients.a1 * output) + filter->z2;
    next_z2 = (filter->coefficients.b2 * input) -
              (filter->coefficients.a2 * output);
    filter->z1 = next_z1;
    filter->z2 = next_z2;
    return output;
}
