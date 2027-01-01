#include "opendrop/dns_sd.h"
#include <ctype.h>
#include <string.h>
#define DNS_TYPE_PTR 12u
#define DNS_TYPE_TXT 16u
#define DNS_TYPE_SRV 33u
#define DNS_CLASS_IN 1u
static uint16_t u16(const uint8_t *p){return (uint16_t)(((uint16_t)p[0]<<8)|p[1]);}
static int same(const char *a,const char *b){
 while(*a&&*b){if(tolower((unsigned char)*a)!=tolower((unsigned char)*b))return 0;a++;b++;}
 return *a==0&&*b==0;
}
/* Decode a possibly compressed name. *cursor advances only over the encoded
 * bytes at the original location, not over the pointed-to suffix. */
static od_dns_sd_status_t name_read(const uint8_t *p,size_t n,size_t *cursor,char *out,size_t cap){
 size_t pos=*cursor,used=0,consumed=0;int jumped=0;unsigned hops=0;
 if(pos>=n)return OD_DNS_SD_BAD_NAME;
 for(;;){
  uint8_t len;
  if(pos>=n||++hops>128u)return OD_DNS_SD_BAD_NAME;
  len=p[pos];
  if((len&0xC0u)==0xC0u){
   size_t target;
   if(pos+1>=n)return OD_DNS_SD_BAD_NAME;
   target=((size_t)(len&0x3Fu)<<8)|p[pos+1];
   if(target>=n)return OD_DNS_SD_BAD_NAME;
   if(!jumped)consumed+=2u;
   pos=target;jumped=1;continue;
  }
  if((len&0xC0u)!=0u)return OD_DNS_SD_BAD_NAME;
  pos++;
  if(!jumped)consumed++;
  if(len==0u)break;
  if(len>63u||pos+len>n)return OD_DNS_SD_BAD_NAME;
  if(used!=0u){if(used+1u>=cap)return OD_DNS_SD_LIMIT;out[used++]='.';}
  if(used+len>=cap||used+len>OD_DNS_SD_NAME_MAX)return OD_DNS_SD_LIMIT;
  memcpy(out+used,p+pos,len);used+=len;
  pos+=len;if(!jumped)consumed+=len;
 }
 if(used==0u||used>=cap)return OD_DNS_SD_BAD_NAME;
 out[used]='\0';*cursor=*cursor+consumed;return OD_DNS_SD_OK;
}
od_dns_sd_status_t od_dns_sd_parse_airdrop_response(const uint8_t *p,size_t n,od_dns_sd_airdrop_record_t *out){
 uint16_t qd,an,ns,ar;size_t pos=12u;uint32_t total,i;char owner[OD_DNS_SD_NAME_MAX+1u];
 od_dns_sd_airdrop_record_t r;int found_service=0;
 if(!p||!out)return OD_DNS_SD_INVALID_ARGUMENT;
 if(n<12u)return OD_DNS_SD_BAD_PACKET;
 if((u16(p+2)&0x8000u)==0u)return OD_DNS_SD_BAD_PACKET;
 qd=u16(p+4);an=u16(p+6);ns=u16(p+8);ar=u16(p+10);
 total=(uint32_t)an+(uint32_t)ns+(uint32_t)ar;
 if(total>4096u||qd>256u)return OD_DNS_SD_LIMIT;
 memset(&r,0,sizeof(r));
 for(i=0;i<qd;i++){
  od_dns_sd_status_t s=name_read(p,n,&pos,owner,sizeof(owner));if(s)return s;
  if(pos+4u>n)return OD_DNS_SD_BAD_PACKET;pos+=4u;
 }
 for(i=0;i<total;i++){
  uint16_t type,klass,rdlen;size_t rstart,rend;od_dns_sd_status_t s;
  s=name_read(p,n,&pos,owner,sizeof(owner));if(s)return s;
  if(pos+10u>n)return OD_DNS_SD_BAD_PACKET;
  type=u16(p+pos);klass=(uint16_t)(u16(p+pos+2)&0x7FFFu);rdlen=u16(p+pos+8);pos+=10u;
  rstart=pos;rend=pos+rdlen;if(rend>n)return OD_DNS_SD_BAD_PACKET;
  if(klass==DNS_CLASS_IN&&same(owner,"_airdrop._tcp.local.")&&type==DNS_TYPE_PTR){
   char instance[OD_DNS_SD_NAME_MAX+1u];size_t c=pos;
   s=name_read(p,n,&c,instance,sizeof(instance));if(s||c>rend)return OD_DNS_SD_BAD_NAME;
   if(!r.has_ptr){strcpy(r.instance,instance);r.has_ptr=1u;}
  }
  pos=rstart;
  if(klass==DNS_CLASS_IN&&r.has_ptr&&same(owner,r.instance)){
   if(type==DNS_TYPE_SRV&&rdlen>=7u&&!r.has_srv){
    size_t c=pos+6u;uint16_t port=u16(p+pos+4u);
    s=name_read(p,n,&c,r.target,sizeof(r.target));
    if(s||c>rend)return OD_DNS_SD_BAD_NAME;
    r.port=port;r.has_srv=1u;
   }else if(type==DNS_TYPE_TXT&&!r.has_txt){
    if(rdlen>OD_DNS_SD_TXT_MAX)return OD_DNS_SD_LIMIT;
    memcpy(r.txt,p+pos,rdlen);r.txt_length=rdlen;r.has_txt=1u;
   }
  }
  if(r.has_ptr)found_service=1;
  pos=rend;
 }
 if(!found_service)return OD_DNS_SD_NOT_FOUND;
 *out=r;return OD_DNS_SD_OK;
}
