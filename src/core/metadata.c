#include "opendrop/metadata.h"
#include <stddef.h>
#include <string.h>

static int has_terminator(const char *value, size_t capacity)
{
    return value != NULL && memchr(value, '\0', capacity) != NULL;
}

od_status_t od_metadata_validate(const od_transfer_metadata_t *metadata)
{
    if (metadata == NULL) {
        return OD_STATUS_INVALID_ARGUMENT;
    }
    if (!has_terminator(metadata->sender_name, sizeof(metadata->sender_name)) ||
        !has_terminator(metadata->filename, sizeof(metadata->filename))) {
        return OD_STATUS_INVALID_METADATA;
    }
    if (metadata->sender_name[0] == '\0' || metadata->filename[0] == '\0') {
        return OD_STATUS_INVALID_METADATA;
    }
    return OD_STATUS_OK;
}
