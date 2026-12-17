#ifndef MDP_POWER_H_
#define MDP_POWER_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* S11 PWR-001…006 — PMIC / fuel-gauge / brownout policy (docs-first stub). */

enum mdp_power_state {
    MDP_POWER_STATE_UNKNOWN = 0,
    MDP_POWER_STATE_RUN,
    MDP_POWER_STATE_IDLE,
    MDP_POWER_STATE_SUSPEND,
    MDP_POWER_STATE_SAFE_SHUTDOWN
};

struct mdp_power_status {
    enum mdp_power_state state;
    bool brownout_detected;
    bool battery_present;
    bool battery_state_known;
    bool input_telemetry_valid;
    int32_t input_bus_mv;
    int32_t input_current_ma;
    uint64_t input_captured_ms;
    uint8_t battery_percent;
    int16_t battery_mv;
};

int mdp_power_get_status(struct mdp_power_status *out);
int mdp_power_request_state(enum mdp_power_state state);
int mdp_power_set_input_telemetry(bool valid, int32_t bus_mv, int32_t current_ma, uint64_t captured_ms);
int mdp_bmon_poll(void);
int mdp_power_set_battery(bool present, uint8_t percent, int16_t mv);
int mdp_power_note_brownout(bool active);
void mdp_power_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_POWER_H_ */
