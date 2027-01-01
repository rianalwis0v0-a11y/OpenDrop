#include "opendrop/airdrop_endpoint.h"
#include "opendrop/http.h"
#include <stdio.h>
#include <string.h>
static int reply(uint8_t *out,size_t cap,size_t *used,int code,const char *reason,const char *type,const uint8_t *body,size_t n){
 int h;if(!out||!used||n>cap)return -1;h=snprintf((char *)out,cap,"HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %lu\r\nConnection: close\r\n\r\n",code,reason,type,(unsigned long)n);
 if(h<0||(size_t)h>=cap||(size_t)h+n>cap)return -1;if(n)memcpy(out+(size_t)h,body,n);*used=(size_t)h+n;return 0;
}
int od_airdrop_dispatch_http(const uint8_t *req,size_t n,uint8_t *out,size_t cap,size_t *used,od_airdrop_endpoint_callback cb,void *ctx){
 od_http_request_t r;od_airdrop_endpoint_t ep;uint8_t body[OD_HTTP_MAX_BODY];size_t bn=0;int status;
 if(!used||!out)return -1;*used=0;
 if(od_http_parse_request(req,n,&r)!=OD_HTTP_OK)return reply(out,cap,used,400,"Bad Request","text/plain",NULL,0);
 if(strcmp(r.method,"POST")!=0)return reply(out,cap,used,405,"Method Not Allowed","text/plain",NULL,0);
 if(strcmp(r.path,"/Discover")==0)ep=OD_ENDPOINT_DISCOVER;
 else if(strcmp(r.path,"/Ask")==0)ep=OD_ENDPOINT_ASK;
 else if(strcmp(r.path,"/Upload")==0)ep=OD_ENDPOINT_UPLOAD;
 else return reply(out,cap,used,404,"Not Found","text/plain",NULL,0);
 if(ep!=OD_ENDPOINT_UPLOAD && strcmp(r.content_type,"application/x-apple-binary-plist")!=0)
  return reply(out,cap,used,415,"Unsupported Media Type","text/plain",NULL,0);
 if(!cb)return reply(out,cap,used,501,"Not Implemented","text/plain",NULL,0);
 status=cb(ep,r.body,r.body_length,body,sizeof(body),&bn,ctx);
 if(status<200||status>599||bn>sizeof(body))return reply(out,cap,used,500,"Internal Server Error","text/plain",NULL,0);
 return reply(out,cap,used,status,status==200?"OK":status==403?"Forbidden":status==400?"Bad Request":"Service Unavailable",ep==OD_ENDPOINT_UPLOAD?"application/octet-stream":"application/x-apple-binary-plist",body,bn);
}
