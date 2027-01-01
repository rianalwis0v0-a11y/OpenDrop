#include "opendrop/airdrop_discovery.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    const uint8_t txt[] = {
        9u, 'f','l','a','g','s','=','1','0','2',
        8u, 'x','=','t','e','s','t','1','2'
    };
    const uint8_t duplicate[] = {
        7u, 'f','l','a','g','s','=','1',
        7u, 'f','l','a','g','s','=','2'
    };
    const uint8_t bad_number[] = {7u, 'f','l','a','g','s','=','x'};
    const uint8_t truncated[] = {9u, 'f','l','a'};
    od_airdrop_service_record_t record;

    assert(od_airdrop_parse_service_record("a1b2c3d4e5f6", txt, sizeof(txt), &record)
           == OD_AIRDROP_DISCOVERY_OK);
    assert(strcmp(record.device_id, "a1b2c3d4e5f6") == 0);
    assert(record.has_flags == 1u && record.flags == 102u);

    assert(od_airdrop_parse_service_record("not-an-id", txt, sizeof(txt), &record)
           == OD_AIRDROP_DISCOVERY_INVALID_INSTANCE);
    assert(od_airdrop_parse_service_record("a1b2c3d4e5f6", duplicate,
           sizeof(duplicate), &record) == OD_AIRDROP_DISCOVERY_DUPLICATE_FLAGS);
    assert(od_airdrop_parse_service_record("a1b2c3d4e5f6", bad_number,
           sizeof(bad_number), &record) == OD_AIRDROP_DISCOVERY_INVALID_FLAGS);
    assert(od_airdrop_parse_service_record("a1b2c3d4e5f6", truncated,
           sizeof(truncated), &record) == OD_AIRDROP_DISCOVERY_MALFORMED_TXT);
    return 0;
}
