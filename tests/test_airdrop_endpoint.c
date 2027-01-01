#include "opendrop/airdrop_endpoint.h"
#include <assert.h>
#include <string.h>
static int cb(od_airdrop_endpoint_t ep,const uint8_t *b,size_t n,uint8_t *o,size_t cap,size_t *z,void *ctx){
 (void)ctx;assert(ep==OD_ENDPOINT_DISCOVER);assert(n==3&&memcmp(b,"abc",3)==0);assert(cap>=2);memcpy(o,"ok",2);*z=2;return 200;
}
int main(void){
 const char req[]="POST /Discover HTTP/1.1\r\nContent-Type: application/x-apple-binary-plist\r\nContent-Length: 3\r\n\r\nabc";
 uint8_t out[512];size_t n=0;
 assert(od_airdrop_dispatch_http((const uint8_t *)req,sizeof(req)-1,out,sizeof(out),&n,cb,0)==0);
 assert(n>2&&memmem(out,n,"HTTP/1.1 200 OK",15)!=0);
 assert(memmem(out,n,"Content-Length: 2",17)!=0);
 assert(od_airdrop_dispatch_http((const uint8_t *)req,sizeof(req)-1,out,sizeof(out),0,0,0)==0);
 assert(memmem(out,n,"HTTP/1.1 200 OK",15)!=0);
 return 0;
}
