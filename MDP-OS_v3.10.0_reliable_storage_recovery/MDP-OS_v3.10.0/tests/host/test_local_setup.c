#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "mdp/mdp_setup.h"
#include "mdp/mdp_portal_codec.h"
int64_t mdp_test_uptime_ms;
static int random_bytes(uint8_t *out,size_t size){for(size_t i=0;i<size;i++)out[i]=(uint8_t)i;return 0;}
static void authorization(void)
{
 mdp_setup_close();mdp_test_uptime_ms=1000;
 assert(mdp_setup_open(false,30)==-EACCES);assert(!mdp_setup_active());
 assert(mdp_setup_open(true,30)==-ENOTSUP);
 assert(mdp_setup_register_entropy(random_bytes)==0);
 assert(mdp_setup_open(true,29)==-EINVAL);assert(mdp_setup_open(true,30)==0);
 assert(mdp_setup_open(true,30)==-EBUSY);
 struct mdp_setup_secrets s;assert(mdp_setup_get_local_secrets(&s)==0);
 assert(strlen(s.ap_password)==32 && strlen(s.bearer)==64);
 assert(mdp_setup_authorize(s.bearer));s.bearer[0]='x';assert(!mdp_setup_authorize(s.bearer));
 mdp_test_uptime_ms=31000;assert(!mdp_setup_active());assert(mdp_setup_get_local_secrets(&s)==-EACCES);assert(s.bearer[0]==0);
}
static void framing(void)
{
 const char *request="POST /api/config HTTP/1.1\r\nHost: local\r\nContent-Length: 2\r\n\r\n{}";
 size_t expected=0;assert(mdp_portal_frame_size(request,12,2048,&expected)==-EAGAIN);
 assert(mdp_portal_frame_size(request,strlen(request)-1,2048,&expected)==0);assert(expected==strlen(request));
 struct mdp_portal_request out;assert(mdp_portal_request_decode(request,strlen(request)-1,&out)==-EAGAIN);
 assert(mdp_portal_request_decode(request,strlen(request),&out)==0);assert(!strcmp(out.method,"POST"));assert(out.body_length==2);
 const char *dup="POST / HTTP/1.1\r\nContent-Length: 0\r\nContent-Length: 0\r\n\r\n";
 assert(mdp_portal_frame_size(dup,strlen(dup),2048,&expected)==-EINVAL);
 const char *chunk="POST / HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n";
 assert(mdp_portal_frame_size(chunk,strlen(chunk),2048,&expected)==-ENOTSUP);
 const char *huge="POST / HTTP/1.1\r\nContent-Length: 2048\r\n\r\n";
 assert(mdp_portal_frame_size(huge,strlen(huge),2048,&expected)==-EMSGSIZE);
}
static void json(void)
{
 struct mdp_portal_wifi_form out;
 const char *form="{\"password\":\"12345678\",\"ssid\":\"Ward \\u00e9 \\\"A\\\"\",\"open_network\":false}";
 assert(mdp_portal_wifi_decode(form,strlen(form),&out)==0);assert(!strcmp(out.ssid,"Ward \xc3\xa9 \"A\""));
 const char *dup="{\"ssid\":\"a\",\"ssid\":\"b\"}";assert(mdp_portal_wifi_decode(dup,strlen(dup),&out)==-EINVAL);
 const char *bad="{\"ssid\":\"unterminated}";assert(mdp_portal_wifi_decode(bad,strlen(bad),&out)==-EINVAL);
 const char *nul="{\"ssid\":\"a\\u0000b\"}";assert(mdp_portal_wifi_decode(nul,strlen(nul),&out)==-EINVAL);
 const char *unknown="{\"ssid\":\"a\",\"extra\":true}";assert(mdp_portal_wifi_decode(unknown,strlen(unknown),&out)==-EINVAL);
 char output[64]={0};struct mdp_json_writer w={output,sizeof(output),0,0};mdp_json_string(&w,"A\"\\\n");
 assert(!w.error && !strcmp(output,"\"A\\\"\\\\\\u000a\""));
 char small[2];struct mdp_json_writer short_w={small,sizeof(small),0,0};mdp_json_string(&short_w,"long");assert(short_w.error==-ENOSPC);
}
int main(void){authorization();framing();json();puts("local setup: PASS");return 0;}
