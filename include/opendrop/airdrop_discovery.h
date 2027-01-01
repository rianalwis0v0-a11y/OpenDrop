#ifndef OPENDROP_AIRDROP_DISCOVERY_H
#define OPENDROP_AIRDROP_DISCOVERY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OD_AIRDROP_SERVICE_TYPE "_airdrop._tcp.local."
#define OD_AIRDROP_DEFAULT_PORT 8771u
#define OD_AIRDROP_DEVICE_ID_HEX_LENGTH 12u

typedef enum od_airdrop_discovery_status {
    OD_AIRDROP_DISCOVERY_OK = 0,
    OD_AIRDROP_DISCOVERY_INVALID_ARGUMENT = -1,
    OD_AIRDROP_DISCOVERY_MALFORMED_TXT = -2,
    OD_AIRDROP_DISCOVERY_INVALID_INSTANCE = -3,
    OD_AIRDROP_DISCOVERY_INVALID_FLAGS = -4,
    OD_AIRDROP_DISCOVERY_DUPLICATE_FLAGS = -5
} od_airdrop_discovery_status_t;

typedef struct od_airdrop_service_record {
    char device_id[OD_AIRDROP_DEVICE_ID_HEX_LENGTH + 1u];
    uint32_t flags;
    uint8_t has_flags;
} od_airdrop_service_record_t;

/*
 * Parse a DNS-SD service instance label and length-prefixed TXT RDATA.
 * The instance label must be the 12-character hexadecimal AirDrop service ID.
 * TXT strings are NUL-free key=value byte strings. Unknown keys are ignored.
 * The flags value is parsed as unsigned decimal, matching the reference
 * implementation's integer conversion. The input is never modified.
 */
od_airdrop_discovery_status_t od_airdrop_parse_service_record(
    const char *instance_label,
    const uint8_t *txt_rdata,
    size_t txt_length,
    od_airdrop_service_record_t *record);

#ifdef __cplusplus
}
#endif
#endif
