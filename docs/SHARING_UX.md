# OpenDrop sharing experience

OpenDrop supports two entry paths that converge on one recipient-first workflow.

## Path A: system Share menu

1. A user selects content in another application and chooses OpenDrop in the operating system's Share UI.
2. The platform adapter converts the incoming share intent into an `od_share_bundle_t`.
3. OpenDrop opens its nearby-recipient screen with the content already attached.
4. The user selects one or more discovered recipients, reviews the content, and explicitly sends.

## Path B: OpenDrop application

1. The user opens OpenDrop.
2. The nearby-recipient screen is shown first.
3. The user selects a recipient.
4. The user chooses files, photos, text, links, or contacts.
5. The user reviews and explicitly sends.

Both paths use the same bundle representation and transfer/consent pipeline. A selected recipient is never silently sent content merely because an OS share intent was received.

## Portable C contract

- `include/opendrop/share.h` defines a bounded, platform-neutral share bundle.
- `src/core/share.c` validates item types and basic URL/vCard shape.
- `include/opendrop/share_flow.h` and `src/core/share_flow.c` provide the common recipient/content/review/approval state machine for both entry paths. The flow rejects malformed bundles, requires both a recipient and content, and cannot advance to transfer completion without explicit send approval.
- A bundle can hold up to 32 items; each value is bounded to 4095 bytes.
- File values are local paths or platform-provided content references. Android content URIs must be opened by the Android adapter and copied or streamed through a controlled file-descriptor path; the core must not assume a URI is a filesystem path.
- The bundle is an in-process data model, not an IPC wire format and not an Apple AirDrop packet.

Supported item kinds in this foundation: file, plain text, HTTP(S) URL, and vCard contact. Photos and documents enter as file items with their MIME type. Platform adapters remain responsible for permissions, temporary URI grants, file descriptors, and lifetime management.

## Platform integration plan

### Android
Register an Android Sharesheet target for `ACTION_SEND` and `ACTION_SEND_MULTIPLE`; accept `text/plain`, `text/uri-list`, and file/image/document MIME types. Handle `content://` through `ContentResolver` and persist/copy data only after validating granted access. The native C library does not itself register an Android Activity or intent filter.

### Windows
Register supported file and text sharing through the Windows share-target contract when the app shell is implemented. File activation tokens/storage items must be resolved by the Windows adapter. The C core does not currently provide a WinUI share-target host or Explorer context-menu extension.

### Linux
Integrate with the desktop's supported share portal or file-manager "Open With" mechanism. Resolve incoming document URIs/paths in the desktop adapter and pass bounded values into the C core. Portal availability and behavior vary by desktop environment.

### Apple platforms
An iOS Share Extension is a separate platform shell and is not implemented by this C library. It must use the platform extension APIs and transfer approved content into the common bundle model. This does not imply that third-party apps can join Apple's private AirDrop discovery or AWDL implementation.

## Security requirements

- Treat incoming share data, filenames, MIME types, paths, URLs, and vCards as untrusted.
- Do not dereference arbitrary file paths supplied by another process without platform permission checks.
- Keep content in temporary, access-controlled storage until the user confirms the recipient and send action.
- Enforce receiver approval, file-size limits, path validation, and transfer policy in the driver; UI state is not authorization.
- Never serialize this C struct directly as IPC or network data. Define a versioned, length-checked encoding if it crosses a process boundary.
- Contact cards and text can contain private information; show a review step before sending.

## Status

The shared C bundle model, recipient-first state machine, and unit tests are implemented as the first application-independent layer. Native Android, Windows, Linux, and Apple share-target registrations and the recipient-selection UI are not yet implemented. This document describes the intended cross-platform UX, not completed OS integration.
