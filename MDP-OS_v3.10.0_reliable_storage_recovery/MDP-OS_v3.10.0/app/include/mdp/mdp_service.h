#ifndef MDP_SERVICE_H_
#define MDP_SERVICE_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S01 CORE-009 — service lifecycle (planned stub). */

enum mdp_service_state {
    MDP_SERVICE_STOPPED = 0,
    MDP_SERVICE_STARTING,
    MDP_SERVICE_RUNNING,
    MDP_SERVICE_STOPPING,
    MDP_SERVICE_FAULT
};

struct mdp_service {
    const char *name;
    const char *requirement_id;
    int (*start)(void);
    int (*stop)(void);
    enum mdp_service_state state;
};

int mdp_service_register(struct mdp_service *svc);
int mdp_service_start_all(void);
int mdp_service_stop_all(void);
void mdp_service_reset_for_test(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_SERVICE_H_ */
