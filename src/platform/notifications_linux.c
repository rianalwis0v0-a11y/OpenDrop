#define _POSIX_C_SOURCE 200809L
#include "opendrop/platform_notifications.h"

#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *event_title(od_notification_type_t type)
{
    switch (type) {
    case OD_NOTIFY_DEVICE_NEARBY: return "OpenDrop: Device nearby";
    case OD_NOTIFY_INCOMING_REQUEST: return "OpenDrop: Incoming share";
    case OD_NOTIFY_TRANSFER_COMPLETED: return "OpenDrop: Transfer complete";
    case OD_NOTIFY_TRANSFER_FAILED: return "OpenDrop: Transfer failed";
    case OD_NOTIFY_TRANSFER_CANCELLED: return "OpenDrop: Transfer cancelled";
    case OD_NOTIFY_DEVICE_DISCONNECTED: return "OpenDrop: Device disconnected";
    default: return "OpenDrop";
    }
}

static const char *event_body(const od_notification_event_t *event)
{
    if (event->privacy == OD_NOTIFICATION_PRIVACY_PRIVATE)
        return "Open OpenDrop to view details.";
    if (event->message != NULL && event->message[0] != '\0')
        return event->message;
    if (event->type == OD_NOTIFY_INCOMING_REQUEST)
        return "A device wants to share a file. Review it in OpenDrop.";
    if (event->type == OD_NOTIFY_DEVICE_NEARBY)
        return event->device_name != NULL ? event->device_name : "A device is nearby.";
    if (event->filename != NULL && event->filename[0] != '\0')
        return event->filename;
    return "Open OpenDrop for details.";
}

int od_platform_notification_show(const od_notification_event_t *event)
{
    pid_t child;
    int status;
    pid_t waited;

    if (event == NULL || event->type < OD_NOTIFY_DEVICE_NEARBY ||
        event->type > OD_NOTIFY_DEVICE_DISCONNECTED ||
        event->progress_percent > 100u)
        return -1;

    child = fork();
    if (child < 0)
        return -1;
    if (child == 0) {
        execlp("notify-send", "notify-send", "--app-name=OpenDrop",
               "--urgency=normal", event_title(event->type),
               event_body(event), (char *)NULL);
        _exit(127);
    }
    do {
        waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
    if (waited < 0)
        return -1;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0 ? 0 : -1;
}

int od_platform_notification_sink(const od_notification_event_t *event,
                                  void *context)
{
    (void)context;
    return od_platform_notification_show(event);
}
