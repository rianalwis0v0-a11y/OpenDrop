#include "opendrop/airdrop_discovery.h"

#include <string.h>

static int is_hex(unsigned char c)
{
    return (c >= (unsigned char)'0' && c <= (unsigned char)'9') ||
           (c >= (unsigned char)'a' && c <= (unsigned char)'f') ||
           (c >= (unsigned char)'A' && c <= (unsigned char)'F');
}

static int parse_decimal_u32(const uint8_t *value, size_t length, uint32_t *out)
{
    uint32_t result = 0u;
    size_t i;
    if (length == 0u) return 0;
    for (i = 0u; i < length; ++i) {
        uint32_t digit;
        if (value[i] < (uint8_t)'0' || value[i] > (uint8_t)'9') return 0;
        digit = (uint32_t)(value[i] - (uint8_t)'0');
        if (result > (UINT32_MAX - digit) / 10u) return 0;
        result = result * 10u + digit;
    }
    *out = result;
    return 1;
}

od_airdrop_discovery_status_t od_airdrop_parse_service_record(
    const char *instance_label,
    const uint8_t *txt_rdata,
    size_t txt_length,
    od_airdrop_service_record_t *record)
{
    od_airdrop_service_record_t parsed;
    size_t i;
    size_t offset = 0u;

    if (instance_label == NULL || record == NULL ||
        (txt_rdata == NULL && txt_length != 0u))
        return OD_AIRDROP_DISCOVERY_INVALID_ARGUMENT;

    if (strlen(instance_label) != OD_AIRDROP_DEVICE_ID_HEX_LENGTH)
        return OD_AIRDROP_DISCOVERY_INVALID_INSTANCE;

    memset(&parsed, 0, sizeof(parsed));
    for (i = 0u; i < OD_AIRDROP_DEVICE_ID_HEX_LENGTH; ++i) {
        if (!is_hex((unsigned char)instance_label[i]))
            return OD_AIRDROP_DISCOVERY_INVALID_INSTANCE;
        parsed.device_id[i] = instance_label[i];
    }
    parsed.device_id[OD_AIRDROP_DEVICE_ID_HEX_LENGTH] = '\0';

    while (offset < txt_length) {
        size_t item_length = (size_t)txt_rdata[offset++];
        size_t item_start = offset;
        size_t j;
        size_t equals = item_length;

        if (item_length == 0u || item_length > txt_length - offset)
            return OD_AIRDROP_DISCOVERY_MALFORMED_TXT;

        for (j = 0u; j < item_length; ++j) {
            if (txt_rdata[item_start + j] == 0u)
                return OD_AIRDROP_DISCOVERY_MALFORMED_TXT;
            if (txt_rdata[item_start + j] == (uint8_t)'=' && equals == item_length)
                equals = j;
        }

        if (equals == 5u && memcmp(txt_rdata + item_start, "flags", 5u) == 0) {
            if (parsed.has_flags != 0u)
                return OD_AIRDROP_DISCOVERY_DUPLICATE_FLAGS;
            if (equals == item_length ||
                !parse_decimal_u32(txt_rdata + item_start + equals + 1u,
                                   item_length - equals - 1u, &parsed.flags))
                return OD_AIRDROP_DISCOVERY_INVALID_FLAGS;
            parsed.has_flags = 1u;
        }

        offset += item_length;
    }

    *record = parsed;
    return OD_AIRDROP_DISCOVERY_OK;
}
