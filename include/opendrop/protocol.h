#ifndef OPENDROP_PROTOCOL_H
#define OPENDROP_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OD_PROTOCOL_MAGIC "ODRP"
#define OD_PROTOCOL_VERSION 1u
#define OD_PROTOCOL_HEADER_SIZE 16u
#define OD_PROTOCOL_MAX_PAYLOAD (1024u * 1024u)

typedef enum od_message_type {
    OD_MSG_HELLO = 1,
    OD_MSG_DISCOVER = 2,
    OD_MSG_DEVICE = 3,
    OD_MSG_OFFER = 4,
    OD_MSG_ACCEPT = 5,
    OD_MSG_REJECT = 6,
    OD_MSG_DATA = 7,
    OD_MSG_COMPLETE = 8,
    OD_MSG_CANCEL = 9,
    OD_MSG_ERROR = 10
} od_message_type_t;

typedef enum od_protocol_status {
    OD_PROTOCOL_OK = 0,
    OD_PROTOCOL_INVALID_ARGUMENT = -1,
    OD_PROTOCOL_INVALID_MAGIC = -2,
    OD_PROTOCOL_UNSUPPORTED_VERSION = -3,
    OD_PROTOCOL_INVALID_TYPE = -4,
    OD_PROTOCOL_PAYLOAD_TOO_LARGE = -5,
    OD_PROTOCOL_BUFFER_TOO_SMALL = -6,
    OD_PROTOCOL_INVALID_FRAME_LENGTH = -7
} od_protocol_status_t;

typedef struct od_frame_header {
    uint16_t version;
    uint16_t type;
    uint32_t payload_length;
    uint32_t request_id;
} od_frame_header_t;

/* Encodes the fixed 16-byte header in network byte order. */
od_protocol_status_t od_protocol_encode_header(
    const od_frame_header_t *header, uint8_t *output, size_t output_size);

/* Encodes a complete bounded frame. The payload is copied after the 16-byte header. */
od_protocol_status_t od_protocol_encode_frame(
    const od_frame_header_t *header, const uint8_t *payload,
    uint8_t *output, size_t output_size, size_t *written);

/* Decodes one complete frame. payload points into input and is not copied. */
od_protocol_status_t od_protocol_decode_frame(
    const uint8_t *input, size_t input_size, od_frame_header_t *header,
    const uint8_t **payload);

/* Decodes and validates a fixed 16-byte header; payload bytes are not read. */
od_protocol_status_t od_protocol_decode_header(
    const uint8_t *input, size_t input_size, od_frame_header_t *header);

#ifdef __cplusplus
}
#endif
#endif
