#include <errno.h>
#include <stddef.h>

#include "mdp/mdp_event.h"

K_MSGQ_DEFINE(mdp_event_queue,
              sizeof(struct mdp_event),
              MDP_EVENT_QUEUE_DEPTH,
              4);

int mdp_event_publish(enum mdp_event_type type, int32_t detail, k_timeout_t timeout)
{
    const struct mdp_event event = {
        .type = type,
        .timestamp_uptime_ms = (uint64_t)k_uptime_get(),
        .detail = detail
    };

    return k_msgq_put(&mdp_event_queue, &event, timeout);
}

int mdp_event_receive(struct mdp_event *event, k_timeout_t timeout)
{
    if (event == NULL) {
        return -EINVAL;
    }

    return k_msgq_get(&mdp_event_queue, event, timeout);
}
