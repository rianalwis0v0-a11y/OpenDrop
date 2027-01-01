#include "opendrop/notifications.h"

static int valid_type(od_notification_type_t type)
{
    return type >= OD_NOTIFY_DEVICE_NEARBY &&
           type <= OD_NOTIFY_DEVICE_DISCONNECTED;
}

int od_notifications_emit(const od_notification_event_t *event,
                          od_notification_sink_t sink, void *context)
{
    if (event == 0 || sink == 0 || !valid_type(event->type) ||
        event->progress_percent > 100u ||
        (event->privacy != OD_NOTIFICATION_PRIVACY_PUBLIC &&
         event->privacy != OD_NOTIFICATION_PRIVACY_PRIVATE)) {
        return -1;
    }

    /* Native adapters receive data only; user consent remains a separate
       transfer-state decision and must never be inferred from a notification. */
    return sink(event, context) == 0 ? 0 : -2;
}
