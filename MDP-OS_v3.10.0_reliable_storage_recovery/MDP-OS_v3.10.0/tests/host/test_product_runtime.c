#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "mdp/mdp_product_runtime.h"
#include "mdp/mdp_config.h"
int64_t mdp_test_uptime_ms;
static bool fail_save,fail_commit;static unsigned aborted;
static struct mdp_runtime_config saved;
static int load(void *c,struct mdp_runtime_config *v){(void)c;(void)v;return -ENOENT;}
static int save(void *c,const struct mdp_runtime_config *v){(void)c;if(fail_save)return -EIO;saved=*v;return 0;}
static int prepare(const struct mdp_product_manifest *m){(void)m;return 0;}
static int commit(const struct mdp_product_manifest *m){(void)m;return fail_commit?-EIO:0;}
static void abort_pipeline(void){aborted++;}
static const struct mdp_capability_requirement req1[]={{.role="temperature",.unit="Cel",.driver_id="bench-temp",.maximum_age_ms=1000,.channels=1,.calibration_required=true}};
static const struct mdp_capability_requirement req2[]={{.role="weight",.unit="kg",.driver_id="bench-scale",.maximum_age_ms=1000,.channels=1,.calibration_required=true}};
static const struct mdp_device_profile profile1={.product_id="ENG-TEMP",.product_name="Temperature bench fixture",.intended_use_class=MDP_USE_CLASS_ENGINEERING};
static const struct mdp_device_profile profile2={.product_id="ENG-SCALE",.product_name="Scale bench fixture",.intended_use_class=MDP_USE_CLASS_ENGINEERING};
static const struct mdp_product_manifest fixture1={.schema=1,.pipeline_id="bench",.id="ENG-TEMP",.profile=&profile1,.name="Temperature bench fixture",.revision="test",.board_id="TEST-BOARD",.use_class=MDP_USE_CLASS_ENGINEERING,.layout=MDP_UI_LAYOUT_ENGINEERING,.requirements=req1,.requirement_count=1,.specifications_complete=true,.minimum_ram_bytes=1024};
static const struct mdp_product_manifest fixture2={.schema=1,.pipeline_id="bench",.id="ENG-SCALE",.profile=&profile2,.name="Scale bench fixture",.revision="test",.board_id="TEST-BOARD",.use_class=MDP_USE_CLASS_ENGINEERING,.layout=MDP_UI_LAYOUT_ENGINEERING,.requirements=req2,.requirement_count=1,.specifications_complete=true,.minimum_ram_bytes=1024};
int main(void)
{
 struct mdp_config_backend_ops ops={load,save};struct mdp_config_backend be={&ops,NULL};
 assert(mdp_config_register_backend(&be)==0);assert(mdp_config_init()==0);mdp_product_runtime_reset();
 assert(mdp_product_manifest_count()==78);assert(mdp_product_manifest_at(78)==NULL);
 assert(mdp_product_test_add_manifest(&fixture1)==0);assert(mdp_product_test_add_manifest(&fixture2)==0);
 struct mdp_product_pipeline hooks={prepare,commit,abort_pipeline};assert(mdp_product_register_pipeline(&hooks)==0);
 assert(mdp_product_bind_hardware("TEST-BOARD",4096,true,false)==0);
 struct mdp_product_resolution result;
 for(size_t i=0;i<78;i++){const struct mdp_product_manifest *m=mdp_product_manifest_at(i);assert(m&&m->requirement_count);assert(mdp_product_preview(m->id,&result)==-EAGAIN);assert(result.blocks&MDP_PRODUCT_BLOCK_SPECIFICATIONS);}
 assert(mdp_product_preview("ENG-TEMP",&result)==-EAGAIN);assert(result.blocks&MDP_PRODUCT_BLOCK_MISSING);
 struct mdp_module_capability temp={.instance="temp-0",.role="temperature",.unit="Cel",.driver_id="bench-temp",.channels=1,.recognized=true,.driver_ready=true,.calibration_valid=true};
 struct mdp_module_capability scale={.instance="scale-0",.role="weight",.unit="kg",.driver_id="bench-scale",.channels=1,.recognized=true,.driver_ready=true,.calibration_valid=true};
 assert(mdp_product_publish_capability(&temp)==0);assert(mdp_product_publish_capability(&scale)==0);
 assert(mdp_product_activate("ENG-TEMP",false)==-EACCES);assert(mdp_product_activate("ENG-TEMP",true)==0);
 assert(mdp_product_engineering_ready());assert(!strcmp(saved.selected_product_id,"ENG-TEMP"));
 assert(mdp_product_set_session_active(true)==0);assert(mdp_product_activate("ENG-SCALE",true)==-EBUSY);assert(mdp_product_set_session_active(false)==0);
 fail_save=true;assert(mdp_product_activate("ENG-SCALE",true)==-EIO);assert(!strcmp(mdp_product_selected_manifest()->id,"ENG-TEMP"));assert(!strcmp(saved.selected_product_id,"ENG-TEMP"));assert(!mdp_product_engineering_ready());fail_save=false;
 assert(mdp_product_activate("ENG-SCALE",true)==0);assert(!strcmp(mdp_product_selected_profile()->product_id,"ENG-SCALE"));assert(mdp_product_engineering_ready());
 mdp_test_uptime_ms=1001;assert(!mdp_product_engineering_ready());assert(aborted>0);
 scale.simulated=true;assert(mdp_product_publish_capability(&scale)==0);assert(mdp_product_preview("ENG-SCALE",&result)==-EAGAIN);
 scale.simulated=false;scale.calibration_valid=false;assert(mdp_product_publish_capability(&scale)==0);assert(mdp_product_preview("ENG-SCALE",&result)==-EAGAIN);assert(result.blocks&MDP_PRODUCT_BLOCK_CALIBRATION);
 scale.calibration_valid=true;assert(mdp_product_publish_capability(&scale)==0);fail_commit=true;assert(mdp_product_activate("ENG-SCALE",true)==-EIO);assert(!mdp_product_engineering_ready());fail_commit=false;
 assert(mdp_product_activate("ENG-SCALE",true)==0);assert(mdp_product_remove_capability("scale-0")==0);assert(!mdp_product_engineering_ready());
 assert(mdp_product_restore_selection("MDP-P01")==0);assert(!mdp_product_engineering_ready());assert(!strcmp(mdp_product_selected_profile()->product_id,"MDP-P01"));
 puts("product runtime: PASS (engineering fixtures; catalogue devices remain blocked)");return 0;
}
