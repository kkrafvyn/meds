#ifndef MDP_DEVICE_IDENTITY_H_
#define MDP_DEVICE_IDENTITY_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_DEVICE_IDENTITY_SCHEMA_VERSION 1U
#define MDP_DEVICE_UID_BYTES 16U
#define MDP_DEVICE_PRODUCT_ID_MAX 32U
#define MDP_DEVICE_SERIAL_MAX 32U

enum mdp_device_lifecycle {
    MDP_DEVICE_LIFECYCLE_UNPROVISIONED = 0,
    MDP_DEVICE_LIFECYCLE_FACTORY,
    MDP_DEVICE_LIFECYCLE_FIELD,
    MDP_DEVICE_LIFECYCLE_DECOMMISSIONED
};

struct mdp_device_identity {
    uint32_t schema_version;
    enum mdp_device_lifecycle lifecycle;
    char product_id[MDP_DEVICE_PRODUCT_ID_MAX];
    char serial[MDP_DEVICE_SERIAL_MAX];
    uint8_t device_uid[MDP_DEVICE_UID_BYTES];
    uint32_t crc32;
};

struct mdp_device_identity_ops {
    int (*load)(void *context, struct mdp_device_identity *out);
    int (*store)(void *context, const struct mdp_device_identity *identity);
};

struct mdp_device_identity_provider {
    const struct mdp_device_identity_ops *ops;
    void *context;
};

int mdp_device_identity_register_provider(const struct mdp_device_identity_provider *provider);
int mdp_device_identity_load(void);
int mdp_device_identity_provision(const struct mdp_device_identity *identity);
int mdp_device_identity_decommission(void);
int mdp_device_identity_get(struct mdp_device_identity *out);
bool mdp_device_identity_is_provisioned(void);
uint32_t mdp_device_identity_crc32(const struct mdp_device_identity *identity);

#ifdef __cplusplus
}
#endif

#endif /* MDP_DEVICE_IDENTITY_H_ */
