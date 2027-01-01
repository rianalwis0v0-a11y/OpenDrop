#ifndef OPENDROP_PLATFORM_NOTIFICATIONS_H
#define OPENDROP_PLATFORM_NOTIFICATIONS_H

#include "opendrop/notifications.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Display one event using the current user's native desktop notification UI.
 * Returns 0 on successful submission, -1 on unsupported/error.
 * The function never accepts or declines a transfer.
 */
int od_platform_notification_show(const od_notification_event_t *event);

/* Signature-compatible adapter for od_notifications_emit(). */
int od_platform_notification_sink(const od_notification_event_t *event,
                                  void *context);

#ifdef __cplusplus
}
#endif

#endif
