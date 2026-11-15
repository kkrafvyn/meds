#include <errno.h>
#include <string.h>

#include "mdp/mdp_proto_client.h"

static enum mdp_proto_state states[4];

static int kind_ok(enum mdp_proto_kind kind)
{
    return (kind >= MDP_PROTO_MQTT && kind <= MDP_PROTO_COAP) ? 0 : -EINVAL;
}

int mdp_proto_reset(enum mdp_proto_kind kind)
{
    if (kind_ok(kind) != 0) {
        return -EINVAL;
    }
    states[kind] = MDP_PROTO_IDLE;
    return 0;
}

int mdp_proto_connect(const struct mdp_proto_endpoint *ep)
{
    if (ep == NULL || ep->host == NULL || kind_ok(ep->kind) != 0) {
        return -EINVAL;
    }
    states[ep->kind] = MDP_PROTO_CONNECTING;
    /* Software stub: succeed without radio. */
    states[ep->kind] = MDP_PROTO_CONNECTED;
    return 0;
}

int mdp_proto_disconnect(enum mdp_proto_kind kind)
{
    if (kind_ok(kind) != 0) {
        return -EINVAL;
    }
    states[kind] = MDP_PROTO_IDLE;
    return 0;
}

int mdp_proto_publish(enum mdp_proto_kind kind, const char *topic_or_path,
                      const uint8_t *payload, size_t len)
{
    if (kind_ok(kind) != 0 || topic_or_path == NULL) {
        return -EINVAL;
    }
    if (states[kind] != MDP_PROTO_CONNECTED) {
        return -ENOTCONN;
    }
    if (payload == NULL && len != 0U) {
        return -EINVAL;
    }
    (void)payload;
    return 0;
}

enum mdp_proto_state mdp_proto_state(enum mdp_proto_kind kind)
{
    if (kind_ok(kind) != 0) {
        return MDP_PROTO_FAULT;
    }
    return states[kind];
}
