#ifndef MDP_ALARM_SUPERVISOR_H_
#define MDP_ALARM_SUPERVISOR_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Secondary alarm-path supervisor. The board implementation MUST route this
 * output through a physically separate alarm path if hardware independence is
 * required. A second GPIO on the same MCU is only a redundant output, not an
 * independent safety controller.
 */
enum mdp_alarm_supervisor_fault {
    MDP_ALARM_SUPERVISOR_FAULT_NONE = 0,
    MDP_ALARM_SUPERVISOR_FAULT_HEARTBEAT,
    MDP_ALARM_SUPERVISOR_FAULT_PRIMARY_OUTPUT,
    MDP_ALARM_SUPERVISOR_FAULT_FEEDBACK,
};

struct mdp_alarm_supervisor_ops {
    /* Must be bounded/non-blocking. Assert a dedicated fallback annunciator. */
    int (*set_fallback)(void *context, bool active,
                       enum mdp_alarm_supervisor_fault reason);
    /* Optional feedback from the secondary annunciator/output circuit. */
    int (*feedback_ok)(void *context, bool *ok);
};

struct mdp_alarm_supervisor_status {
    bool initialized;
    bool heartbeat_seen;
    bool fault_latched;
    bool fallback_asserted;
    uint64_t last_heartbeat_ms;
    uint32_t heartbeat_timeout_ms;
    enum mdp_alarm_supervisor_fault fault;
    int last_output_error;
};

int mdp_alarm_supervisor_init(const struct mdp_alarm_supervisor_ops *ops,
                              void *context, uint32_t heartbeat_timeout_ms);
int mdp_alarm_supervisor_heartbeat(uint64_t monotonic_now_ms);
/* Call periodically from a supervisor thread, passing mdp_alarm_output_error_get(). */
int mdp_alarm_supervisor_poll(uint64_t monotonic_now_ms,
                              int primary_output_error);
/* Faults are latched. Recovery requires healthy primary output, fresh heartbeat,
 * positive secondary feedback (when supplied), and successful fallback release. */
int mdp_alarm_supervisor_recover(uint64_t monotonic_now_ms,
                                 int primary_output_error);
int mdp_alarm_supervisor_get_status(struct mdp_alarm_supervisor_status *status);

#ifdef __cplusplus
}
#endif
#endif /* MDP_ALARM_SUPERVISOR_H_ */
