#include "opendrop/share.h"

#include <string.h>

static int copy_string(char *dst, size_t capacity, const char *src, int required)
{
    size_t length;
    if (src == NULL) return required ? -1 : 0;
    length = strlen(src);
    if ((required && length == 0u) || length >= capacity) return -1;
    memcpy(dst, src, length + 1u);
    return 0;
}

void od_share_bundle_init(od_share_bundle_t *bundle, od_share_entry_t entry)
{
    if (bundle == NULL) return;
    memset(bundle, 0, sizeof(*bundle));
    bundle->entry = (entry == OD_SHARE_ENTRY_SYSTEM_SHARE)
        ? OD_SHARE_ENTRY_SYSTEM_SHARE : OD_SHARE_ENTRY_APP;
}

int od_share_bundle_add(od_share_bundle_t *bundle,
                        od_share_item_type_t type,
                        const char *name,
                        const char *mime_type,
                        const char *value)
{
    od_share_item_t item;
    if (bundle == NULL || value == NULL ||
        bundle->count >= OD_SHARE_MAX_ITEMS) return -1;
    if (type < OD_SHARE_FILE || type > OD_SHARE_CONTACT_VCARD) return -1;

    memset(&item, 0, sizeof(item));
    item.type = type;
    if (copy_string(item.value, sizeof(item.value), value, 1) != 0 ||
        copy_string(item.name, sizeof(item.name), name, 0) != 0 ||
        copy_string(item.mime_type, sizeof(item.mime_type), mime_type, 0) != 0)
        return -1;

    if (type == OD_SHARE_FILE && item.name[0] == '\0') return -1;
    if (type == OD_SHARE_URL &&
        strncmp(item.value, "https://", 8u) != 0 &&
        strncmp(item.value, "http://", 7u) != 0) return -1;
    if (type == OD_SHARE_CONTACT_VCARD &&
        strncmp(item.value, "BEGIN:VCARD", 11u) != 0) return -1;

    bundle->items[bundle->count] = item;
    ++bundle->count;
    return 0;
}

const char *od_share_item_type_name(od_share_item_type_t type)
{
    switch (type) {
    case OD_SHARE_FILE: return "file";
    case OD_SHARE_TEXT: return "text";
    case OD_SHARE_URL: return "url";
    case OD_SHARE_CONTACT_VCARD: return "contact-vcard";
    default: return "unknown";
    }
}
