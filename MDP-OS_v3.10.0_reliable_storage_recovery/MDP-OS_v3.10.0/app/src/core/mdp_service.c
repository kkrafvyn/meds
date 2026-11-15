#include <errno.h>
#include <stddef.h>

#include "mdp/mdp_service.h"

#ifndef MDP_SERVICE_MAX
#define MDP_SERVICE_MAX 16U
#endif

static struct mdp_service *table[MDP_SERVICE_MAX];
static size_t count;

int mdp_service_register(struct mdp_service *svc)
{
    if (svc == NULL || svc->name == NULL || svc->start == NULL || svc->stop == NULL) {
        return -EINVAL;
    }
    for (size_t i = 0U; i < count; ++i) {
        if (table[i] == svc) {
            return -EALREADY;
        }
    }
    if (count >= MDP_SERVICE_MAX) {
        return -ENOMEM;
    }
    svc->state = MDP_SERVICE_STOPPED;
    table[count++] = svc;
    return 0;
}

int mdp_service_start_all(void)
{
    int first_err = 0;

    for (size_t i = 0U; i < count; ++i) {
        struct mdp_service *svc = table[i];
        int rc;

        if (svc->state == MDP_SERVICE_RUNNING) {
            continue;
        }
        svc->state = MDP_SERVICE_STARTING;
        rc = svc->start();
        if (rc != 0) {
            svc->state = MDP_SERVICE_FAULT;
            if (first_err == 0) {
                first_err = rc;
            }
        } else {
            svc->state = MDP_SERVICE_RUNNING;
        }
    }
    return first_err;
}

int mdp_service_stop_all(void)
{
    int first_err = 0;

    for (size_t i = count; i > 0U; --i) {
        struct mdp_service *svc = table[i - 1U];
        int rc;

        if (svc->state == MDP_SERVICE_STOPPED) {
            continue;
        }
        svc->state = MDP_SERVICE_STOPPING;
        rc = svc->stop();
        if (rc != 0) {
            svc->state = MDP_SERVICE_FAULT;
            if (first_err == 0) {
                first_err = rc;
            }
        } else {
            svc->state = MDP_SERVICE_STOPPED;
        }
    }
    return first_err;
}

void mdp_service_reset_for_test(void)
{
    count = 0U;
}
