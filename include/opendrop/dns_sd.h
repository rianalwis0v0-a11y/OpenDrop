#ifndef OPENDROP_DNS_SD_H
#define OPENDROP_DNS_SD_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define OD_DNS_SD_NAME_MAX 255u
#define OD_DNS_SD_TXT_MAX 1024u
typedef enum od_dns_sd_status {
 OD_DNS_SD_OK=0, OD_DNS_SD_INVALID_ARGUMENT=-1, OD_DNS_SD_BAD_PACKET=-2,
 OD_DNS_SD_BAD_NAME=-3, OD_DNS_SD_LIMIT=-4, OD_DNS_SD_NOT_FOUND=-5
} od_dns_sd_status_t;
typedef struct od_dns_sd_airdrop_record {
 char instance[OD_DNS_SD_NAME_MAX+1u];
 char target[OD_DNS_SD_NAME_MAX+1u];
 uint16_t port;
 uint8_t txt[OD_DNS_SD_TXT_MAX];
 size_t txt_length;
 uint8_t has_ptr,has_srv,has_txt;
} od_dns_sd_airdrop_record_t;
/* Parse a DNS response containing records for _airdrop._tcp.local.
 * Supports compressed DNS names, PTR, SRV and TXT resource records.
 * The parser copies bounded results; it does not open sockets or browse mDNS. */
od_dns_sd_status_t od_dns_sd_parse_airdrop_response(const uint8_t *packet,
 size_t packet_length, od_dns_sd_airdrop_record_t *record);
#ifdef __cplusplus
}
#endif
#endif
