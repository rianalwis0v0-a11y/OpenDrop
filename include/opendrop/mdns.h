#ifndef OPENDROP_MDNS_H
#define OPENDROP_MDNS_H
#include <stddef.h>
#include <stdint.h>
#include "opendrop/dns_sd.h"
#ifdef __cplusplus
extern "C" {
#endif
#define OD_MDNS_PACKET_MAX 1500u
#define OD_MDNS_PORT 5353u
/* Creates a DNS-SD PTR question for _airdrop._tcp.local. */
od_dns_sd_status_t od_mdns_build_airdrop_query(uint8_t *out,size_t capacity,size_t *written);
/* Linux/POSIX UDP multicast browser. Returns -1 on unsupported platforms or
 * socket/setup failure. Caller closes the returned descriptor with close(). */
int od_mdns_open_airdrop_browser(void);
od_dns_sd_status_t od_mdns_receive_airdrop(int socket_fd,int timeout_ms,
 od_dns_sd_airdrop_record_t *record);
#ifdef __cplusplus
}
#endif
#endif
