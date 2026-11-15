#ifndef MDP_PROTO_CLIENT_H_
#define MDP_PROTO_CLIENT_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S06 CONN-012…015 — protocol client contracts (no radio; host-testable). */

enum mdp_proto_kind {
    MDP_PROTO_MQTT = 0,
    MDP_PROTO_HTTPS,
    MDP_PROTO_WEBSOCKET,
    MDP_PROTO_COAP
};

enum mdp_proto_state {
    MDP_PROTO_IDLE = 0,
    MDP_PROTO_CONNECTING,
    MDP_PROTO_CONNECTED,
    MDP_PROTO_FAULT
};

struct mdp_proto_endpoint {
    enum mdp_proto_kind kind;
    const char *host;
    uint16_t port;
};

int mdp_proto_reset(enum mdp_proto_kind kind);
int mdp_proto_connect(const struct mdp_proto_endpoint *ep);
int mdp_proto_disconnect(enum mdp_proto_kind kind);
int mdp_proto_publish(enum mdp_proto_kind kind, const char *topic_or_path,
                      const uint8_t *payload, size_t len);
enum mdp_proto_state mdp_proto_state(enum mdp_proto_kind kind);

#ifdef __cplusplus
}
#endif

#endif /* MDP_PROTO_CLIENT_H_ */
