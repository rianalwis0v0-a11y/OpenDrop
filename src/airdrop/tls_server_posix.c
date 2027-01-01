#include "opendrop/tls_server.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <poll.h>
#include <sys/time.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#define OD_TLS_MAX_REQUEST (1024u*1024u+8192u)
#define OD_TLS_MAX_RESPONSE (1024u*1024u+8192u)
static int wait_fd(int fd,short events,unsigned timeout){struct pollfd p;p.fd=fd;p.events=events;p.revents=0;return poll(&p,1,(int)timeout)>0&&(p.revents&events)!=0;}
const char *od_tls_server_unavailable_reason(void){return "OpenSSL POSIX TLS backend compiled in";}
int od_tls_server_serve_once(const od_tls_server_config_t *c,od_tls_request_handler h,void *ctx){
 SSL_CTX *sc=NULL;SSL *ssl=NULL;int listener=-1,client=-1,ret=-1,yes=1;struct addrinfo hints,*ai=NULL,*it;char port[8];uint8_t *req=NULL,*resp=NULL;size_t used=0,outlen=0;ssize_t n;unsigned timeout;
 if(!c||!h||!c->certificate_pem||!c->private_key_pem||!c->port)return -1;
 timeout=c->timeout_ms?c->timeout_ms:10000u;
 sc=SSL_CTX_new(TLS_server_method());if(!sc)goto done;
 if(!SSL_CTX_set_min_proto_version(sc,TLS1_2_VERSION))goto done;
 SSL_CTX_set_options(sc,SSL_OP_NO_COMPRESSION);
 if(SSL_CTX_use_certificate_chain_file(sc,c->certificate_pem)!=1||SSL_CTX_use_PrivateKey_file(sc,c->private_key_pem,SSL_FILETYPE_PEM)!=1||SSL_CTX_check_private_key(sc)!=1)goto done;
 memset(&hints,0,sizeof(hints));hints.ai_family=AF_UNSPEC;hints.ai_socktype=SOCK_STREAM;hints.ai_flags=AI_PASSIVE;
 (void)snprintf(port,sizeof(port),"%u",(unsigned)c->port);
 if(getaddrinfo(c->bind_address&&*c->bind_address?c->bind_address:NULL,port,&hints,&ai)!=0)goto done;
 for(it=ai;it;it=it->ai_next){listener=socket(it->ai_family,it->ai_socktype,it->ai_protocol);if(listener<0)continue;(void)setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));if(bind(listener,it->ai_addr,it->ai_addrlen)==0&&listen(listener,4)==0)break;close(listener);listener=-1;}
 if(listener<0)goto done;
 if(!wait_fd(listener,POLLIN,timeout))goto done;
 client=accept(listener,NULL,NULL);if(client<0)goto done;
 { struct timeval tv; tv.tv_sec=(time_t)(timeout/1000u); tv.tv_usec=(suseconds_t)((timeout%1000u)*1000u); (void)setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv)); (void)setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(tv)); }
 ssl=SSL_new(sc);if(!ssl||SSL_set_fd(ssl,client)!=1||SSL_accept(ssl)!=1)goto done;
 req=(uint8_t *)malloc(OD_TLS_MAX_REQUEST);resp=(uint8_t *)malloc(OD_TLS_MAX_RESPONSE);if(!req||!resp)goto done;
 while(used<OD_TLS_MAX_REQUEST){int got=SSL_read(ssl,req+used,(int)(OD_TLS_MAX_REQUEST-used));if(got<=0)goto done;used+=(size_t)got;
  if(used>=4){size_t i;for(i=0;i+3<used;i++)if(req[i]==13&&req[i+1]==10&&req[i+2]==13&&req[i+3]==10){size_t j,cl=0;int found=0;for(j=0;j+15< i;j++){if((j==0||req[j-1]==10)&&strncasecmp((const char *)req+j,"Content-Length:",15)==0){char tmp[32];size_t k=j+15,z=0;while(k<i&&req[k]!=13&&z<sizeof(tmp)-1)tmp[z++]=(char)req[k++];tmp[z]=0;cl=(size_t)strtoul(tmp,NULL,10);found=1;break;}}if(!found)cl=0;if(used>=i+4+cl)goto parsed;}}
 }
 goto done;
parsed:
 if(h(req,used,resp,OD_TLS_MAX_RESPONSE,&outlen,ctx)!=0||outlen>OD_TLS_MAX_RESPONSE)goto done;
 {size_t off=0;while(off<outlen){int sent=SSL_write(ssl,resp+off,(int)(outlen-off));if(sent<=0)goto done;off+=(size_t)sent;}}
 ret=0;
done:
 if(ssl){(void)SSL_shutdown(ssl);SSL_free(ssl);}if(client>=0)close(client);if(listener>=0)close(listener);if(ai)freeaddrinfo(ai);if(sc)SSL_CTX_free(sc);free(req);free(resp);(void)errno;(void)ERR_get_error();return ret;
}
