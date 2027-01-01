#include "opendrop/bplist.h"
#include <limits.h>
#include <string.h>
typedef struct parser {
 const uint8_t *p; size_t n; uint64_t objects, top, table;
 uint8_t ref_size, off_size;
} parser;
static uint64_t be(const uint8_t *p,size_t n) {
 uint64_t v=0; size_t i; for(i=0;i<n;i++) v=(v<<8)|p[i]; return v;
}
static int range(size_t n,uint64_t off,uint64_t len) {
 return off<=n && len<=(uint64_t)n-off;
}
static od_bplist_status_t object_offset(const parser *x,uint64_t id,uint64_t *off) {
 uint64_t pos,v;
 if(id>=x->objects || id>UINT64_MAX/x->off_size) return OD_BPLIST_BAD_OFFSET;
 pos=x->table+id*x->off_size;
 if(!range(x->n,pos,x->off_size)) return OD_BPLIST_BAD_OFFSET;
 v=be(x->p+(size_t)pos,x->off_size);
 if(!range(x->n,v,1) || v>=x->table) return OD_BPLIST_BAD_OFFSET;
 *off=v; return OD_BPLIST_OK;
}
static od_bplist_status_t length_at(const parser *x,uint64_t *pos,
 uint8_t low,uint64_t *len) {
 uint8_t marker; uint8_t pow;
 if(!range(x->n,*pos,1)) return OD_BPLIST_BAD_OBJECT;
 marker=x->p[(size_t)(*pos)++];
 if((marker>>4)!=1 || (marker&15)>3) return OD_BPLIST_BAD_OBJECT;
 pow=(uint8_t)(marker&15);
 if(!range(x->n,*pos,(uint64_t)1u<<pow)) return OD_BPLIST_BAD_OBJECT;
 *len=be(x->p+(size_t)*pos,(size_t)1u<<pow);
 *pos+=(uint64_t)1u<<pow; (void)low;
 return OD_BPLIST_OK;
}
static od_bplist_status_t string_obj(const parser *x,uint64_t id,
 char *out,size_t cap) {
 uint64_t off,pos,len,i; uint8_t marker,kind; od_bplist_status_t s;
 s=object_offset(x,id,&off); if(s) return s;
 pos=off; marker=x->p[(size_t)pos++]; kind=(uint8_t)(marker>>4);
 if(kind!=5 && kind!=6) return OD_BPLIST_BAD_OBJECT;
 len=marker&15;
 if(len==15) { s=length_at(x,&pos,15,&len); if(s) return s; }
 if(len>=cap || len>OD_BPLIST_MAX_STRING) return OD_BPLIST_LIMIT;
 if(kind==5) {
  if(!range(x->n,pos,len) || pos+len>x->table) return OD_BPLIST_BAD_OBJECT;
  for(i=0;i<len;i++) { uint8_t c=x->p[(size_t)(pos+i)]; if(c==0 || c>=128) return OD_BPLIST_UNSUPPORTED; out[i]=(char)c; }
 } else {
  if(len>UINT64_MAX/2 || !range(x->n,pos,len*2) || pos+len*2>x->table) return OD_BPLIST_BAD_OBJECT;
  for(i=0;i<len;i++) { uint16_t c=(uint16_t)be(x->p+(size_t)(pos+i*2),2); if(c==0 || c>=128) return OD_BPLIST_UNSUPPORTED; out[i]=(char)c; }
 }
 out[(size_t)len]='\0'; return OD_BPLIST_OK;
}
static od_bplist_status_t value_obj(const parser *x,uint64_t id,od_bplist_value_t *v) {
 uint64_t off,pos,len,val; uint8_t m,k; od_bplist_status_t s;
 s=object_offset(x,id,&off); if(s) return s;
 pos=off; m=x->p[(size_t)pos++]; k=(uint8_t)(m>>4); memset(v,0,sizeof(*v));
 if(k==0) { if((m&15)==0) v->type=OD_BPLIST_NULL; else if((m&15)==8 || (m&15)==9) {v->type=OD_BPLIST_BOOL;v->boolean=(m&15)==9;} else return OD_BPLIST_UNSUPPORTED; return OD_BPLIST_OK; }
 if(k==1) { unsigned int bytes=1u<<(m&15); if(bytes>8 || !range(x->n,pos,bytes) || pos+bytes>x->table) return OD_BPLIST_BAD_OBJECT; val=be(x->p+(size_t)pos,bytes); if(bytes<8 && (val&(UINT64_C(1)<<(bytes*8-1)))) val|=(~UINT64_C(0))<<(bytes*8); v->integer=(int64_t)val; v->type=OD_BPLIST_INTEGER; return OD_BPLIST_OK; }
 if(k==4 || k==5 || k==6) {
  len=m&15; if(len==15) {s=length_at(x,&pos,15,&len);if(s)return s;}
  if(len>OD_BPLIST_MAX_STRING || (k==6 && len>UINT64_MAX/2)) return OD_BPLIST_LIMIT;
  val=(k==6)?len*2:len; if(!range(x->n,pos,val)||pos+val>x->table) return OD_BPLIST_BAD_OBJECT;
  v->type=(k==4)?OD_BPLIST_DATA:OD_BPLIST_STRING; v->bytes=x->p+(size_t)pos; v->length=(size_t)len; return OD_BPLIST_OK;
 }
 return OD_BPLIST_UNSUPPORTED;
}
od_bplist_status_t od_bplist_visit_dictionary(const uint8_t *input,size_t n,
 od_bplist_dict_visitor visitor,void *context) {
 parser x; uint64_t count,top,table,i,keys,vals,ko,vo; size_t j;
 uint8_t os,rs; char key[OD_BPLIST_MAX_STRING+1u]; od_bplist_value_t value;
 od_bplist_status_t s;
 if(!input||!visitor) return OD_BPLIST_INVALID_ARGUMENT;
 if(n<40 || memcmp(input,"bplist00",8)!=0) return OD_BPLIST_BAD_HEADER;
 x.p=input;x.n=n;
 os=input[n-26];rs=input[n-25];count=be(input+n-24,8);top=be(input+n-16,8);table=be(input+n-8,8);
 if(os==0||os>8||rs==0||rs>8||count==0||count>OD_BPLIST_MAX_OBJECTS||top>=count||table>=n-32) return OD_BPLIST_BAD_TRAILER;
 if(count>UINT64_MAX/os || !range(n,table,count*os) || table+count*os>n-32) return OD_BPLIST_BAD_TRAILER;
 x.objects=count;x.top=top;x.table=table;x.off_size=os;x.ref_size=rs;
 s=object_offset(&x,top,&ko);if(s)return s;
 if((input[(size_t)ko]>>4)!=13) return OD_BPLIST_BAD_OBJECT;
 { uint8_t m=input[(size_t)ko]; uint64_t p=ko+1; count=m&15; if(count==15){s=length_at(&x,&p,15,&count);if(s)return s;} if(count>OD_BPLIST_MAX_OBJECTS/2) return OD_BPLIST_LIMIT; if(count>UINT64_MAX/(2u*rs)||!range(n,p,count*2u*rs)||p+count*2u*rs>x.table)return OD_BPLIST_BAD_OBJECT; keys=p;vals=p+count*rs; }
 for(i=0;i<count;i++) {
  ko=be(input+(size_t)(keys+i*rs),rs); vo=be(input+(size_t)(vals+i*rs),rs);
  s=string_obj(&x,ko,key,sizeof(key));if(s)return s;
  s=value_obj(&x,vo,&value);if(s)return s;
  if(visitor(key,&value,context)!=0)return OD_BPLIST_CALLBACK;
 }
 for(j=0;j<sizeof(key);j++) key[j]=0;
 return OD_BPLIST_OK;
}
