#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include "mdp/mdp_storage_policy.h"

static struct mdp_storage_wear wear;
static struct mdp_storage_retention retention = {
    .max_age_days = 365U,
    .max_records = 10000U
};

int mdp_storage_policy_reset(void)
{
    memset(&wear, 0, sizeof(wear));
    retention.max_age_days = 365U;
    retention.max_records = 10000U;
    return 0;
}

int mdp_storage_policy_note_write(uint32_t bytes)
{
    wear.bytes_written += bytes;
    return 0;
}

int mdp_storage_policy_note_erase(void)
{
    wear.erase_cycles_est++;
    return 0;
}

int mdp_storage_policy_get_wear(struct mdp_storage_wear *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = wear;
    return 0;
}

int mdp_storage_policy_set_retention(const struct mdp_storage_retention *pol)
{
    if (pol == NULL || pol->max_age_days == 0U || pol->max_records == 0U) {
        return -EINVAL;
    }
    retention = *pol;
    return 0;
}

int mdp_storage_policy_get_retention(struct mdp_storage_retention *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = retention;
    return 0;
}

bool mdp_storage_policy_record_expired(uint32_t age_days, uint32_t record_index)
{
    if (age_days > retention.max_age_days) {
        return true;
    }
    if (record_index >= retention.max_records) {
        return true;
    }
    return false;
}
