#include "opendrop/dns_sd.h"
#include <assert.h>
#include <string.h>
int main(void){
 const uint8_t p[]={
 0x00,0x01,0x84,0x00,0,0,0,3,0,0,0,0,
 0x09,'_','a','i','r','d','r','o','p',0x04,'_','t','c','p',0x05,'l','o','c','a','l',0,
 0,12,0,1,0,0,0,120,0,37,
 0x0C,'A','B','C','D','E','F','0','1','2','3','4','5',
 0x09,'_','a','i','r','d','r','o','p',0x04,'_','t','c','p',0x05,'l','o','c','a','l',0,
 0xC0,0x2B,0,33,0,1,0,0,0,120,0,17,
 0,0,0,0,0x22,0x13,4,'h','o','s','t',5,'l','o','c','a','l',0,
 0xC0,0x2B,0,16,0,1,0,0,0,120,0,9,
 8,'f','l','a','g','s','=','1','0'
 };
 od_dns_sd_airdrop_record_t r;
 assert(od_dns_sd_parse_airdrop_response(p,sizeof(p),&r)==OD_DNS_SD_OK);
 assert(strcmp(r.instance,"ABCDEF012345._airdrop._tcp.local")==0);
 assert(strcmp(r.target,"host.local")==0);
 assert(r.port==8723u&&r.has_ptr&&r.has_srv&&r.has_txt);
 assert(r.txt_length==9u&&memcmp(r.txt+1,"flags=10",8)==0);
 assert(od_dns_sd_parse_airdrop_response(p,8,&r)==OD_DNS_SD_BAD_PACKET);
 return 0;
}
