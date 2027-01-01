#include "opendrop/share.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    od_share_bundle_t bundle;
    od_share_bundle_init(&bundle, OD_SHARE_ENTRY_SYSTEM_SHARE);
    assert(bundle.entry == OD_SHARE_ENTRY_SYSTEM_SHARE);
    assert(bundle.count == 0u);

    assert(od_share_bundle_add(&bundle, OD_SHARE_TEXT, "Note",
        "text/plain", "Hello nearby!") == 0);
    assert(od_share_bundle_add(&bundle, OD_SHARE_URL, "OpenAI",
        "text/uri-list", "https://openai.com") == 0);
    assert(od_share_bundle_add(&bundle, OD_SHARE_CONTACT_VCARD, "Contact",
        "text/vcard", "BEGIN:VCARD\nVERSION:3.0\nEND:VCARD") == 0);
    assert(bundle.count == 3u);
    assert(strcmp(bundle.items[0].value, "Hello nearby!") == 0);
    assert(strcmp(od_share_item_type_name(OD_SHARE_URL), "url") == 0);

    assert(od_share_bundle_add(&bundle, OD_SHARE_URL, "Bad",
        "text/uri-list", "javascript:alert(1)") == -1);
    assert(od_share_bundle_add(&bundle, OD_SHARE_CONTACT_VCARD, "Bad",
        "text/vcard", "not a vCard") == -1);
    assert(bundle.count == 3u);

    od_share_bundle_init(&bundle, OD_SHARE_ENTRY_APP);
    assert(bundle.entry == OD_SHARE_ENTRY_APP);
    assert(od_share_bundle_add(&bundle, OD_SHARE_FILE, "photo.jpg",
        "image/jpeg", "/tmp/photo.jpg") == 0);
    assert(bundle.count == 1u);
    assert(od_share_bundle_add(&bundle, OD_SHARE_FILE, "../escape.txt",
        "text/plain", "/tmp/escape.txt") == -1);
    assert(od_share_bundle_add(&bundle, OD_SHARE_FILE, "dir\\\\file.txt",
        "text/plain", "/tmp/file.txt") == -1);
    assert(bundle.count == 1u);

    puts("OpenDrop share bundle tests passed.");
    return 0;
}
