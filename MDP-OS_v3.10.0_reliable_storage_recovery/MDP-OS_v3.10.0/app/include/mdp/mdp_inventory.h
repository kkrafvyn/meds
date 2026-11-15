#ifndef MDP_INVENTORY_H_
#define MDP_INVENTORY_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MDP_INVENTORY_MAX_ENTRIES 64U
#define MDP_INVENTORY_ID_MAX 48U
#define MDP_INVENTORY_NAME_MAX 48U

enum mdp_inventory_kind {
    MDP_INVENTORY_SENSOR = 0,
    MDP_INVENTORY_MODULE,
    MDP_INVENTORY_GPIO,
    MDP_INVENTORY_CLIENT
};

enum mdp_inventory_state {
    MDP_INVENTORY_UNKNOWN = 0,
    MDP_INVENTORY_PRESENT_READY,
    MDP_INVENTORY_PRESENT_UNCONFIGURED,
    MDP_INVENTORY_PRESENT_FAULT,
    MDP_INVENTORY_NOT_RESPONDING,
    MDP_INVENTORY_DISCONNECTED,
    MDP_INVENTORY_RESERVED,
    MDP_INVENTORY_CONFLICT,
    MDP_INVENTORY_CONNECTED
};

struct mdp_inventory_entry {
    enum mdp_inventory_kind kind;
    enum mdp_inventory_state state;
    char id[MDP_INVENTORY_ID_MAX];
    char name[MDP_INVENTORY_NAME_MAX];
    char detail[64];
    int32_t level; /* GPIO level when kind==GPIO, else 0 */
    uint32_t last_change_ms;
    bool required;
};

struct mdp_gpio_inventory_entry {
    uint16_t pin_number;
    char name[MDP_INVENTORY_NAME_MAX];
    char role[24];
    int32_t level;
    bool reserved;
    bool conflict;
    uint32_t last_change_ms;
};

int mdp_inventory_init(void);
int mdp_inventory_rescan(void);
size_t mdp_inventory_count(void);
int mdp_inventory_get(size_t index, struct mdp_inventory_entry *out);
size_t mdp_inventory_gpio_count(void);
int mdp_inventory_gpio_get(size_t index, struct mdp_gpio_inventory_entry *out);
const char *mdp_inventory_state_name(enum mdp_inventory_state state);
const char *mdp_inventory_kind_name(enum mdp_inventory_kind kind);

#ifdef __cplusplus
}
#endif

#endif /* MDP_INVENTORY_H_ */
