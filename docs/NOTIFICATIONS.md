# OpenDrop native notifications

## Status

The C notification event contract is implemented. It validates events and
passes them to a supplied platform adapter callback. It does **not** yet show
operating-system notifications: Windows, Linux, Android and Apple native
adapters are separate implementation work.

## Events

The shared C API in `include/opendrop/notifications.h` defines:

- Nearby device discovered
- Incoming share request
- Transfer completed
- Transfer failed
- Transfer cancelled
- Device disconnected

An event can carry a device ID/name, transfer ID, filename, short message,
progress percentage, error code and privacy level. Fields are optional unless
the receiving adapter needs them for its specific presentation.

## Native adapter targets

- **Windows:** Windows notification platform (toast notifications), with
  notification-area UI owned by the desktop tray process.
- **Linux:** `org.freedesktop.Notifications` over the desktop session bus;
  notification-area integration remains part of the tray UI.
- **Android:** `NotificationManager` and notification channels in the app.
- **iOS/iPadOS:** `UserNotifications` in a native app. The portable C core
  can be shared, but the app must provide the Apple platform integration.

Platform glue may use the platform's required ABI or language wrapper. The
protocol/core implementation remains C; this does not introduce Rust.

## Security and privacy rules

1. Discovering a device is informational only. It must never accept a file.
2. An incoming-share notification offers an explicit route to the app's
   accept/decline screen. Acceptance must be checked by the transfer engine,
   not inferred from a notification click.
3. Private notifications must not expose filenames or message contents on a
   lock screen. Adapters should use a generic title/body when privacy is
   `OD_NOTIFICATION_PRIVACY_PRIVATE`.
4. Treat device names, filenames and messages as untrusted text. Never render
   them as HTML or markup.
5. Coalesce repeated nearby-device events and update a single transfer
   notification rather than flooding the notification centre.
6. Notification failure must not change transfer state or bypass consent.

## C API contract

`od_notifications_emit()` validates the event and invokes the supplied
adapter callback. It returns 0 when accepted by the adapter, -1 for invalid
input, or -2 when the adapter reports failure. The callback is synchronous;
adapters that need asynchronous OS APIs should copy the event data before
returning. The caller retains ownership of all event strings.

This API is an event boundary, not an IPC implementation. The controller/tray
cannot yet receive real driver events because driver IPC and transfer state
are not implemented.
