#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "mdp/mdp_connectivity.h"

struct fake_transport {
    unsigned int connects;
    unsigned int disconnects;
    unsigned int publishes;
    int connect_error;
    int publish_error;
    uint32_t last_sequence;
};

static int fake_connect(void *context, const struct mdp_net_config *config)
{
    struct fake_transport *transport = context;
    assert(config != NULL);
    assert(config->tls_required);
    assert(config->verify_peer);
    assert(config->require_client_authentication);
    assert(config->credential_profile != NULL);
    transport->connects++;
    return transport->connect_error;
}

static int fake_disconnect(void *context)
{
    struct fake_transport *transport = context;
    transport->disconnects++;
    return 0;
}

static int fake_publish(void *context, const struct mdp_net_message *message)
{
    struct fake_transport *transport = context;
    assert(message != NULL);
    assert(message->payload_length <= CONFIG_MDP_NET_PAYLOAD_MAX);
    transport->publishes++;
    transport->last_sequence = message->sequence;
    return transport->publish_error;
}

static const struct mdp_net_backend_ops fake_ops = {
    .connect = fake_connect,
    .disconnect = fake_disconnect,
    .publish = fake_publish
};

int main(void)
{
    struct fake_transport transport = {0};
    const struct mdp_net_backend backend = {
        .name = "test-transport",
        .ops = &fake_ops,
        .context = &transport
    };
    char host[] = "broker.example.test";
    const struct mdp_net_config config = {
        .host = host,
        .client_id = "mdp-device-test",
        .credential_profile = "device-cert-01",
        .port = 8883U,
        .acknowledgement_timeout_ms = 50U,
        .max_attempts = 2U,
        .tls_required = true,
        .verify_peer = true,
        .require_client_authentication = true
    };
    const uint8_t payload[] = { 0x01U, 0x02U, 0x03U };
    struct mdp_net_message message;
    struct mdp_net_status status;
    uint32_t sequence = 0U;
    struct mdp_net_config insecure = config;

    insecure.tls_required = false;
    assert(mdp_net_validate_config(&insecure) == -EACCES);
    insecure = config;
    insecure.verify_peer = false;
    assert(mdp_net_validate_config(&insecure) == -EACCES);
    insecure = config;
    insecure.require_client_authentication = false;
    assert(mdp_net_validate_config(&insecure) == -EACCES);
    assert(mdp_net_validate_config(&config) == 0);
    assert(mdp_net_enqueue("mdp/v1/telemetry", payload, sizeof(payload), 999U, NULL) == -EACCES);

    assert(mdp_net_register_backend(&backend) == 0);
    assert(mdp_net_init(&config) == 0);
    host[0] = 'X'; /* init copied config strings, so the transport sees the original */

    assert(mdp_net_enqueue("mdp/v1/telemetry", payload, sizeof(payload), 1001U, &sequence) == 0);
    assert(sequence != 0U);
    assert(mdp_net_enqueue("mdp/v1/telemetry", payload, sizeof(payload), 1001U, NULL) == -EALREADY);
    assert(mdp_net_get_next_pending(&message) == 0);
    assert(message.idempotency_key == 1001U);
    assert(message.payload_length == sizeof(payload));
    assert(memcmp(message.payload, payload, sizeof(payload)) == 0);
    assert(mdp_net_publish_next() == -ENOTCONN);
    assert(mdp_net_connect() == 0);
    assert(transport.connects == 1U);
    assert(mdp_net_get_state() == MDP_NET_STATE_CONNECTED);

    assert(mdp_net_publish_next() == 0);
    assert(transport.publishes == 1U);
    assert(transport.last_sequence == sequence);
    assert(mdp_net_acknowledge(sequence) == 0);
    assert(mdp_net_acknowledge(sequence) == -ENOENT);

    assert(mdp_net_enqueue("mdp/v1/telemetry", payload, sizeof(payload), 1002U, &sequence) == 0);
    assert(mdp_net_publish_next() == 0);
    assert(mdp_net_retry_expired(UINT64_MAX - 1U) == 1U);
    assert(mdp_net_get_next_pending(&message) == 0);
    assert(message.sequence == sequence);
    assert(mdp_net_publish_next() == 0);
    assert(mdp_net_retry_expired(UINT64_MAX - 1U) == 0U);
    assert(mdp_net_status_get(&status) == 0);
    assert(status.failed_messages == 1U);
    assert(mdp_net_discard_failed(sequence) == 0);

    assert(mdp_net_enqueue("mdp/v1/telemetry", payload, sizeof(payload), 1003U, &sequence) == 0);
    transport.publish_error = -EIO;
    assert(mdp_net_publish_next() == -EIO);
    assert(mdp_net_status_get(&status) == 0);
    assert(status.publish_failures == 1U);
    assert(status.pending_messages == 1U);
    assert(status.state == MDP_NET_STATE_DEGRADED);
    assert(mdp_net_disconnect() == 0);
    assert(transport.disconnects == 1U);
    assert(mdp_net_get_state() == MDP_NET_STATE_OFFLINE);

    puts("connectivity: PASS");
    return 0;
}
