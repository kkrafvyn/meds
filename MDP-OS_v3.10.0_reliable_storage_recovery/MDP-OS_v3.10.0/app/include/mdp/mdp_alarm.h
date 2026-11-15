#ifndef MDP_ALARM_H_
#define MDP_ALARM_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CONFIG_MDP_ALARM_MAX
#define CONFIG_MDP_ALARM_MAX 16U
#endif

enum mdp_alarm_priority {
    MDP_ALARM_PRIORITY_INFO = 0,
    MDP_ALARM_PRIORITY_LOW,
    MDP_ALARM_PRIORITY_MEDIUM,
    MDP_ALARM_PRIORITY_HIGH,
    MDP_ALARM_PRIORITY_CRITICAL
};

struct mdp_alarm_definition {
    uint32_t id;
    const char *name;
    enum mdp_alarm_priority priority;
    bool latch_until_manual_clear;
    bool audible_until_acknowledged;
    bool silence_allowed;
    uint32_t max_silence_ms;
};

struct mdp_alarm_status {
    uint32_t id;
    enum mdp_alarm_priority priority;
    bool condition_active;
    bool active;
    bool acknowledged;
    bool silenced;
    int32_t source_value;
    uint64_t raised_at_ms;
    uint64_t changed_at_ms;
    uint64_t silence_until_ms;
};

/* Board callbacks must be bounded, non-blocking and must not call MDP alarm APIs. */
struct mdp_alarm_output_ops {
    int (*set_visual)(void *context, bool active, enum mdp_alarm_priority highest_priority);
    int (*set_audible)(void *context, bool active);
};

int mdp_alarm_init(const struct mdp_alarm_output_ops *outputs, void *output_context);
int mdp_alarm_register(const struct mdp_alarm_definition *definition);
int mdp_alarm_set_condition(uint32_t id, bool active, int32_t source_value,
                            uint64_t monotonic_now_ms);
int mdp_alarm_acknowledge(uint32_t id, uint64_t monotonic_now_ms);
int mdp_alarm_silence(uint32_t id, uint32_t duration_ms, uint64_t monotonic_now_ms);
int mdp_alarm_clear(uint32_t id, uint64_t monotonic_now_ms);
int mdp_alarm_poll(uint64_t monotonic_now_ms);
int mdp_alarm_get_status(uint32_t id, struct mdp_alarm_status *status);
size_t mdp_alarm_count(void);
bool mdp_alarm_outputs_ready(void);
/* Most recent error returned by the independent visual/audible output drivers.
 * A non-zero value means the alarm output path needs service. */
int mdp_alarm_output_error_get(void);

#ifdef __cplusplus
}
#endif

#endif /* MDP_ALARM_H_ */
