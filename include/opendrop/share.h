#ifndef OPENDROP_SHARE_H
#define OPENDROP_SHARE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OD_SHARE_MAX_ITEMS 32u
#define OD_SHARE_NAME_CAP 256u
#define OD_SHARE_MIME_CAP 128u
#define OD_SHARE_VALUE_CAP 4096u

typedef enum {
    OD_SHARE_FILE = 1,
    OD_SHARE_TEXT = 2,
    OD_SHARE_URL = 3,
    OD_SHARE_CONTACT_VCARD = 4
} od_share_item_type_t;

typedef enum {
    OD_SHARE_ENTRY_APP = 1,
    OD_SHARE_ENTRY_SYSTEM_SHARE = 2
} od_share_entry_t;

typedef struct {
    od_share_item_type_t type;
    char name[OD_SHARE_NAME_CAP];
    char mime_type[OD_SHARE_MIME_CAP];
    /* File path/URI, plain text, URL, or vCard text. */
    char value[OD_SHARE_VALUE_CAP];
} od_share_item_t;

typedef struct {
    od_share_entry_t entry;
    size_t count;
    od_share_item_t items[OD_SHARE_MAX_ITEMS];
} od_share_bundle_t;

/* Initialize one bundle for either launch path. */
void od_share_bundle_init(od_share_bundle_t *bundle, od_share_entry_t entry);

/* Add one validated item. Returns 0 on success and -1 on invalid/full input. */
int od_share_bundle_add(od_share_bundle_t *bundle,
                        od_share_item_type_t type,
                        const char *name,
                        const char *mime_type,
                        const char *value);

const char *od_share_item_type_name(od_share_item_type_t type);

#ifdef __cplusplus
}
#endif
#endif
