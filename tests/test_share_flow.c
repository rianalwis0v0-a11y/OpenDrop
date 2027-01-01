#include "opendrop/share_flow.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    od_share_bundle_t bundle;
    od_share_bundle_t malformed;
    od_share_flow_t flow;

    od_share_bundle_init(&bundle, OD_SHARE_ENTRY_APP);
    assert(od_share_bundle_add(&bundle, OD_SHARE_TEXT, "Note",
        "text/plain", "Hello!") == 0);

    /* Reject externally assembled items without bounded NUL terminators. */
    malformed = bundle;
    memset(malformed.items[0].value, 'X', sizeof(malformed.items[0].value));
    od_share_flow_init(&flow);
    assert(od_share_flow_set_bundle(&flow, &malformed) == -1);
    assert(flow.state == OD_SHARE_FLOW_EMPTY);

    /* App-first: choose a recipient, then attach content. */
    od_share_flow_init(&flow);
    assert(od_share_flow_select_recipient(&flow, "device:alice") == 0);
    assert(flow.state == OD_SHARE_FLOW_RECIPIENT_READY);
    assert(od_share_flow_approve_send(&flow) == -1);
    assert(od_share_flow_set_bundle(&flow, &bundle) == 0);
    assert(flow.state == OD_SHARE_FLOW_READY_TO_REVIEW);
    assert(strcmp(flow.recipient_id, "device:alice") == 0);

    /* Review is not consent: only the explicit approval advances the flow. */
    assert(od_share_flow_approve_send(&flow) == 0);
    assert(flow.state == OD_SHARE_FLOW_SEND_APPROVED);
    assert(od_share_flow_set_bundle(&flow, &bundle) == -1);
    assert(od_share_flow_mark_complete(&flow) == 0);
    assert(flow.state == OD_SHARE_FLOW_COMPLETE);
    assert(od_share_flow_mark_complete(&flow) == -1);

    /* System-share-first: attach content, then choose a recipient. */
    od_share_flow_init(&flow);
    assert(od_share_flow_set_bundle(&flow, &bundle) == 0);
    assert(flow.state == OD_SHARE_FLOW_CONTENT_READY);
    assert(od_share_flow_select_recipient(&flow, "device:bob") == 0);
    assert(flow.state == OD_SHARE_FLOW_READY_TO_REVIEW);

    od_share_flow_cancel(&flow);
    assert(flow.state == OD_SHARE_FLOW_CANCELLED);
    assert(od_share_flow_approve_send(&flow) == -1);
    assert(od_share_flow_select_recipient(&flow, "device:carol") == -1);

    puts("OpenDrop share flow tests passed.");
    return 0;
}
