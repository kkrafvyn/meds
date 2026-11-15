#ifndef MDP_COMM_H_
#define MDP_COMM_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_COMM_MAX_LINKS
#define CONFIG_MDP_COMM_MAX_LINKS 12U
#endif
#ifndef CONFIG_MDP_COMM_MAX_FRAME_SIZE
#define CONFIG_MDP_COMM_MAX_FRAME_SIZE 512U
#endif

#define MDP_COMM_LINK_ID_INVALID UINT8_MAX
#define MDP_COMM_NAME_MAX 24U

enum mdp_comm_link_type {
    MDP_COMM_LINK_WIFI = 0,
    MDP_COMM_LINK_ETHERNET,
    MDP_COMM_LINK_BLE,
    MDP_COMM_LINK_BLE_MESH,
    MDP_COMM_LINK_IEEE802154,
    MDP_COMM_LINK_THREAD,
    MDP_COMM_LINK_ZIGBEE,
    MDP_COMM_LINK_CELLULAR,
    MDP_COMM_LINK_LORAWAN,
    MDP_COMM_LINK_USB_CDC,
    MDP_COMM_LINK_UART,
    MDP_COMM_LINK_RS485,
    MDP_COMM_LINK_CAN,
    MDP_COMM_LINK_NFC,
    MDP_COMM_LINK_UWB,
    MDP_COMM_LINK_SUBGHZ,
    MDP_COMM_LINK_SATELLITE
};

enum mdp_comm_capability {
    MDP_COMM_CAP_IP             = (1U << 0),
    MDP_COMM_CAP_IPV6           = (1U << 1),
    MDP_COMM_CAP_ENCRYPTED      = (1U << 2),
    MDP_COMM_CAP_AUTHENTICATED  = (1U << 3),
    MDP_COMM_CAP_MESH           = (1U << 4),
    MDP_COMM_CAP_LOW_POWER      = (1U << 5),
    MDP_COMM_CAP_BROADCAST      = (1U << 6),
    MDP_COMM_CAP_RECEIVE        = (1U << 7)
};

enum mdp_comm_send_flag {
    MDP_COMM_SEND_REQUIRE_ENCRYPTION     = (1U << 0),
    MDP_COMM_SEND_REQUIRE_AUTHENTICATION = (1U << 1),
    MDP_COMM_SEND_HIGH_PRIORITY          = (1U << 2)
};

struct mdp_comm_frame {
    uint16_t channel;
    uint16_t flags;
    uint64_t sequence;
    const uint8_t *data;
    size_t length;
};

struct mdp_comm_link_status {
    bool registered;
    bool running;
    bool connected;
    int last_error;
    uint32_t tx_frames;
    uint32_t rx_frames;
    uint32_t tx_errors;
};

struct mdp_comm_link_ops {
    int (*start)(void *context);
    int (*stop)(void *context);
    /* send() must synchronously consume/copy frame data before returning. */
    int (*send)(void *context, const struct mdp_comm_frame *frame);
    int (*status_get)(void *context, struct mdp_comm_link_status *status);
};

struct mdp_comm_link {
    uint8_t link_id; /* Filled by mdp_comm_register_link(); read from mdp_comm_list(). */
    const char *name;
    enum mdp_comm_link_type type;
    uint32_t capabilities;
    size_t max_frame_size;
    const struct mdp_comm_link_ops *ops;
    void *context;
};

typedef void (*mdp_comm_receive_callback_t)(uint8_t link_id,
                                             const struct mdp_comm_frame *frame,
                                             void *user_context);

/* Backend descriptors and ops must remain valid for the lifetime of registration. */
int mdp_comm_register_link(const struct mdp_comm_link *link, uint8_t *link_id);
int mdp_comm_unregister_link(uint8_t link_id);
int mdp_comm_start_link(uint8_t link_id);
int mdp_comm_stop_link(uint8_t link_id);
int mdp_comm_send(uint8_t link_id, const struct mdp_comm_frame *frame);
int mdp_comm_status_get(uint8_t link_id, struct mdp_comm_link_status *status);
int mdp_comm_list(struct mdp_comm_link *links, size_t capacity, size_t *out_count);
int mdp_comm_set_receive_callback(mdp_comm_receive_callback_t callback, void *user_context);
/* Called by a radio/stack adapter when a received frame is ready for MDP.
 * The receive callback must consume/copy the frame before it returns. */
int mdp_comm_deliver_received(uint8_t link_id, const struct mdp_comm_frame *frame);

#ifdef __cplusplus
}
#endif

#endif /* MDP_COMM_H_ */
