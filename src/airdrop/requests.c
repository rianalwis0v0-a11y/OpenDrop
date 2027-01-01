#include "opendrop/airdrop_requests.h"
#include <string.h>
typedef struct ctx { od_airdrop_request_info_t *out; od_airdrop_request_status_t status; } ctx;
static int copy_value(char *dst,size_t cap,const od_bplist_value_t *v){
 if(v->type!=OD_BPLIST_STRING||v->length==0||v->length>=cap||!v->bytes)return -1;
 if (memchr(v->bytes,0,v->length)) return -1;\n memcpy(dst,v->bytes,v->length); dst[v->length]=0; return 0;
}
static int visit(const char *key,const od_bplist_value_t *v,void *opaque){
 ctx *c=(ctx *)opaque;od_airdrop_request_info_t *o=c->out;int r=0;
 if(strcmp(key,"SenderID")==0){r=copy_value(o->sender_id,sizeof(o->sender_id),v);if(!r)o->has_sender_id=1;}
 else if(strcmp(key,"SenderComputerName")==0){r=copy_value(o->sender_computer,sizeof(o->sender_computer),v);if(!r)o->has_sender_computer=1;}
 else if(strcmp(key,"SenderModelName")==0){r=copy_value(o->sender_model,sizeof(o->sender_model),v);if(!r)o->has_sender_model=1;}
 if(r){c->status=OD_AIRDROP_REQUEST_BAD_VALUE;return 1;}return 0;
}
od_airdrop_request_status_t od_airdrop_parse_request_plist(const uint8_t *d,size_t n,od_airdrop_request_info_t *o){
 ctx c;od_bplist_status_t s;if(!d||!o)return OD_AIRDROP_REQUEST_INVALID;memset(o,0,sizeof(*o));c.out=o;c.status=OD_AIRDROP_REQUEST_OK;
 s=od_bplist_visit_dictionary(d,n,visit,&c);if(s==OD_BPLIST_CALLBACK)return c.status;
 if(s==OD_BPLIST_UNSUPPORTED)return OD_AIRDROP_REQUEST_UNSUPPORTED;
 return s==OD_BPLIST_OK?OD_AIRDROP_REQUEST_OK:OD_AIRDROP_REQUEST_INVALID;
}
