# OpenDrop native notifications

## Status

The platform-neutral C event contract and first desktop adapters are
implemented. Linux submits notifications through `notify-send` to the active
Freedesktop notification service. Windows submits native notification-area
balloon notifications through the Win32 Shell_NotifyIcon API. These are real
desktop notifications, but the Windows implementation is not the newer
Windows App SDK toast API.

Android and iOS/iPadOS adapters are not implemented yet. Driver/controller IPC
and real discovery/transfer event production are also not implemented, so
normal OpenDrop activity does not yet generate these notifications
automatically.

## Smoke test

Build OpenDrop on a supported desktop, then run:

```sh
./build/opendrop-driver --notify-test
```

On Windows Visual Studio builds:

```powershell
.\build\Debug\opendrop-driver.exe --notify-test
```

Linux requires `notify-send` and a running desktop notification service in
the logged-in graphical session. On Windows, the test uses the Windows
notification area shell API. The test emits a harmless nearby-device sample;
it does not discover a device or initiate a transfer.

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

- **Windows:** Win32 Shell_NotifyIcon notification-area balloon adapter
  implemented; migrate to Windows App SDK toast notifications in a later
  desktop UI milestone.
- **Linux:** `notify-send` command-line adapter implemented; it delegates to
  the desktop's `org.freedesktop.Notifications` service.
- **Android:** `NotificationManager` and notification channels in the app;
  not implemented yet.
- **iOS/iPadOS:** `UserNotifications` in a native app; not implemented yet.

Platform glue may use the platform's required ABI or language wrapper. The
protocol/core implementation remains C; this does not introduce Rust.

## Security and privacy rules

1. Discovering a device is informational only. It must never accept a file.
2. An incoming-share notification offers an explicit route to the app's
   accept/decline screen. Acceptance must be checked by the transfer engine,
   not inferred from a notification click.
3. Private notifications must not expose filenames or message contents on a
   lock screen. Adapters use a generic body when privacy is
   `OD_NOTIFICATION_PRIVACY_PRIVATE`.
4. Treat device names, filenames and messages as untrusted text. Never render
   them as HTML or markup. The Linux adapter passes each argument directly to
   `exec`, not through a shell.
5. Coalesce repeated nearby-device events and update a single transfer
   notification rather than flooding the notification centre. Coalescing is
   not yet implemented.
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
