#include <errno.h>
#include <string.h>

#include "mdp/mdp_connectivity_manager.h"

static struct mdp_connectivity_health health;
static bool has_preferred;
static uint8_t preferred_link;

int mdp_connectivity_manager_reset(void)
{
    memset(&health, 0, sizeof(health));
    health.backoff.initial_delay_s = 2U;
    health.backoff.max_delay_s = 300U;
    has_preferred = false;
    preferred_link = 0U;
    return 0;
}

int mdp_connectivity_manager_set_preferred_link(uint8_t link_id)
{
    preferred_link = link_id;
    has_preferred = true;
    return 0;
}

int mdp_connectivity_manager_clear_preferred_link(void)
{
    has_preferred = false;
    return 0;
}

int mdp_connectivity_manager_select_active(void)
{
    if (!has_preferred) {
        health.has_active_link = false;
        return -ENOENT;
    }
    health.active_link_id = preferred_link;
    health.has_active_link = true;
    return 0;
}

int mdp_connectivity_manager_note_connect_attempt(void)
{
    health.connect_attempts++;
    health.backoff.attempt_count++;
    return 0;
}

int mdp_connectivity_manager_note_disconnect(void)
{
    health.disconnects++;
    health.has_active_link = false;
    return 0;
}

int mdp_connectivity_manager_note_auth_failure(void)
{
    health.auth_failures++;
    return 0;
}

int mdp_connectivity_manager_note_queued_bytes(uint32_t bytes)
{
    health.bytes_queued = bytes;
    return 0;
}

uint32_t mdp_connectivity_manager_next_backoff_s(void)
{
    uint32_t delay = health.backoff.initial_delay_s;
    uint32_t attempts = health.backoff.attempt_count;

    while (attempts > 0U && delay < health.backoff.max_delay_s) {
        if (delay > (health.backoff.max_delay_s / 2U)) {
            delay = health.backoff.max_delay_s;
            break;
        }
        delay *= 2U;
        attempts--;
    }
    if (delay > health.backoff.max_delay_s) {
        delay = health.backoff.max_delay_s;
    }
    return delay;
}

int mdp_connectivity_manager_get_health(struct mdp_connectivity_health *out)
{
    if (out == NULL) {
        return -EINVAL;
    }
    *out = health;
    return 0;
}
