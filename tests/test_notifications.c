#include "opendrop/notifications.h"
#include <assert.h>

typedef struct test_context {
    int calls;
    od_notification_type_t last_type;
} test_context_t;

static int capture_event(const od_notification_event_t *event, void *opaque)
{
    test_context_t *ctx = (test_context_t *)opaque;
    assert(event != 0);
    ctx->calls++;
    ctx->last_type = event->type;
    return 0;
}

static int reject_event(const od_notification_event_t *event, void *opaque)
{
    (void)event;
    (void)opaque;
    return 1;
}

int main(void)
{
    test_context_t ctx = {0, OD_NOTIFY_DEVICE_NEARBY};
    od_notification_event_t event = {
        OD_NOTIFY_INCOMING_REQUEST, "00112233445566778899aabbccddeeff",
        "Test device", "transfer-1", "photo.jpg", "Incoming file",
        0u, 0, OD_NOTIFICATION_PRIVACY_PRIVATE
    };

    assert(od_notifications_emit(&event, capture_event, &ctx) == 0);
    assert(ctx.calls == 1);
    assert(ctx.last_type == OD_NOTIFY_INCOMING_REQUEST);
    assert(od_notifications_emit(&event, reject_event, 0) == -2);
    event.progress_percent = 101u;
    assert(od_notifications_emit(&event, capture_event, &ctx) == -1);
    assert(od_notifications_emit(0, capture_event, &ctx) == -1);
    assert(od_notifications_emit(&event, 0, &ctx) == -1);
    return 0;
}
