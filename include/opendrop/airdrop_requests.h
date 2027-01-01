#ifndef OPENDROP_AIRDROP_REQUESTS_H
#define OPENDROP_AIRDROP_REQUESTS_H
#include <stddef.h>
#include <stdint.h>
#include "opendrop/bplist.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum od_airdrop_request_status { OD_AIRDROP_REQUEST_OK=0,OD_AIRDROP_REQUEST_INVALID=-1,OD_AIRDROP_REQUEST_MISSING_FIELD=-2,OD_AIRDROP_REQUEST_BAD_VALUE=-3,OD_AIRDROP_REQUEST_UNSUPPORTED=-4 } od_airdrop_request_status_t;
typedef struct od_airdrop_request_info { char sender_id[129];char sender_computer[129];char sender_model[129];uint8_t has_sender_id,has_sender_computer,has_sender_model; } od_airdrop_request_info_t;
/* Extracts known optional sender metadata from a scalar plist dictionary.
 * Unknown keys are ignored. This is not a complete Apple schema validator. */
od_airdrop_request_status_t od_airdrop_parse_request_plist(const uint8_t *data,size_t length,od_airdrop_request_info_t *out);
#ifdef __cplusplus
}
#endif
#endif
