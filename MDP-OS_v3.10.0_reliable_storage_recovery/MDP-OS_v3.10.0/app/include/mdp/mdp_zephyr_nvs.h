#ifndef MDP_ZEPHYR_NVS_H_
#define MDP_ZEPHYR_NVS_H_

#include <stdbool.h>
#include <stddef.h>
#include "mdp/mdp_config.h"
#include "mdp/mdp_storage.h"
#include "mdp/mdp_connectivity.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Uses the Devicetree fixed-partition node label `storage_partition`.
 * Enable CONFIG_MDP_NVS_BACKEND and provide a board-validated flash partition. */
int mdp_zephyr_nvs_init(void);
int mdp_zephyr_nvs_register_storage(void);
int mdp_zephyr_nvs_register_config(void);
int mdp_zephyr_nvs_register_calibration(void);
int mdp_zephyr_nvs_register_net_outbox(void);
bool mdp_zephyr_nvs_is_ready(void);
int mdp_zephyr_nvs_wifi_config_save(const void *data, size_t length);
int mdp_zephyr_nvs_wifi_config_load(void *data, size_t length);

#ifdef __cplusplus
}
#endif
#endif
