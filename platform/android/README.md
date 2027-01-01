# Android backend

Target: Android 10+ initially, with the protocol core built using the Android NDK (C11) and a thin JNI/Kotlin application shell. The current OpenDrop-to-OpenDrop Android discovery adapter uses Android Wi-Fi Direct (P2P). Wi-Fi Aware and Bluetooth LE are capability-reported only; their session adapters are not implemented. These transports are not AWDL and do not provide native Apple AirDrop interoperability. Do not require root for the baseline app.

## Android application shell

A Gradle application module lives in this directory:

- `app/src/main/AndroidManifest.xml` registers a launcher activity and
  `ACTION_SEND` / `ACTION_SEND_MULTIPLE` share targets, plus the Wi-Fi Direct
  and runtime nearby-device permissions.
- `ShareEntryActivity.kt` normalizes shared text, links and content URIs.
  It reads provider display names and MIME types and sanitizes display names.
- Shared file content is copied promptly into an app-private cache directory;
  provider URIs are never treated as filesystem paths.
- Staging uses generated filenames, streams in bounded chunks, enforces a
  128 MiB per-file limit and 256 MiB per-share limit, and removes partial
  staging data on errors. Staging directories older than 24 hours are cleaned
  on the next share entry.
- `NativeBridge.kt` and `src/platform/android_jni.c` pass the normalized
  bundle through the portable C validator.
- `NearbyDiscovery.kt` registers the Android Wi-Fi P2P broadcasts, requests
  peer discovery, reports peer status, initiates a Wi-Fi Direct connection,
  and reports the group-owner address.
- `MainActivity.kt` requests the appropriate runtime permission
  (`NEARBY_WIFI_DEVICES` on Android 13+, fine location on Android 10–12),
  displays discovered Wi-Fi Direct peers, and allows the user to request a
  connection or disconnect.
- `NearbyCapabilities.kt` checks Wi-Fi Aware availability, Wi-Fi Direct
  support, and Bluetooth LE hardware support.

Build with Android Studio or an installed Android SDK/NDK:

```sh
cd platform/android
gradle :app:assembleDebug
```

The Android Gradle build invokes the repository-root CMake project and builds
only the `opendrop_android` native target. The app targets Android 10 (API 29)
and newer.

## Current milestone boundary

Implemented: Android share-intent intake, bounded private-cache staging,
runtime Wi-Fi Direct permission handling, nearby P2P peer discovery, a peer
list, and a Wi-Fi Direct connection request/disconnect UI.

Important limitations:

- Wi-Fi Direct discovery lists nearby P2P-capable devices. Android does not
  provide an app identity in this peer list, so a listed device is not
  verified to be running OpenDrop.
- A P2P connection is only a network link. The OpenDrop framed socket
  transport, device identity/handshake, secure session, send approval UI,
  staged-file sender, receiver, and transfer progress are not connected yet.
  No file is sent by pressing Connect.
- Discovery and connection require Wi-Fi Direct support on both devices.
  Some Android devices disable or restrict P2P; runtime errors are displayed.
- Wi-Fi Aware and BLE are capability checks only; there is no Aware publish/
  subscribe session or BLE scan.
- The staged files are not yet consumed by the transfer engine. The current
  Android UI must not be advertised as able to send files.

Wi-Fi Direct is an OpenDrop-to-OpenDrop transport option. It is not AWDL and
cannot make a stock Android device appear as a native Apple AirDrop peer.
Apple interoperability remains dependent on separate AirDrop/AWDL protocol,
identity, TLS, and real-hardware work.
