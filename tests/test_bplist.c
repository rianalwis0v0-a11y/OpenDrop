#include "opendrop/bplist.h"
#include <assert.h>
#include <string.h>
typedef struct seen { int count; } seen;
static int visit(const char *key,const od_bplist_value_t *v,void *ctx) {
 seen *s=(seen *)ctx; s->count++;
 if(strcmp(key,"URL")==0) {assert(v->type==OD_BPLIST_STRING);assert(v->length==8);assert(memcmp(v->bytes,"https://",8)==0);}
 else if(strcmp(key,"Flags")==0) {assert(v->type==OD_BPLIST_INTEGER);assert(v->integer==7);}
 else return 1;
 return 0;
}
int main(void) {
 /* bplist00: { URL: "https://", Flags: 7 } */
 const unsigned char p[]={
 'b','p','l','i','s','t','0','0',
 0xD2,0x01,0x03,0x02,0x04,
 0x58,'U','R','L',0x55,'F','l','a','g','s',
 0x58,'h','t','t','p','s',':','/',
 '/',0x10,0x07,
 0x01,0x02,0x03,0x04,0x05,
 0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,
 0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,
 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x10
 };
 seen s={0};
 assert(od_bplist_visit_dictionary(p,sizeof(p),visit,&s)==OD_BPLIST_OK);
 assert(s.count==2);
 assert(od_bplist_visit_dictionary(p,7,visit,&s)==OD_BPLIST_BAD_HEADER);
 return 0;
}
