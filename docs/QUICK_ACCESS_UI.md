# OpenDrop desktop quick-access UI

## User experience

OpenDrop should feel like a native nearby-sharing control, while remaining a normal user-space application.

### Windows

- Run a per-user notification-area icon.
- Clicking it opens a compact native flyout showing OpenDrop on/off state, receive visibility, nearby peers, and active transfers.
- Provide Send file, Pairing requests, Settings, and Quit actions.
- Do not claim to be a native Windows Quick Settings tile unless Microsoft exposes a supported public integration API for that Windows version. The notification-area flyout is the reliable baseline.

### Linux

- Publish a StatusNotifierItem (AppIndicator-compatible) when the desktop supports it.
- Use a GTK/libadwaita flyout with the same information and actions as Windows.
- Provide an accessible application window/menu fallback when the desktop has no tray host.

## Shared UI states

1. Starting / driver unavailable.
2. Ready / not discoverable.
3. Discoverable / searching.
4. Nearby devices found.
5. Pairing request pending (explicit user approval required).
6. Sending / receiving with progress and cancel.
7. Error with a useful explanation.

A peer row should show its display name, platform, and a short device-ID fingerprint. The full ID can be copied from device details. Do not treat the public device ID as authentication.

## Process architecture

- `opendrop-driver`: C user-space backend; owns discovery and transfer state.
- `opendrop-controller`: CLI client and control API.
- `opendrop-tray`: future platform UI host, using native Windows and Linux UI adapters.
- The controller and tray must use authenticated local IPC to the driver (Windows named pipe; Linux Unix-domain socket with restrictive permissions). No unauthenticated network control socket.
- The driver must enforce pairing, receive consent and transfer limits regardless of UI state.

## Implementation status

This document is a UI/IPC specification, not a claim that a tray binary exists. Current controller commands that require driver IPC, discovery or transfer remain unavailable.
