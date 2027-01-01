#include "opendrop/metadata.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    od_transfer_metadata_t metadata = {0};
    assert(od_metadata_validate(NULL) == OD_STATUS_INVALID_ARGUMENT);
    (void)strncpy(metadata.sender_name, "Test device", sizeof(metadata.sender_name) - 1u);
    (void)strncpy(metadata.filename, "sample.bin", sizeof(metadata.filename) - 1u);
    assert(od_metadata_validate(&metadata) == OD_STATUS_OK);
    metadata.filename[0] = '\0';
    assert(od_metadata_validate(&metadata) == OD_STATUS_INVALID_METADATA);
    puts("metadata tests passed");
    return 0;
}
