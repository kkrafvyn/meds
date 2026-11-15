#include <errno.h>
#include <string.h>

#include "mdp/mdp_hmi_policy.h"

static bool display_failed;
static char locale[16] = "en-US";

int mdp_hmi_policy_reset(void)
{
    display_failed = false;
    (void)strncpy(locale, "en-US", sizeof(locale) - 1U);
    locale[sizeof(locale) - 1U] = '\0';
    return 0;
}

int mdp_hmi_note_frame_time(uint32_t frame_ms, uint32_t budget_ms,
                            struct mdp_hmi_responsiveness *out)
{
    struct mdp_hmi_responsiveness sample = {
        .last_frame_ms = frame_ms,
        .budget_ms = budget_ms,
        .over_budget = (budget_ms > 0U) && (frame_ms > budget_ms)
    };
    if (out != NULL) {
        *out = sample;
    }
    return sample.over_budget ? -ETIMEDOUT : 0;
}

bool mdp_hmi_display_failure_fallback_active(void)
{
    return display_failed;
}

int mdp_hmi_set_display_failed(bool failed)
{
    display_failed = failed;
    return 0;
}

int mdp_hmi_set_locale(const char *locale_tag)
{
    if (locale_tag == NULL || locale_tag[0] == '\0') {
        return -EINVAL;
    }
    (void)strncpy(locale, locale_tag, sizeof(locale) - 1U);
    locale[sizeof(locale) - 1U] = '\0';
    return 0;
}

const char *mdp_hmi_locale(void)
{
    return locale;
}
