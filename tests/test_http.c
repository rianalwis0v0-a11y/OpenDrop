#include "opendrop/http.h"
#include <assert.h>
#include <string.h>
int main(void){const char req[]="POST /Discover HTTP/1.1\r\nHost: localhost\r\nContent-Type: application/x-apple-binary-plist\r\nContent-Length: 3\r\n\r\nabc";od_http_request_t r;
 assert(od_http_parse_request((const uint8_t *)req,sizeof(req)-1,&r)==OD_HTTP_OK);
 assert(strcmp(r.method,"POST")==0&&strcmp(r.path,"/Discover")==0&&r.body_length==3);
 assert(memcmp(r.body,"abc",3)==0);
 assert(od_http_parse_request((const uint8_t *)req,10,&r)==OD_HTTP_INCOMPLETE);
 return 0;}
