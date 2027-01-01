#include "opendrop/mdns.h"
#include <assert.h>
#include <string.h>
int main(void){uint8_t b[128];size_t n=0;
 assert(od_mdns_build_airdrop_query(b,sizeof(b),&n)==OD_DNS_SD_OK);
 assert(n==34u);assert(b[4]==0&&b[5]==1);assert(memcmp(b+12,"\x08_airdrop\x04_tcp\x05local",21)==0);
 assert(od_mdns_build_airdrop_query(b,2,&n)==OD_DNS_SD_LIMIT);
 return 0;}
