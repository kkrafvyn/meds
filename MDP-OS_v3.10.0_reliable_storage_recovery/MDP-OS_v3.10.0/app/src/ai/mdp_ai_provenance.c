#include <errno.h>
#include <string.h>

#include "mdp/mdp_ai_provenance.h"

static struct mdp_ai_provenance prov;
static bool set;

int mdp_ai_provenance_reset(void)
{
    memset(&prov, 0, sizeof(prov));
    set = false;
    return 0;
}

int mdp_ai_provenance_set(const struct mdp_ai_provenance *in)
{
    if (in == NULL || in->model_id == NULL || in->model_version == NULL) {
        return -EINVAL;
    }
    prov = *in;
    set = true;
    return 0;
}

int mdp_ai_provenance_get(struct mdp_ai_provenance *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    if (!set) {
        return -ENODATA;
    }
    *out = prov;
    return 0;
}

bool mdp_ai_provenance_compatible(uint32_t expected_schema)
{
    return set && (prov.schema_version == expected_schema);
}

int mdp_ai_regression_check(float baseline, float observed, float abs_tol)
{
    float d = observed - baseline;
    if (d < 0.0f) {
        d = -d;
    }
    if (d > abs_tol) {
        return -ERANGE;
    }
    return 0;
}
