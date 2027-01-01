#ifndef OPENDROP_NOTIFICATIONS_H
#define OPENDROP_NOTIFICATIONS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Platform-neutral notification events. Native UI adapters consume these. */
typedef enum od_notification_type {
    OD_NOTIFY_DEVICE_NEARBY = 1,
    OD_NOTIFY_INCOMING_REQUEST = 2,
    OD_NOTIFY_TRANSFER_COMPLETED = 3,
    OD_NOTIFY_TRANSFER_FAILED = 4,
    OD_NOTIFY_TRANSFER_CANCELLED = 5,
    OD_NOTIFY_DEVICE_DISCONNECTED = 6
} od_notification_type_t;

typedef enum od_notification_privacy {
    OD_NOTIFICATION_PRIVACY_PUBLIC = 0,
    OD_NOTIFICATION_PRIVACY_PRIVATE = 1
} od_notification_privacy_t;

typedef struct od_notification_event {
    od_notification_type_t type;
    const char *device_id;       /* Optional stable public device ID. */
    const char *device_name;     /* Optional display name. */
    const char *transfer_id;     /* Optional transfer identifier. */
    const char *filename;        /* Optional; adapters must honor privacy. */
    const char *message;         /* Optional short detail, not trusted markup. */
    unsigned int progress_percent; /* 0..100; used by future progress updates. */
    int error_code;              /* Zero unless the event represents an error. */
    od_notification_privacy_t privacy;
} od_notification_event_t;

typedef int (*od_notification_sink_t)(const od_notification_event_t *event,
                                      void *context);

/*
 * Validate and deliver an event to a platform adapter.
 * Returns 0 when the adapter accepts the event, -1 for invalid input or
 * a missing sink, and -2 when the adapter reports a delivery failure.
 * This function does not display notifications by itself.
 */
int od_notifications_emit(const od_notification_event_t *event,
                          od_notification_sink_t sink, void *context);

#ifdef __cplusplus
}
#endif

#endif
