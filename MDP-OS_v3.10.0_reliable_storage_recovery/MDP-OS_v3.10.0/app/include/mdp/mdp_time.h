#ifndef MDP_TIME_H_
#define MDP_TIME_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum mdp_time_source {
    MDP_TIME_SOURCE_NONE = 0,
    MDP_TIME_SOURCE_RTC,
    MDP_TIME_SOURCE_NETWORK
};

struct mdp_time_status {
    bool wall_clock_valid;
    enum mdp_time_source source;
    uint64_t monotonic_at_sync_ms;
    uint64_t epoch_at_sync_ms;
};

int mdp_time_init(void);
uint64_t mdp_time_monotonic_ms(void);
int mdp_time_set_wall_clock(uint64_t epoch_ms, enum mdp_time_source source);
int mdp_time_get_wall_clock(uint64_t *epoch_ms, enum mdp_time_source *source);
int mdp_time_get_status(struct mdp_time_status *status);

#ifdef __cplusplus
}
#endif

#endif /* MDP_TIME_H_ */
