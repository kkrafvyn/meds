#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>

#include "mdp/mdp_comm.h"

struct mdp_comm_slot {
    bool used;
    bool running;
    bool busy;
    bool tx_busy;
    uint8_t in_flight;
    char name[MDP_COMM_NAME_MAX];
    struct mdp_comm_link link;
    uint32_t tx_frames;
    uint32_t rx_frames;
    uint32_t tx_errors;
    int last_error;
};

K_MUTEX_DEFINE(comm_lock);
static struct mdp_comm_slot slots[CONFIG_MDP_COMM_MAX_LINKS];
static mdp_comm_receive_callback_t receive_callback;
static void *receive_context;

static bool valid_id(uint8_t link_id)
{
    return link_id < CONFIG_MDP_COMM_MAX_LINKS && slots[link_id].used;
}

static int validate_link(const struct mdp_comm_link *link)
{
    if (link == NULL || link->name == NULL || link->name[0] == '\0' ||
        link->ops == NULL || link->ops->start == NULL ||
        link->ops->stop == NULL || link->ops->send == NULL ||
        link->ops->status_get == NULL || link->max_frame_size == 0U ||
        link->max_frame_size > CONFIG_MDP_COMM_MAX_FRAME_SIZE ||
        (unsigned int)link->type > (unsigned int)MDP_COMM_LINK_SATELLITE) {
        return -EINVAL;
    }
    if (strnlen(link->name, MDP_COMM_NAME_MAX) >= MDP_COMM_NAME_MAX) {
        return -ENAMETOOLONG;
    }
    return 0;
}

int mdp_comm_register_link(const struct mdp_comm_link *link, uint8_t *link_id)
{
    int rc = validate_link(link);
    if (rc != 0) return rc;

    k_mutex_lock(&comm_lock, K_FOREVER);
    for (size_t i = 0U; i < CONFIG_MDP_COMM_MAX_LINKS; ++i) {
        if (slots[i].used && slots[i].link.type == link->type &&
            strcmp(slots[i].name, link->name) == 0) {
            k_mutex_unlock(&comm_lock);
            return -EALREADY;
        }
    }
    for (size_t i = 0U; i < CONFIG_MDP_COMM_MAX_LINKS; ++i) {
        if (!slots[i].used) {
            memset(&slots[i], 0, sizeof(slots[i]));
            memcpy(slots[i].name, link->name, strlen(link->name) + 1U);
            slots[i].link = *link;
            slots[i].link.name = slots[i].name;
            slots[i].link.link_id = (uint8_t)i;
            slots[i].used = true;
            if (link_id != NULL) *link_id = (uint8_t)i;
            k_mutex_unlock(&comm_lock);
            return 0;
        }
    }
    k_mutex_unlock(&comm_lock);
    return -ENOSPC;
}

int mdp_comm_unregister_link(uint8_t link_id)
{
    if (link_id >= CONFIG_MDP_COMM_MAX_LINKS) return -EINVAL;
    k_mutex_lock(&comm_lock, K_FOREVER);
    if (!valid_id(link_id)) {
        k_mutex_unlock(&comm_lock);
        return -ENOENT;
    }
    if (slots[link_id].running || slots[link_id].busy || slots[link_id].in_flight != 0U) {
        k_mutex_unlock(&comm_lock);
        return -EBUSY;
    }
    memset(&slots[link_id], 0, sizeof(slots[link_id]));
    k_mutex_unlock(&comm_lock);
    return 0;
}

int mdp_comm_start_link(uint8_t link_id)
{
    const struct mdp_comm_link_ops *ops;
    void *context;
    int rc;

    if (link_id >= CONFIG_MDP_COMM_MAX_LINKS) return -EINVAL;
    k_mutex_lock(&comm_lock, K_FOREVER);
    if (!valid_id(link_id)) { k_mutex_unlock(&comm_lock); return -ENOENT; }
    if (slots[link_id].running) { k_mutex_unlock(&comm_lock); return -EALREADY; }
    if (slots[link_id].busy) { k_mutex_unlock(&comm_lock); return -EBUSY; }
    slots[link_id].busy = true;
    ops = slots[link_id].link.ops;
    context = slots[link_id].link.context;
    k_mutex_unlock(&comm_lock);

    rc = ops->start(context);

    k_mutex_lock(&comm_lock, K_FOREVER);
    slots[link_id].busy = false;
    slots[link_id].running = (rc == 0);
    slots[link_id].last_error = rc;
    k_mutex_unlock(&comm_lock);
    return rc;
}

int mdp_comm_stop_link(uint8_t link_id)
{
    const struct mdp_comm_link_ops *ops;
    void *context;
    int rc;

    if (link_id >= CONFIG_MDP_COMM_MAX_LINKS) return -EINVAL;
    k_mutex_lock(&comm_lock, K_FOREVER);
    if (!valid_id(link_id)) { k_mutex_unlock(&comm_lock); return -ENOENT; }
    if (!slots[link_id].running) { k_mutex_unlock(&comm_lock); return -EALREADY; }
    if (slots[link_id].busy || slots[link_id].in_flight != 0U) {
        k_mutex_unlock(&comm_lock);
        return -EBUSY;
    }
    slots[link_id].busy = true;
    ops = slots[link_id].link.ops;
    context = slots[link_id].link.context;
    k_mutex_unlock(&comm_lock);

    rc = ops->stop(context);

    k_mutex_lock(&comm_lock, K_FOREVER);
    slots[link_id].busy = false;
    if (rc == 0) slots[link_id].running = false;
    slots[link_id].last_error = rc;
    k_mutex_unlock(&comm_lock);
    return rc;
}

int mdp_comm_send(uint8_t link_id, const struct mdp_comm_frame *frame)
{
    const struct mdp_comm_link_ops *ops;
    void *context;
    uint32_t capabilities;
    size_t max_frame_size;
    int rc;

    if (link_id >= CONFIG_MDP_COMM_MAX_LINKS || frame == NULL ||
        (frame->data == NULL && frame->length != 0U)) return -EINVAL;

    k_mutex_lock(&comm_lock, K_FOREVER);
    if (!valid_id(link_id)) { k_mutex_unlock(&comm_lock); return -ENOENT; }
    if (!slots[link_id].running || slots[link_id].busy) {
        k_mutex_unlock(&comm_lock);
        return -ENOTCONN;
    }
    if (slots[link_id].tx_busy) {
        k_mutex_unlock(&comm_lock);
        return -EBUSY;
    }
    capabilities = slots[link_id].link.capabilities;
    max_frame_size = slots[link_id].link.max_frame_size;
    if (frame->length > max_frame_size) { k_mutex_unlock(&comm_lock); return -EMSGSIZE; }
    if ((frame->flags & MDP_COMM_SEND_REQUIRE_ENCRYPTION) != 0U &&
        (capabilities & MDP_COMM_CAP_ENCRYPTED) == 0U) {
        k_mutex_unlock(&comm_lock); return -EACCES;
    }
    if ((frame->flags & MDP_COMM_SEND_REQUIRE_AUTHENTICATION) != 0U &&
        (capabilities & MDP_COMM_CAP_AUTHENTICATED) == 0U) {
        k_mutex_unlock(&comm_lock); return -EACCES;
    }
    slots[link_id].in_flight++;
    slots[link_id].tx_busy = true;
    ops = slots[link_id].link.ops;
    context = slots[link_id].link.context;
    k_mutex_unlock(&comm_lock);

    rc = ops->send(context, frame);

    k_mutex_lock(&comm_lock, K_FOREVER);
    slots[link_id].tx_busy = false;
    if (slots[link_id].in_flight > 0U) slots[link_id].in_flight--;
    if (rc == 0) slots[link_id].tx_frames++;
    else slots[link_id].tx_errors++;
    slots[link_id].last_error = rc;
    k_mutex_unlock(&comm_lock);
    return rc;
}

int mdp_comm_status_get(uint8_t link_id, struct mdp_comm_link_status *status)
{
    const struct mdp_comm_link_ops *ops;
    void *context;
    int rc;

    if (link_id >= CONFIG_MDP_COMM_MAX_LINKS || status == NULL) return -EINVAL;
    k_mutex_lock(&comm_lock, K_FOREVER);
    if (!valid_id(link_id)) { k_mutex_unlock(&comm_lock); return -ENOENT; }
    ops = slots[link_id].link.ops;
    context = slots[link_id].link.context;
    slots[link_id].in_flight++;
    status->registered = true;
    status->running = slots[link_id].running;
    status->connected = false;
    status->last_error = slots[link_id].last_error;
    status->tx_frames = slots[link_id].tx_frames;
    status->rx_frames = slots[link_id].rx_frames;
    status->tx_errors = slots[link_id].tx_errors;
    k_mutex_unlock(&comm_lock);

    rc = ops->status_get(context, status);

    /* The backend reports link-specific fields; MDP counters remain authoritative. */
    k_mutex_lock(&comm_lock, K_FOREVER);
    if (valid_id(link_id)) {
        if (slots[link_id].in_flight > 0U) slots[link_id].in_flight--;
        status->registered = true;
        status->running = slots[link_id].running;
        status->last_error = slots[link_id].last_error;
        status->tx_frames = slots[link_id].tx_frames;
        status->rx_frames = slots[link_id].rx_frames;
        status->tx_errors = slots[link_id].tx_errors;
    }
    k_mutex_unlock(&comm_lock);
    return rc;
}

int mdp_comm_list(struct mdp_comm_link *links, size_t capacity, size_t *out_count)
{
    size_t count = 0U;
    if (out_count == NULL || (capacity > 0U && links == NULL)) return -EINVAL;
    k_mutex_lock(&comm_lock, K_FOREVER);
    for (size_t i = 0U; i < CONFIG_MDP_COMM_MAX_LINKS; ++i) {
        if (!slots[i].used) continue;
        if (count < capacity) links[count] = slots[i].link;
        count++;
    }
    k_mutex_unlock(&comm_lock);
    *out_count = count;
    return (count > capacity) ? -ENOSPC : 0;
}

int mdp_comm_set_receive_callback(mdp_comm_receive_callback_t callback, void *user_context)
{
    k_mutex_lock(&comm_lock, K_FOREVER);
    receive_callback = callback;
    receive_context = user_context;
    k_mutex_unlock(&comm_lock);
    return 0;
}

int mdp_comm_deliver_received(uint8_t link_id, const struct mdp_comm_frame *frame)
{
    mdp_comm_receive_callback_t callback;
    void *context;

    if (link_id >= CONFIG_MDP_COMM_MAX_LINKS || frame == NULL ||
        (frame->data == NULL && frame->length != 0U)) return -EINVAL;

    k_mutex_lock(&comm_lock, K_FOREVER);
    if (!valid_id(link_id)) { k_mutex_unlock(&comm_lock); return -ENOENT; }
    if (!slots[link_id].running ||
        (slots[link_id].link.capabilities & MDP_COMM_CAP_RECEIVE) == 0U) {
        k_mutex_unlock(&comm_lock);
        return -ENOTCONN;
    }
    if (frame->length > slots[link_id].link.max_frame_size) {
        k_mutex_unlock(&comm_lock);
        return -EMSGSIZE;
    }
    callback = receive_callback;
    context = receive_context;
    slots[link_id].in_flight++;
    slots[link_id].rx_frames++;
    k_mutex_unlock(&comm_lock);

    if (callback != NULL) callback(link_id, frame, context);

    k_mutex_lock(&comm_lock, K_FOREVER);
    if (valid_id(link_id) && slots[link_id].in_flight > 0U) slots[link_id].in_flight--;
    k_mutex_unlock(&comm_lock);
    return (callback == NULL) ? -ENOMSG : 0;
}
