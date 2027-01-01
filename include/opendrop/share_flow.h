#ifndef OPENDROP_SHARE_FLOW_H
#define OPENDROP_SHARE_FLOW_H

#include "opendrop/share.h"

#ifdef __cplusplus
extern "C" {
#endif

#define OD_SHARE_RECIPIENT_ID_CAP 256u

typedef enum {
    OD_SHARE_FLOW_EMPTY = 0,
    OD_SHARE_FLOW_CONTENT_READY,
    OD_SHARE_FLOW_RECIPIENT_READY,
    OD_SHARE_FLOW_READY_TO_REVIEW,
    OD_SHARE_FLOW_SEND_APPROVED,
    OD_SHARE_FLOW_COMPLETE,
    OD_SHARE_FLOW_CANCELLED
} od_share_flow_state_t;

typedef struct {
    od_share_flow_state_t state;
    int has_bundle;
    int has_recipient;
    char recipient_id[OD_SHARE_RECIPIENT_ID_CAP];
    od_share_bundle_t bundle;
} od_share_flow_t;

/* Both app-first and system-share-first entry paths use this state machine. */
void od_share_flow_init(od_share_flow_t *flow);

/* Copies a validated bundle; may be called before or after recipient selection. */
int od_share_flow_set_bundle(od_share_flow_t *flow,
                             const od_share_bundle_t *bundle);

/* Select a stable local recipient identifier from the discovery layer. */
int od_share_flow_select_recipient(od_share_flow_t *flow,
                                   const char *recipient_id);

/* Sending requires both content and a recipient, then explicit user approval. */
int od_share_flow_approve_send(od_share_flow_t *flow);
int od_share_flow_mark_complete(od_share_flow_t *flow);
void od_share_flow_cancel(od_share_flow_t *flow);

#ifdef __cplusplus
}
#endif
#endif
