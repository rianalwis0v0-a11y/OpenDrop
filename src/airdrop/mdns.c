#include "opendrop/mdns.h"
#include <string.h>
od_dns_sd_status_t od_mdns_build_airdrop_query(uint8_t *out,size_t cap,size_t *written){
 static const uint8_t q[]={0,0,0,0,0,1,0,0,0,0,0,0,
 8,'_','a','i','r','d','r','o','p',4,'_','t','c','p',5,'l','o','c','a','l',0,
 0,12,0,1};
 if(!out||!written)return OD_DNS_SD_INVALID_ARGUMENT;
 if(cap<sizeof(q))return OD_DNS_SD_LIMIT;
 memcpy(out,q,sizeof(q));*written=sizeof(q);return OD_DNS_SD_OK;
}
