#ifndef MDP_SAFETY_RUNTIME_H_
#define MDP_SAFETY_RUNTIME_H_

#ifdef __cplusplus
extern "C" {
#endif

/* Starts the periodic safety/alarm supervisor. Optional board devices are
 * discovered only through explicit Devicetree aliases documented below. */
int mdp_safety_runtime_init(void);
/* Call from the application thread only after it has completed a healthy loop
 * iteration. This heartbeat is the permission input for watchdog feeding. */
int mdp_safety_runtime_application_heartbeat(void);

#ifdef __cplusplus
}
#endif
#endif /* MDP_SAFETY_RUNTIME_H_ */
