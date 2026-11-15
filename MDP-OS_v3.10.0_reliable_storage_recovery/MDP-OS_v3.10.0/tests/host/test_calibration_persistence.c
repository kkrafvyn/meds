#include <assert.h>
#include <errno.h>
#include <string.h>
#include "mdp/mdp_calibration.h"

static struct mdp_calibration_record saved[4];
static bool present[4];
static int index_for(const char *id)
{ return strcmp(id, "ecg0") == 0 ? 0 : (strcmp(id, "ppg0") == 0 ? 1 : -1); }
static int load_record(void *ctx, const char *id, struct mdp_calibration_record *out)
{ (void)ctx; int i=index_for(id); if(i<0) return -ENOENT; if(!present[i]) return -ENOENT; *out=saved[i]; return 0; }
static int store_record(void *ctx, const struct mdp_calibration_record *r)
{ (void)ctx; int i=index_for(r->instance_id); if(i<0) return -ENOSPC; saved[i]=*r; present[i]=true; return 0; }
static const struct mdp_calibration_backend_ops ops={.load=load_record,.store_atomic=store_record};
static const struct mdp_calibration_backend backend={.ops=&ops,.context=NULL};
int main(void)
{
    struct mdp_calibration_record r={0}, out={0};
    assert(mdp_calibration_register_backend(&backend)==0);
    assert(mdp_calibration_register_backend(&backend)==-EALREADY);
    assert(mdp_calibration_load("ecg0",&out)==-ENOENT);
    r.schema_version=MDP_CALIBRATION_SCHEMA_VERSION;
    strcpy(r.instance_id,"ecg0"); r.revision=1U; r.scale_numerator=1;
    r.scale_denominator=1000U; r.raw_min=-2048; r.raw_max=2047;
    assert(mdp_calibration_commit(&r)==0);
    assert(mdp_calibration_load("ecg0",&out)==0);
    assert(out.crc32==mdp_calibration_crc32(&out));
    assert(mdp_calibration_load("ppg0",&out)==-ENOENT);
    saved[0].offset++;
    assert(mdp_calibration_load("ecg0",&out)==-EBADMSG);
    return 0;
}
