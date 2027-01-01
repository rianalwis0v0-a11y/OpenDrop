#include "opendrop/protocol.h"

#include <string.h>

static void put_u16(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value >> 8);
    out[1] = (uint8_t)value;
}

static void put_u32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value >> 24);
    out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8);
    out[3] = (uint8_t)value;
}

static uint16_t get_u16(const uint8_t *in)
{
    return (uint16_t)(((uint16_t)in[0] << 8) | (uint16_t)in[1]);
}

static uint32_t get_u32(const uint8_t *in)
{
    return ((uint32_t)in[0] << 24) | ((uint32_t)in[1] << 16) |
           ((uint32_t)in[2] << 8) | (uint32_t)in[3];
}

static int valid_type(uint16_t type)
{
    return type >= (uint16_t)OD_MSG_HELLO && type <= (uint16_t)OD_MSG_ERROR;
}

od_protocol_status_t od_protocol_encode_header(
    const od_frame_header_t *header, uint8_t *output, size_t output_size)
{
    if (header == NULL || output == NULL) return OD_PROTOCOL_INVALID_ARGUMENT;
    if (output_size < OD_PROTOCOL_HEADER_SIZE) return OD_PROTOCOL_BUFFER_TOO_SMALL;
    if (header->version != OD_PROTOCOL_VERSION)
        return OD_PROTOCOL_UNSUPPORTED_VERSION;
    if (!valid_type(header->type)) return OD_PROTOCOL_INVALID_TYPE;
    if (header->payload_length > OD_PROTOCOL_MAX_PAYLOAD)
        return OD_PROTOCOL_PAYLOAD_TOO_LARGE;

    memcpy(output, OD_PROTOCOL_MAGIC, 4u);
    put_u16(output + 4u, header->version);
    put_u16(output + 6u, header->type);
    put_u32(output + 8u, header->payload_length);
    put_u32(output + 12u, header->request_id);
    return OD_PROTOCOL_OK;
}

od_protocol_status_t od_protocol_decode_header(
    const uint8_t *input, size_t input_size, od_frame_header_t *header)
{
    od_frame_header_t decoded;
    if (input == NULL || header == NULL) return OD_PROTOCOL_INVALID_ARGUMENT;
    if (input_size < OD_PROTOCOL_HEADER_SIZE) return OD_PROTOCOL_BUFFER_TOO_SMALL;
    if (memcmp(input, OD_PROTOCOL_MAGIC, 4u) != 0)
        return OD_PROTOCOL_INVALID_MAGIC;

    decoded.version = get_u16(input + 4u);
    decoded.type = get_u16(input + 6u);
    decoded.payload_length = get_u32(input + 8u);
    decoded.request_id = get_u32(input + 12u);

    if (decoded.version != OD_PROTOCOL_VERSION)
        return OD_PROTOCOL_UNSUPPORTED_VERSION;
    if (!valid_type(decoded.type)) return OD_PROTOCOL_INVALID_TYPE;
    if (decoded.payload_length > OD_PROTOCOL_MAX_PAYLOAD)
        return OD_PROTOCOL_PAYLOAD_TOO_LARGE;

    *header = decoded;
    return OD_PROTOCOL_OK;
}


od_protocol_status_t od_protocol_encode_frame(
    const od_frame_header_t *header, const uint8_t *payload,
    uint8_t *output, size_t output_size, size_t *written)
{
    size_t total;
    od_protocol_status_t status;

    if (written == NULL) return OD_PROTOCOL_INVALID_ARGUMENT;
    *written = 0u;
    if (header == NULL || output == NULL ||
        (header->payload_length != 0u && payload == NULL))
        return OD_PROTOCOL_INVALID_ARGUMENT;
    status = od_protocol_encode_header(header, output, output_size);
    if (status != OD_PROTOCOL_OK) return status;
    total = OD_PROTOCOL_HEADER_SIZE + (size_t)header->payload_length;
    if (output_size < total) return OD_PROTOCOL_BUFFER_TOO_SMALL;
    if (header->payload_length != 0u)
        memcpy(output + OD_PROTOCOL_HEADER_SIZE, payload,
               (size_t)header->payload_length);
    *written = total;
    return OD_PROTOCOL_OK;
}

od_protocol_status_t od_protocol_decode_frame(
    const uint8_t *input, size_t input_size, od_frame_header_t *header,
    const uint8_t **payload)
{
    od_frame_header_t decoded;
    od_protocol_status_t status;

    if (input == NULL || header == NULL || payload == NULL)
        return OD_PROTOCOL_INVALID_ARGUMENT;
    *payload = NULL;
    status = od_protocol_decode_header(input, input_size, &decoded);
    if (status != OD_PROTOCOL_OK) return status;
    if ((size_t)decoded.payload_length > input_size - OD_PROTOCOL_HEADER_SIZE)
        return OD_PROTOCOL_BUFFER_TOO_SMALL;
    if (input_size != OD_PROTOCOL_HEADER_SIZE + (size_t)decoded.payload_length)
        return OD_PROTOCOL_INVALID_FRAME_LENGTH;
    *header = decoded;
    if (decoded.payload_length != 0u)
        *payload = input + OD_PROTOCOL_HEADER_SIZE;
    return OD_PROTOCOL_OK;
}
