#ifndef MDP_CONNECTIVITY_H_
#define MDP_CONNECTIVITY_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_NET_OUTBOX_DEPTH
#define CONFIG_MDP_NET_OUTBOX_DEPTH 8U
#endif
#ifndef CONFIG_MDP_NET_TOPIC_MAX
#define CONFIG_MDP_NET_TOPIC_MAX 64U
#endif
#ifndef CONFIG_MDP_NET_PAYLOAD_MAX
#define CONFIG_MDP_NET_PAYLOAD_MAX 128U
#endif

#define MDP_NET_CREDENTIAL_PROFILE_MAX 32U
#define MDP_NET_HOST_MAX 96U
#define MDP_NET_CLIENT_ID_MAX 32U

enum mdp_net_state {
    MDP_NET_STATE_UNINITIALIZED = 0,
    MDP_NET_STATE_OFFLINE,
    MDP_NET_STATE_CONNECTING,
    MDP_NET_STATE_CONNECTED,
    MDP_NET_STATE_DEGRADED,
    MDP_NET_STATE_FAULT
};

enum mdp_net_message_state {
    MDP_NET_MESSAGE_PENDING = 0,
    MDP_NET_MESSAGE_SENDING,
    MDP_NET_MESSAGE_IN_FLIGHT,
    MDP_NET_MESSAGE_FAILED
};

/* Remote telemetry policy. Plaintext remote transport is intentionally rejected. */
struct mdp_net_config {
    const char *host;
    const char *client_id;
    const char *credential_profile;
    uint16_t port;
    uint32_t acknowledgement_timeout_ms;
    uint8_t max_attempts;
    bool tls_required;
    bool verify_peer;
    bool require_client_authentication;
};

struct mdp_net_message {
    uint32_t sequence;
    uint64_t idempotency_key;
    uint64_t created_uptime_ms;
    uint64_t last_attempt_uptime_ms;
    uint16_t payload_length;
    uint8_t attempts;
    enum mdp_net_message_state state;
    char topic[CONFIG_MDP_NET_TOPIC_MAX];
    uint8_t payload[CONFIG_MDP_NET_PAYLOAD_MAX];
};

struct mdp_net_backend_ops {
    int (*connect)(void *context, const struct mdp_net_config *config);
    int (*disconnect)(void *context);
    /* Must synchronously consume/copy message; return 0 means accepted for transport,
     * not delivered. A separate authenticated transport acknowledgement is required. */
    int (*publish)(void *context, const struct mdp_net_message *message);
};

struct mdp_net_backend {
    const char *name;
    const struct mdp_net_backend_ops *ops;
    void *context;
};

struct mdp_net_persistence_ops {
    int (*load)(void *context, struct mdp_net_message *messages, size_t capacity,
                size_t *count, uint32_t *next_sequence);
    int (*save)(void *context, const struct mdp_net_message *message);
    int (*remove)(void *context, uint32_t sequence);
};
struct mdp_net_persistence {
    const struct mdp_net_persistence_ops *ops;
    void *context;
};

struct mdp_net_status {
    enum mdp_net_state state;
    size_t queued_messages;
    size_t pending_messages;
    size_t sending_messages;
    size_t in_flight_messages;
    size_t failed_messages;
    uint32_t publish_failures;
    uint32_t retry_count;
    uint32_t rejected_messages;
};

/* All config strings are copied during init. Never put secrets in this config. */
int mdp_net_validate_config(const struct mdp_net_config *config);
int mdp_net_register_backend(const struct mdp_net_backend *backend);
int mdp_net_register_persistence(const struct mdp_net_persistence *persistence);
int mdp_net_init(const struct mdp_net_config *config);
int mdp_net_connect(void);
int mdp_net_disconnect(void);
int mdp_net_enqueue(const char *topic,
                    const void *payload,
                    size_t payload_length,
                    uint64_t idempotency_key,
                    uint32_t *sequence);
int mdp_net_get_next_pending(struct mdp_net_message *message);
int mdp_net_publish_next(void);
int mdp_net_acknowledge(uint32_t sequence);
size_t mdp_net_retry_expired(uint64_t now_uptime_ms);
int mdp_net_discard_failed(uint32_t sequence);
int mdp_net_status_get(struct mdp_net_status *status);
enum mdp_net_state mdp_net_get_state(void);
/* Call periodically from a cooperative work item. Performs bounded reconnect,
 * retry-expiry processing and at most one queued publish per invocation. */
int mdp_net_supervisor_step(uint64_t now_uptime_ms);

#ifdef __cplusplus
}
#endif

#endif /* MDP_CONNECTIVITY_H_ */
