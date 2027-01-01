#include "opendrop/dns_sd.h"

#include <ctype.h>
#include <string.h>

#define DNS_TYPE_PTR 12u
#define DNS_TYPE_TXT 16u
#define DNS_TYPE_SRV 33u
#define DNS_CLASS_IN 1u

static uint16_t read_u16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static int same_name(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

static od_dns_sd_status_t read_name(const uint8_t *packet, size_t packet_size,
                                    size_t *cursor, char *out, size_t capacity)
{
    size_t pos = *cursor;
    size_t used = 0;
    size_t consumed = 0;
    int jumped = 0;
    unsigned int hops = 0;

    if (pos >= packet_size || capacity == 0u)
        return OD_DNS_SD_BAD_NAME;

    for (;;) {
        uint8_t length;
        if (pos >= packet_size || ++hops > 128u)
            return OD_DNS_SD_BAD_NAME;
        length = packet[pos];

        if ((length & 0xC0u) == 0xC0u) {
            size_t target;
            if (pos + 1u >= packet_size)
                return OD_DNS_SD_BAD_NAME;
            target = ((size_t)(length & 0x3Fu) << 8) | packet[pos + 1u];
            if (target >= packet_size)
                return OD_DNS_SD_BAD_NAME;
            if (!jumped)
                consumed += 2u;
            pos = target;
            jumped = 1;
            continue;
        }

        if ((length & 0xC0u) != 0u)
            return OD_DNS_SD_BAD_NAME;
        ++pos;
        if (!jumped)
            ++consumed;
        if (length == 0u)
            break;
        if (length > 63u || pos + length > packet_size)
            return OD_DNS_SD_BAD_NAME;

        if (used != 0u) {
            if (used + 1u >= capacity)
                return OD_DNS_SD_LIMIT;
            out[used++] = '.';
        }
        if (used + length >= capacity || used + length > OD_DNS_SD_NAME_MAX)
            return OD_DNS_SD_LIMIT;
        memcpy(out + used, packet + pos, length);
        used += length;
        pos += length;
        if (!jumped)
            consumed += length;
    }

    if (used == 0u || used >= capacity)
        return OD_DNS_SD_BAD_NAME;
    out[used] = '\0';
    *cursor += consumed;
    return OD_DNS_SD_OK;
}

od_dns_sd_status_t od_dns_sd_parse_airdrop_response(
    const uint8_t *packet, size_t packet_size,
    od_dns_sd_airdrop_record_t *out)
{
    uint16_t question_count, answer_count, authority_count, additional_count;
    uint32_t record_count, i;
    size_t pos = 12u;
    char owner[OD_DNS_SD_NAME_MAX + 1u];
    od_dns_sd_airdrop_record_t record;

    if (packet == NULL || out == NULL)
        return OD_DNS_SD_INVALID_ARGUMENT;
    if (packet_size < 12u || (read_u16(packet + 2u) & 0x8000u) == 0u)
        return OD_DNS_SD_BAD_PACKET;

    question_count = read_u16(packet + 4u);
    answer_count = read_u16(packet + 6u);
    authority_count = read_u16(packet + 8u);
    additional_count = read_u16(packet + 10u);
    record_count = (uint32_t)answer_count + authority_count + additional_count;
    if (record_count > 4096u || question_count > 256u)
        return OD_DNS_SD_LIMIT;

    memset(&record, 0, sizeof(record));

    for (i = 0; i < question_count; ++i) {
        od_dns_sd_status_t status = read_name(packet, packet_size, &pos,
                                              owner, sizeof(owner));
        if (status != OD_DNS_SD_OK)
            return status;
        if (pos + 4u > packet_size)
            return OD_DNS_SD_BAD_PACKET;
        pos += 4u;
    }

    for (i = 0; i < record_count; ++i) {
        uint16_t type, klass, data_length;
        size_t data_start, data_end;
        od_dns_sd_status_t status;

        status = read_name(packet, packet_size, &pos, owner, sizeof(owner));
        if (status != OD_DNS_SD_OK)
            return status;
        if (pos + 10u > packet_size)
            return OD_DNS_SD_BAD_PACKET;

        type = read_u16(packet + pos);
        klass = (uint16_t)(read_u16(packet + pos + 2u) & 0x7FFFu);
        data_length = read_u16(packet + pos + 8u);
        pos += 10u;
        data_start = pos;
        data_end = pos + data_length;
        if (data_end > packet_size)
            return OD_DNS_SD_BAD_PACKET;

        if (klass == DNS_CLASS_IN && same_name(owner, "_airdrop._tcp.local") &&
            type == DNS_TYPE_PTR) {
            char instance[OD_DNS_SD_NAME_MAX + 1u];
            size_t name_cursor = pos;
            status = read_name(packet, packet_size, &name_cursor,
                               instance, sizeof(instance));
            if (status != OD_DNS_SD_OK || name_cursor > data_end)
                return OD_DNS_SD_BAD_NAME;
            if (!record.has_ptr) {
                memcpy(record.instance, instance, strlen(instance) + 1u);
                record.has_ptr = 1u;
            }
        }

        if (klass == DNS_CLASS_IN && record.has_ptr &&
            same_name(owner, record.instance)) {
            if (type == DNS_TYPE_SRV && data_length >= 7u && !record.has_srv) {
                size_t name_cursor = data_start + 6u;
                uint16_t port = read_u16(packet + data_start + 4u);
                status = read_name(packet, packet_size, &name_cursor,
                                   record.target, sizeof(record.target));
                if (status != OD_DNS_SD_OK || name_cursor > data_end)
                    return OD_DNS_SD_BAD_NAME;
                record.port = port;
                record.has_srv = 1u;
            } else if (type == DNS_TYPE_TXT && !record.has_txt) {
                if (data_length > OD_DNS_SD_TXT_MAX)
                    return OD_DNS_SD_LIMIT;
                memcpy(record.txt, packet + data_start, data_length);
                record.txt_length = data_length;
                record.has_txt = 1u;
            }
        }
        pos = data_end;
    }

    if (!record.has_ptr)
        return OD_DNS_SD_NOT_FOUND;
    *out = record;
    return OD_DNS_SD_OK;
}
