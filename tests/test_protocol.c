#include "opendrop/protocol.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    od_frame_header_t source = {OD_PROTOCOL_VERSION, OD_MSG_OFFER, 4096u, 0x12345678u};
    od_frame_header_t decoded = {0};
    uint8_t bytes[OD_PROTOCOL_HEADER_SIZE];

    assert(od_protocol_encode_header(&source, bytes, sizeof(bytes)) == OD_PROTOCOL_OK);
    assert(memcmp(bytes, "ODRP", 4u) == 0);
    assert(bytes[4] == 0u && bytes[5] == OD_PROTOCOL_VERSION);
    assert(od_protocol_decode_header(bytes, sizeof(bytes), &decoded) == OD_PROTOCOL_OK);
    assert(decoded.version == source.version);
    assert(decoded.type == source.type);
    assert(decoded.payload_length == source.payload_length);
    assert(decoded.request_id == source.request_id);

    assert(od_protocol_encode_header(&source, bytes, 4u) == OD_PROTOCOL_BUFFER_TOO_SMALL);
    assert(od_protocol_decode_header(bytes, 4u, &decoded) == OD_PROTOCOL_BUFFER_TOO_SMALL);

    bytes[0] = 'X';
    assert(od_protocol_decode_header(bytes, sizeof(bytes), &decoded) == OD_PROTOCOL_INVALID_MAGIC);
    bytes[0] = 'O';

    source.type = 0u;
    assert(od_protocol_encode_header(&source, bytes, sizeof(bytes)) == OD_PROTOCOL_INVALID_TYPE);
    source.type = OD_MSG_DATA;
    source.payload_length = OD_PROTOCOL_MAX_PAYLOAD + 1u;
    assert(od_protocol_encode_header(&source, bytes, sizeof(bytes)) == OD_PROTOCOL_PAYLOAD_TOO_LARGE);
    source.payload_length = 1u;
    source.version = 2u;
    assert(od_protocol_encode_header(&source, bytes, sizeof(bytes)) == OD_PROTOCOL_UNSUPPORTED_VERSION);


    {
        const uint8_t body[] = {0x00u, 0x7fu, 0x80u, 0xffu};
        uint8_t frame[OD_PROTOCOL_HEADER_SIZE + sizeof(body) + 1u];
        size_t written = 0u;
        const uint8_t *decoded_payload = NULL;
        source.version = OD_PROTOCOL_VERSION;
        source.type = OD_MSG_DATA;
        source.payload_length = (uint32_t)sizeof(body);
        source.request_id = 77u;
        assert(od_protocol_encode_frame(&source, body, frame, sizeof(frame),
                                        &written) == OD_PROTOCOL_OK);
        assert(written == sizeof(frame));
        assert(od_protocol_decode_frame(frame, written, &decoded,
                                        &decoded_payload) == OD_PROTOCOL_OK);
        assert(decoded.payload_length == sizeof(body));
        assert(decoded.request_id == 77u);
        assert(decoded_payload != NULL);
        assert(memcmp(decoded_payload, body, sizeof(body)) == 0);
        assert(od_protocol_decode_frame(frame, written - 1u, &decoded,
                                        &decoded_payload) == OD_PROTOCOL_BUFFER_TOO_SMALL);
        frame[written] = 0u;
        assert(od_protocol_decode_frame(frame, written + 1u, &decoded,
                                        &decoded_payload) == OD_PROTOCOL_INVALID_FRAME_LENGTH);
        assert(od_protocol_encode_frame(&source, body, frame, sizeof(frame) - 1u,
                                        &written) == OD_PROTOCOL_BUFFER_TOO_SMALL);
        assert(written == 0u);
    }

    puts("OpenDrop protocol tests passed.");
    return 0;
}
