# Android backend

Target: Android 10+ (API 29+) using the portable C11 core and a Kotlin application shell. OpenDrop-to-OpenDrop discovery and data transfer currently use Android Wi-Fi Direct (P2P). Wi-Fi Aware and Bluetooth LE remain capability-reported only. Wi-Fi Direct is not AWDL and does not provide native Apple AirDrop interoperability.

## Application and sharing

- The manifest registers the launcher and Android `ACTION_SEND` / `ACTION_SEND_MULTIPLE` share targets.
- `ShareEntryActivity.kt` accepts text, links, and content URIs. Files are copied to app-private staging; provider URIs are never treated as filesystem paths.
- Staging uses generated filenames, bounded streaming, a 128 MiB per-file limit, a 256 MiB per-share limit, and 24-hour cleanup.
- The share handoff passes only staged-file basenames and display names. `MainActivity` verifies that the staged directory is inside the app's own `cache/opendrop-share` directory before using it.
- `NativeBridge.kt` and `src/platform/android_jni.c` validate normalized share metadata with the C core.
- `NearbyDiscovery.kt` discovers Wi-Fi Direct peers and reports connection state and group-owner role.

## Authenticated socket transfer

`SecureTransfer.kt` implements an Android TCP data channel on port 42424:

1. Connect the receiving device with **Connect as receiver (prefer group owner)**. Connect the sending device with **Connect as sender (prefer group client)**. Android negotiates the group-owner role; verify the displayed role on both devices. The receiver must be the group owner. Tap **Start secure receiver** after connecting.
2. The receiver generates a fresh random 256-bit pairing secret. Share it with the sender over a separate trusted channel; do not post it publicly.
3. The sending device must be the Wi-Fi Direct group client. Share files into OpenDrop, enter the receiver's group-owner IP and pairing code, then tap **Send staged files**.
4. A nonce-bound mutual HMAC-SHA256 handshake authenticates possession of the pairing secret. AES-256-GCM encrypts and authenticates every record. Encrypted records include sequence counters to reject replay and reordering.
5. The receiver displays an approval prompt for each file. Accepted files are written to temporary files in app-private storage, checked against the offered length, fsynced, and renamed into place. The receiver sends an acknowledgement only after the file is finalized.
6. Per-file, per-session, and receive-storage limits are enforced. Existing filenames are not intentionally overwritten.

The pairing secret is a one-session-style manually distributed credential, but it remains valid while that receiver is running. Stop the receiver or disconnect when finished. Received files are stored under the app-private `files/OpenDrop` directory; they are not automatically exposed in public Downloads.

## Security and implementation boundaries

- This is an experimental OpenDrop application-layer protocol using Android's standard cryptographic primitives. It is **not TLS**, has not had an independent cryptographic/security audit, and is not Apple's TLS or AirDrop authentication protocol. It does not currently provide forward secrecy: compromise of the pairing secret can expose recorded sessions made with that secret. Do not use it for highly sensitive data until it has undergone independent review.
- The TCP listener binds to the Wi-Fi Direct group-owner address, not every network interface. Authentication proves that the remote endpoint possesses the out-of-band pairing secret; it does not establish a persistent device identity or a trusted contact identity.
- The receiver must be group owner and the sender group client in this initial Android transport implementation. Reverse-direction role negotiation is not implemented.
- The current transport sends staged files. Text-only and URL-only shares are displayed but not transferred yet.
- The Android transport emits and parses the same 16-byte ODRP v1 frame header as the C core, inside its authenticated encrypted records. The Android socket/crypto adapter itself is currently Kotlin rather than JNI-linked C. Cross-platform Linux, Windows, and macOS socket interoperability remains outstanding.
- Wi-Fi Aware and BLE have no session/data transport implementation.
- Wi-Fi Direct discovery lists P2P-capable devices; the peer list itself does not prove that a device runs OpenDrop.

## Build

```sh
cd platform/android
gradle :app:assembleDebug
```

The Android Gradle build invokes the repository-root CMake project and builds the `opendrop_android` native target. The project targets Android 10 (API 29) and newer.

## Apple interoperability

Wi-Fi Direct does not make Android appear as a native Apple AirDrop peer. Apple interoperability still requires the AWDL/Bonjour path, complete Apple request and binary-plist schemas, Apple identity and trust handling, and validation against real Apple hardware. No Apple interoperability claim should be made based on the Android P2P transfer implementation.


## Distribution variants

The Android Gradle project defines two distribution flavors:

- `standard`: includes the GitHub release updater. It checks the official `index.json`, verifies the APK size and SHA-256, and hands installation to Android for user approval.
- `fdroid`: disables the in-app APK updater and removes `REQUEST_INSTALL_PACKAGES`; updates are managed by the F-Droid client. This avoids the GitHub-signed APK updater conflicting with F-Droid's signing key.

Build them with:

```sh
gradle :app:assembleStandardDebug
gradle :app:assembleFdroidRelease
```

The F-Droid flavor is a preparation for submission, not evidence that OpenDrop has been accepted into F-Droid. Official inclusion requires a metadata merge request to the F-Droid data repository and successful review/builds. Alpha releases are GitHub prereleases and are not intended for the main F-Droid repository.
