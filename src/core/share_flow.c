#include "opendrop/share_flow.h"

#include <string.h>

static void refresh_state(od_share_flow_t *flow)
{
    if (flow->state == OD_SHARE_FLOW_SEND_APPROVED ||
        flow->state == OD_SHARE_FLOW_COMPLETE ||
        flow->state == OD_SHARE_FLOW_CANCELLED) return;

    if (flow->has_bundle && flow->has_recipient)
        flow->state = OD_SHARE_FLOW_READY_TO_REVIEW;
    else if (flow->has_bundle)
        flow->state = OD_SHARE_FLOW_CONTENT_READY;
    else if (flow->has_recipient)
        flow->state = OD_SHARE_FLOW_RECIPIENT_READY;
    else
        flow->state = OD_SHARE_FLOW_EMPTY;
}

void od_share_flow_init(od_share_flow_t *flow)
{
    if (flow == NULL) return;
    memset(flow, 0, sizeof(*flow));
    flow->state = OD_SHARE_FLOW_EMPTY;
}

static int is_terminated(const char *value, size_t capacity)
{
    return memchr(value, '\\0', capacity) != NULL;
}

int od_share_flow_set_bundle(od_share_flow_t *flow,
                             const od_share_bundle_t *bundle)
{
    od_share_bundle_t checked;
    size_t i;

    if (flow == NULL || bundle == NULL ||
        flow->state == OD_SHARE_FLOW_SEND_APPROVED ||
        flow->state == OD_SHARE_FLOW_COMPLETE ||
        flow->state == OD_SHARE_FLOW_CANCELLED ||
        bundle->count == 0u || bundle->count > OD_SHARE_MAX_ITEMS ||
        (bundle->entry != OD_SHARE_ENTRY_APP &&
         bundle->entry != OD_SHARE_ENTRY_SYSTEM_SHARE)) return -1;

    od_share_bundle_init(&checked, bundle->entry);
    for (i = 0u; i < bundle->count; ++i) {
        const od_share_item_t *item = &bundle->items[i];
        if (!is_terminated(item->name, sizeof(item->name)) ||
            !is_terminated(item->mime_type, sizeof(item->mime_type)) ||
            !is_terminated(item->value, sizeof(item->value)) ||
            od_share_bundle_add(&checked, item->type, item->name,
                                item->mime_type, item->value) != 0)
            return -1;
    }

    flow->bundle = checked;
    flow->has_bundle = 1;
    refresh_state(flow);
    return 0;
}

int od_share_flow_select_recipient(od_share_flow_t *flow,
                                   const char *recipient_id)
{
    size_t length;
    if (flow == NULL || recipient_id == NULL ||
        flow->state == OD_SHARE_FLOW_SEND_APPROVED ||
        flow->state == OD_SHARE_FLOW_COMPLETE ||
        flow->state == OD_SHARE_FLOW_CANCELLED) return -1;

    length = strlen(recipient_id);
    if (length == 0u || length >= sizeof(flow->recipient_id)) return -1;

    memcpy(flow->recipient_id, recipient_id, length + 1u);
    flow->has_recipient = 1;
    refresh_state(flow);
    return 0;
}

int od_share_flow_approve_send(od_share_flow_t *flow)
{
    if (flow == NULL || flow->state != OD_SHARE_FLOW_READY_TO_REVIEW ||
        !flow->has_bundle || !flow->has_recipient) return -1;
    flow->state = OD_SHARE_FLOW_SEND_APPROVED;
    return 0;
}

int od_share_flow_mark_complete(od_share_flow_t *flow)
{
    if (flow == NULL || flow->state != OD_SHARE_FLOW_SEND_APPROVED) return -1;
    flow->state = OD_SHARE_FLOW_COMPLETE;
    return 0;
}

void od_share_flow_cancel(od_share_flow_t *flow)
{
    if (flow == NULL || flow->state == OD_SHARE_FLOW_COMPLETE) return;
    flow->state = OD_SHARE_FLOW_CANCELLED;
}
