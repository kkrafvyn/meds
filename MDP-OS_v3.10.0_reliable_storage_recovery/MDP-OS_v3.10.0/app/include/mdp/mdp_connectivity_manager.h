#ifndef MDP_CONNECTIVITY_MANAGER_H_
#define MDP_CONNECTIVITY_MANAGER_H_

#include <stdbool.h>
#include <stdint.h>

#include "mdp/mdp_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

struct mdp_connectivity_backoff {
    uint32_t initial_delay_s;
    uint32_t max_delay_s;
    uint32_t attempt_count;
};

struct mdp_connectivity_health {
    uint8_t active_link_id;
    bool has_active_link;
    uint32_t connect_attempts;
    uint32_t disconnects;
    uint32_t auth_failures;
    uint32_t bytes_queued;
    struct mdp_connectivity_backoff backoff;
};

int mdp_connectivity_manager_reset(void);
int mdp_connectivity_manager_set_preferred_link(uint8_t link_id);
int mdp_connectivity_manager_clear_preferred_link(void);
int mdp_connectivity_manager_select_active(void);
int mdp_connectivity_manager_note_connect_attempt(void);
int mdp_connectivity_manager_note_disconnect(void);
int mdp_connectivity_manager_note_auth_failure(void);
int mdp_connectivity_manager_note_queued_bytes(uint32_t bytes);
uint32_t mdp_connectivity_manager_next_backoff_s(void);
int mdp_connectivity_manager_get_health(struct mdp_connectivity_health *out);

#ifdef __cplusplus
}
#endif

#endif /* MDP_CONNECTIVITY_MANAGER_H_ */
