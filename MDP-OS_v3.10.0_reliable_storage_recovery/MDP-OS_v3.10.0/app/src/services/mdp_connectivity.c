#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_connectivity.h"

K_MUTEX_DEFINE(net_lock);

static struct mdp_net_message outbox[CONFIG_MDP_NET_OUTBOX_DEPTH];
static size_t outbox_count;
static uint32_t next_sequence = 1U;
static uint32_t publish_failures;
static uint32_t retry_count;
static uint32_t rejected_messages;
static enum mdp_net_state net_state = MDP_NET_STATE_UNINITIALIZED;
static const struct mdp_net_backend *active_backend;
static const struct mdp_net_persistence *active_persistence;
static struct mdp_net_config active_config;
static char host_copy[MDP_NET_HOST_MAX];
static char client_id_copy[MDP_NET_CLIENT_ID_MAX];
static char credential_profile_copy[MDP_NET_CREDENTIAL_PROFILE_MAX];

static bool nonempty(const char *value)
{
    return value != NULL && value[0] != '\0';
}

static int copy_string(char *destination, size_t capacity, const char *source)
{
    size_t length;
    if (destination == NULL || capacity == 0U || source == NULL) return -EINVAL;
    length = strlen(source);
    if (length == 0U || length >= capacity) return -ENAMETOOLONG;
    memcpy(destination, source, length + 1U);
    return 0;
}

int mdp_net_validate_config(const struct mdp_net_config *config)
{
    if (config == NULL || !nonempty(config->host) || !nonempty(config->client_id) ||
        !nonempty(config->credential_profile) || config->port == 0U ||
        config->acknowledgement_timeout_ms == 0U || config->max_attempts == 0U ||
        config->max_attempts > 10U) return -EINVAL;
    if (!config->tls_required || !config->verify_peer ||
        !config->require_client_authentication) return -EACCES;
    if (strlen(config->host) >= MDP_NET_HOST_MAX ||
        strlen(config->client_id) >= MDP_NET_CLIENT_ID_MAX ||
        strlen(config->credential_profile) >= MDP_NET_CREDENTIAL_PROFILE_MAX) {
        return -ENAMETOOLONG;
    }
    return 0;
}

int mdp_net_register_backend(const struct mdp_net_backend *backend)
{
    if (backend == NULL || !nonempty(backend->name) || backend->ops == NULL ||
        backend->ops->connect == NULL || backend->ops->disconnect == NULL ||
        backend->ops->publish == NULL) return -EINVAL;

    k_mutex_lock(&net_lock, K_FOREVER);
    if (net_state != MDP_NET_STATE_UNINITIALIZED) {
        k_mutex_unlock(&net_lock);
        return -EBUSY;
    }
    if (active_backend != NULL) {
        k_mutex_unlock(&net_lock);
        return -EALREADY;
    }
    active_backend = backend;
    k_mutex_unlock(&net_lock);
    return 0;
}


int mdp_net_register_persistence(const struct mdp_net_persistence *persistence)
{
    if (persistence == NULL || persistence->ops == NULL ||
        persistence->ops->load == NULL || persistence->ops->save == NULL ||
        persistence->ops->remove == NULL) return -EINVAL;
    k_mutex_lock(&net_lock, K_FOREVER);
    if (net_state != MDP_NET_STATE_UNINITIALIZED || active_persistence != NULL) {
        k_mutex_unlock(&net_lock);
        return -EBUSY;
    }
    active_persistence = persistence;
    k_mutex_unlock(&net_lock);
    return 0;
}

int mdp_net_init(const struct mdp_net_config *config)
{
    int rc = mdp_net_validate_config(config);
    struct mdp_net_message restored[CONFIG_MDP_NET_OUTBOX_DEPTH];
    size_t restored_count = 0U;
    uint32_t restored_next = 1U;
    const struct mdp_net_persistence *persistence;
    if (rc != 0) return rc;

    k_mutex_lock(&net_lock, K_FOREVER);
    persistence = active_persistence;
    k_mutex_unlock(&net_lock);
    if (persistence != NULL) {
        rc = persistence->ops->load(persistence->context, restored,
                                    CONFIG_MDP_NET_OUTBOX_DEPTH,
                                    &restored_count, &restored_next);
        if (rc != 0) return rc;
        if (restored_count > CONFIG_MDP_NET_OUTBOX_DEPTH || restored_next == 0U) return -EBADMSG;
        for (size_t i = 0U; i < restored_count; ++i) {
            if (restored[i].sequence == 0U || restored[i].idempotency_key == 0U ||
                restored[i].payload_length > CONFIG_MDP_NET_PAYLOAD_MAX ||
                restored[i].state > MDP_NET_MESSAGE_FAILED ||
                restored[i].topic[0] == '\0' ||
                memchr(restored[i].topic, '\0', sizeof(restored[i].topic)) == NULL) return -EBADMSG;
            /* A reset may occur after transport acceptance but before ACK. Replay is
             * at-least-once; the stable idempotency key lets the receiver deduplicate. */
            if (restored[i].state != MDP_NET_MESSAGE_FAILED)
                restored[i].state = MDP_NET_MESSAGE_PENDING;
        }
    }

    k_mutex_lock(&net_lock, K_FOREVER);
    if (net_state != MDP_NET_STATE_UNINITIALIZED || active_backend == NULL) {
        k_mutex_unlock(&net_lock);
        return (active_backend == NULL) ? -ENODEV : -EALREADY;
    }
    rc = copy_string(host_copy, sizeof(host_copy), config->host);
    if (rc == 0) rc = copy_string(client_id_copy, sizeof(client_id_copy), config->client_id);
    if (rc == 0) rc = copy_string(credential_profile_copy,
                                  sizeof(credential_profile_copy), config->credential_profile);
    if (rc == 0) {
        active_config = *config;
        active_config.host = host_copy;
        active_config.client_id = client_id_copy;
        active_config.credential_profile = credential_profile_copy;
        if (restored_count != 0U) memcpy(outbox, restored, restored_count * sizeof(restored[0]));
        outbox_count = restored_count;
        next_sequence = restored_next;
        for (size_t i = 0U; i < outbox_count; ++i) {
            if (outbox[i].attempts >= active_config.max_attempts && outbox[i].attempts != 0U)
                outbox[i].state = MDP_NET_MESSAGE_FAILED;
        }
        net_state = MDP_NET_STATE_OFFLINE;
    }
    k_mutex_unlock(&net_lock);
    return rc;
}

int mdp_net_connect(void)
{
    int rc;
    const struct mdp_net_backend *backend;
    struct mdp_net_config config_copy;

    k_mutex_lock(&net_lock, K_FOREVER);
    if (net_state == MDP_NET_STATE_UNINITIALIZED || active_backend == NULL) {
        k_mutex_unlock(&net_lock);
        return -EACCES;
    }
    if (net_state == MDP_NET_STATE_CONNECTED) {
        k_mutex_unlock(&net_lock);
        return -EALREADY;
    }
    if (net_state == MDP_NET_STATE_CONNECTING) {
        k_mutex_unlock(&net_lock);
        return -EBUSY;
    }
    net_state = MDP_NET_STATE_CONNECTING;
    backend = active_backend;
    config_copy = active_config;
    k_mutex_unlock(&net_lock);

    /* The adapter performs bounded connection work outside the MDP queue lock. */
    rc = backend->ops->connect(backend->context, &config_copy);

    k_mutex_lock(&net_lock, K_FOREVER);
    net_state = (rc == 0) ? MDP_NET_STATE_CONNECTED : MDP_NET_STATE_DEGRADED;
    k_mutex_unlock(&net_lock);
    return rc;
}

int mdp_net_disconnect(void)
{
    int rc = 0;
    const struct mdp_net_backend *backend = NULL;

    k_mutex_lock(&net_lock, K_FOREVER);
    if (net_state == MDP_NET_STATE_UNINITIALIZED) {
        k_mutex_unlock(&net_lock);
        return -EACCES;
    }
    if (net_state == MDP_NET_STATE_CONNECTING) {
        k_mutex_unlock(&net_lock);
        return -EBUSY;
    }
    if (net_state == MDP_NET_STATE_CONNECTED || net_state == MDP_NET_STATE_DEGRADED) {
        backend = active_backend;
    }
    net_state = MDP_NET_STATE_OFFLINE;
    k_mutex_unlock(&net_lock);

    if (backend != NULL) rc = backend->ops->disconnect(backend->context);
    return rc;
}

int mdp_net_enqueue(const char *topic,
                    const void *payload,
                    size_t payload_length,
                    uint64_t idempotency_key,
                    uint32_t *sequence)
{
    struct mdp_net_message *message;
    size_t topic_len;

    if (!nonempty(topic) || (payload == NULL && payload_length != 0U) ||
        payload_length > CONFIG_MDP_NET_PAYLOAD_MAX || idempotency_key == 0U) return -EINVAL;
    topic_len = strlen(topic);
    if (topic_len >= CONFIG_MDP_NET_TOPIC_MAX) return -ENAMETOOLONG;

    k_mutex_lock(&net_lock, K_FOREVER);
    if (net_state == MDP_NET_STATE_UNINITIALIZED) {
        k_mutex_unlock(&net_lock);
        return -EACCES;
    }
    for (size_t i = 0U; i < outbox_count; ++i) {
        if (outbox[i].idempotency_key == idempotency_key) {
            if (sequence != NULL) *sequence = outbox[i].sequence;
            k_mutex_unlock(&net_lock);
            return -EALREADY;
        }
    }
    if (outbox_count >= CONFIG_MDP_NET_OUTBOX_DEPTH || next_sequence == UINT32_MAX) {
        rejected_messages++;
        k_mutex_unlock(&net_lock);
        return (outbox_count >= CONFIG_MDP_NET_OUTBOX_DEPTH) ? -ENOSPC : -EOVERFLOW;
    }

    message = &outbox[outbox_count];
    memset(message, 0, sizeof(*message));
    message->sequence = next_sequence;
    message->idempotency_key = idempotency_key;
    message->created_uptime_ms = (uint64_t)k_uptime_get();
    message->payload_length = (uint16_t)payload_length;
    message->state = MDP_NET_MESSAGE_PENDING;
    memcpy(message->topic, topic, topic_len + 1U);
    if (payload_length != 0U) memcpy(message->payload, payload, payload_length);
    if (active_persistence != NULL) {
        int persist_rc = active_persistence->ops->save(active_persistence->context, message);
        if (persist_rc != 0) {
            memset(message, 0, sizeof(*message));
            k_mutex_unlock(&net_lock);
            return persist_rc;
        }
    }
    outbox_count++;
    next_sequence++;
    if (sequence != NULL) *sequence = message->sequence;
    k_mutex_unlock(&net_lock);
    return 0;
}

int mdp_net_get_next_pending(struct mdp_net_message *message)
{
    if (message == NULL) return -EINVAL;
    k_mutex_lock(&net_lock, K_FOREVER);
    for (size_t i = 0U; i < outbox_count; ++i) {
        if (outbox[i].state == MDP_NET_MESSAGE_PENDING) {
            *message = outbox[i];
            k_mutex_unlock(&net_lock);
            return 0;
        }
    }
    k_mutex_unlock(&net_lock);
    return -ENOENT;
}

int mdp_net_publish_next(void)
{
    int rc;
    uint32_t sequence = 0U;
    struct mdp_net_message to_publish;

    k_mutex_lock(&net_lock, K_FOREVER);
    if (net_state != MDP_NET_STATE_CONNECTED || active_backend == NULL) {
        k_mutex_unlock(&net_lock);
        return -ENOTCONN;
    }
    for (size_t i = 0U; i < outbox_count; ++i) {
        if (outbox[i].state == MDP_NET_MESSAGE_PENDING) {
            outbox[i].state = MDP_NET_MESSAGE_SENDING;
            to_publish = outbox[i];
            sequence = outbox[i].sequence;
            break;
        }
    }
    if (sequence == 0U) {
        k_mutex_unlock(&net_lock);
        return -ENOENT;
    }
    k_mutex_unlock(&net_lock);

    /* Do not hold the queue lock while the transport performs I/O. The backend
     * must synchronously consume/copy the message and must not retain this pointer. */
    rc = active_backend->ops->publish(active_backend->context, &to_publish);

    k_mutex_lock(&net_lock, K_FOREVER);
    for (size_t i = 0U; i < outbox_count; ++i) {
        if (outbox[i].sequence == sequence && outbox[i].state == MDP_NET_MESSAGE_SENDING) {
            if (rc == 0) {
                outbox[i].state = MDP_NET_MESSAGE_IN_FLIGHT;
                if (outbox[i].attempts < UINT8_MAX) outbox[i].attempts++;
                outbox[i].last_attempt_uptime_ms = (uint64_t)k_uptime_get();
            } else {
                outbox[i].state = MDP_NET_MESSAGE_PENDING;
                publish_failures++;
                net_state = MDP_NET_STATE_DEGRADED;
            }
            if (active_persistence != NULL) {
                int persist_rc = active_persistence->ops->save(active_persistence->context, &outbox[i]);
                if (persist_rc != 0 && rc == 0) rc = persist_rc;
            }
            break;
        }
    }
    k_mutex_unlock(&net_lock);
    return rc;
}

static void remove_message(size_t index)
{
    for (size_t i = index; i + 1U < outbox_count; ++i) outbox[i] = outbox[i + 1U];
    if (outbox_count > 0U) {
        outbox_count--;
        memset(&outbox[outbox_count], 0, sizeof(outbox[outbox_count]));
    }
}

int mdp_net_acknowledge(uint32_t sequence)
{
    if (sequence == 0U) return -EINVAL;
    k_mutex_lock(&net_lock, K_FOREVER);
    for (size_t i = 0U; i < outbox_count; ++i) {
        if (outbox[i].sequence == sequence) {
            if (outbox[i].state != MDP_NET_MESSAGE_IN_FLIGHT) {
                k_mutex_unlock(&net_lock);
                return -EALREADY;
            }
            if (active_persistence != NULL) {
                int persist_rc = active_persistence->ops->remove(active_persistence->context, sequence);
                if (persist_rc != 0 && persist_rc != -ENOENT) {
                    k_mutex_unlock(&net_lock);
                    return persist_rc;
                }
            }
            remove_message(i);
            k_mutex_unlock(&net_lock);
            return 0;
        }
    }
    k_mutex_unlock(&net_lock);
    return -ENOENT;
}

size_t mdp_net_retry_expired(uint64_t now_uptime_ms)
{
    size_t retried = 0U;
    k_mutex_lock(&net_lock, K_FOREVER);
    for (size_t i = 0U; i < outbox_count; ++i) {
        struct mdp_net_message *message = &outbox[i];
        if (message->state != MDP_NET_MESSAGE_IN_FLIGHT ||
            now_uptime_ms < message->last_attempt_uptime_ms ||
            now_uptime_ms - message->last_attempt_uptime_ms < active_config.acknowledgement_timeout_ms) {
            continue;
        }
        if (message->attempts >= active_config.max_attempts) {
            message->state = MDP_NET_MESSAGE_FAILED;
        } else {
            message->state = MDP_NET_MESSAGE_PENDING;
            retry_count++;
            retried++;
        }
        if (active_persistence != NULL)
            (void)active_persistence->ops->save(active_persistence->context, message);
    }
    k_mutex_unlock(&net_lock);
    return retried;
}

int mdp_net_discard_failed(uint32_t sequence)
{
    if (sequence == 0U) return -EINVAL;
    k_mutex_lock(&net_lock, K_FOREVER);
    for (size_t i = 0U; i < outbox_count; ++i) {
        if (outbox[i].sequence == sequence) {
            if (outbox[i].state != MDP_NET_MESSAGE_FAILED) {
                k_mutex_unlock(&net_lock);
                return -EBUSY;
            }
            if (active_persistence != NULL) {
                int persist_rc = active_persistence->ops->remove(active_persistence->context, sequence);
                if (persist_rc != 0 && persist_rc != -ENOENT) {
                    k_mutex_unlock(&net_lock);
                    return persist_rc;
                }
            }
            remove_message(i);
            k_mutex_unlock(&net_lock);
            return 0;
        }
    }
    k_mutex_unlock(&net_lock);
    return -ENOENT;
}

int mdp_net_status_get(struct mdp_net_status *status)
{
    if (status == NULL) return -EINVAL;
    memset(status, 0, sizeof(*status));
    k_mutex_lock(&net_lock, K_FOREVER);
    status->state = net_state;
    status->queued_messages = outbox_count;
    status->publish_failures = publish_failures;
    status->retry_count = retry_count;
    status->rejected_messages = rejected_messages;
    for (size_t i = 0U; i < outbox_count; ++i) {
        if (outbox[i].state == MDP_NET_MESSAGE_PENDING) status->pending_messages++;
        else if (outbox[i].state == MDP_NET_MESSAGE_SENDING) status->sending_messages++;
        else if (outbox[i].state == MDP_NET_MESSAGE_IN_FLIGHT) status->in_flight_messages++;
        else if (outbox[i].state == MDP_NET_MESSAGE_FAILED) status->failed_messages++;
    }
    k_mutex_unlock(&net_lock);
    return 0;
}

enum mdp_net_state mdp_net_get_state(void)
{
    enum mdp_net_state state;
    k_mutex_lock(&net_lock, K_FOREVER);
    state = net_state;
    k_mutex_unlock(&net_lock);
    return state;
}


/* Cooperative reconnect supervisor: no hidden thread and no unbounded loops. */
static uint64_t supervisor_retry_at_ms;
static uint32_t supervisor_backoff_ms = 1000U;
#define MDP_NET_BACKOFF_MAX_MS 60000U

int mdp_net_supervisor_step(uint64_t now_uptime_ms)
{
    enum mdp_net_state state = mdp_net_get_state();
    int rc;

    if (state == MDP_NET_STATE_UNINITIALIZED) return -EACCES;
    if (state == MDP_NET_STATE_CONNECTED) {
        (void)mdp_net_retry_expired(now_uptime_ms);
        rc = mdp_net_publish_next();
        return (rc == -ENOENT) ? 0 : rc;
    }
    if (now_uptime_ms < supervisor_retry_at_ms) return -EAGAIN;

    if (state == MDP_NET_STATE_DEGRADED || state == MDP_NET_STATE_FAULT) {
        (void)mdp_net_disconnect();
    }
    rc = mdp_net_connect();
    if (rc == 0) {
        supervisor_backoff_ms = 1000U;
        supervisor_retry_at_ms = now_uptime_ms;
        return 0;
    }

    /* Deterministic bounded jitter avoids synchronized reconnect storms without
     * requiring an uninitialized RNG. It is not used for cryptography. */
    const uint32_t jitter = (uint32_t)(now_uptime_ms % 251U);
    supervisor_retry_at_ms = now_uptime_ms + supervisor_backoff_ms + jitter;
    if (supervisor_backoff_ms < MDP_NET_BACKOFF_MAX_MS / 2U)
        supervisor_backoff_ms *= 2U;
    else
        supervisor_backoff_ms = MDP_NET_BACKOFF_MAX_MS;
    return rc;
}
