#include "opendrop/mdns.h"
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
int od_mdns_open_airdrop_browser(void){
 int fd,ttl=255;struct sockaddr_in addr;uint8_t q[128];size_t qn=0;
 fd=socket(AF_INET,SOCK_DGRAM,0);if(fd<0)return -1;
 {int reuse=1;if(setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse))<0){close(fd);return -1;}}
 memset(&addr,0,sizeof(addr));addr.sin_family=AF_INET;addr.sin_port=htons(OD_MDNS_PORT);addr.sin_addr.s_addr=htonl(INADDR_ANY);
 if(bind(fd,(struct sockaddr *)&addr,sizeof(addr))<0){close(fd);return -1;}
 {struct ip_mreq m;m.imr_multiaddr.s_addr=inet_addr("224.0.0.251");m.imr_interface.s_addr=htonl(INADDR_ANY);
  if(setsockopt(fd,IPPROTO_IP,IP_ADD_MEMBERSHIP,&m,sizeof(m))<0){close(fd);return -1;}}
 (void)setsockopt(fd,IPPROTO_IP,IP_MULTICAST_TTL,&ttl,sizeof(ttl));
 if(od_mdns_build_airdrop_query(q,sizeof(q),&qn)!=OD_DNS_SD_OK){close(fd);return -1;}
 memset(&addr,0,sizeof(addr));addr.sin_family=AF_INET;addr.sin_port=htons(OD_MDNS_PORT);addr.sin_addr.s_addr=inet_addr("224.0.0.251");
 if(sendto(fd,q,qn,0,(struct sockaddr *)&addr,sizeof(addr))!=(ssize_t)qn){close(fd);return -1;}
 return fd;
}
od_dns_sd_status_t od_mdns_receive_airdrop(int fd,int timeout_ms,od_dns_sd_airdrop_record_t *record){
 fd_set set;struct timeval tv;uint8_t packet[OD_MDNS_PACKET_MAX];int ready;ssize_t n;
 if(fd<0||!record||timeout_ms<0)return OD_DNS_SD_INVALID_ARGUMENT;
 FD_ZERO(&set);FD_SET(fd,&set);tv.tv_sec=timeout_ms/1000;tv.tv_usec=(timeout_ms%1000)*1000;
 ready=select(fd+1,&set,NULL,NULL,&tv);if(ready==0)return OD_DNS_SD_NOT_FOUND;if(ready<0)return OD_DNS_SD_BAD_PACKET;
 n=recvfrom(fd,packet,sizeof(packet),0,NULL,NULL);if(n<0)return OD_DNS_SD_BAD_PACKET;
 return od_dns_sd_parse_airdrop_response(packet,(size_t)n,record);
}
