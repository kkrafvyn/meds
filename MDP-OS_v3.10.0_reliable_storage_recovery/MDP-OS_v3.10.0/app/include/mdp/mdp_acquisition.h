#ifndef MDP_ACQUISITION_H_
#define MDP_ACQUISITION_H_
#include <stdbool.h>
#include <stdint.h>
#include "mdp/mdp_calibration.h"
#include "mdp/mdp_sensor.h"
#ifdef __cplusplus
extern "C" {
#endif
enum mdp_acquisition_flag { MDP_ACQ_FLAG_NONE=0U, MDP_ACQ_FLAG_GAP=1U<<0, MDP_ACQ_FLAG_LEAD_OFF=1U<<1, MDP_ACQ_FLAG_SATURATED=1U<<2, MDP_ACQ_FLAG_UNCALIBRATED=1U<<3, MDP_ACQ_FLAG_OUT_OF_RANGE=1U<<4 };
struct mdp_acquisition_input { int32_t raw; uint32_t sequence; uint64_t timestamp_us; bool lead_off; bool saturated; };
struct mdp_acquisition_output { int32_t physical; uint32_t sequence; uint64_t timestamp_us; enum mdp_unit unit; enum mdp_quality quality; uint32_t flags; };
struct mdp_acquisition_context { uint32_t last_sequence; bool sequence_valid; bool calibration_valid; struct mdp_calibration_record calibration; enum mdp_unit output_unit; int32_t physical_min; int32_t physical_max; };
int mdp_acquisition_init(struct mdp_acquisition_context *ctx, const struct mdp_calibration_record *cal, enum mdp_unit unit, int32_t physical_min, int32_t physical_max);
int mdp_acquisition_process(struct mdp_acquisition_context *ctx, const struct mdp_acquisition_input *in, struct mdp_acquisition_output *out);
void mdp_acquisition_reset_sequence(struct mdp_acquisition_context *ctx);
#ifdef __cplusplus
}
#endif
#endif
