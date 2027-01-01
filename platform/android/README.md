# Android backend

Target: Android 10+ initially, with the protocol core built using the Android NDK (C11) and a thin JNI/Kotlin application shell. Use Android's supported Wi-Fi Aware (NAN) or Wi-Fi Direct APIs as OpenDrop-to-OpenDrop transports where available. These are not AWDL and do not provide native Apple AirDrop interoperability. AWDL would require compatible chipset firmware, vendor driver support, and privileged access that stock Android apps generally do not have. Do not require root for the baseline app.

## Android application shell

A Gradle application module lives in this directory:

- `app/src/main/AndroidManifest.xml` registers a launcher activity and
  `ACTION_SEND` / `ACTION_SEND_MULTIPLE` share targets.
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
- `NearbyCapabilities.kt` checks Wi-Fi Aware availability, Wi-Fi Direct
  support, and Bluetooth LE hardware support without starting scans or
  requesting runtime permissions.
- `MainActivity.kt` displays those hardware capabilities and the current
  integration status.

Build with Android Studio or an installed Android SDK/NDK:

```sh
cd platform/android
gradle :app:assembleDebug
```

The Android Gradle build invokes the repository-root CMake project and builds
only the `opendrop_android` native target. The app targets Android 10 (API 29)
and newer.

## Current milestone boundary

The Android share-intent adapter and bounded private-cache staging foundation
are implemented. Hardware capability detection is informational only: it
does not perform discovery. There is still no Wi-Fi Aware publish/subscribe
session, Wi-Fi Direct connection, BLE scan, recipient picker, review/send
action, foreground transfer service, or receive flow. The staged files are
not yet consumed by the transfer engine. Do not advertise this build as able
to send files to other devices.

Wi-Fi Aware and Wi-Fi Direct are OpenDrop-to-OpenDrop transport options. They
are not AWDL and cannot make a stock Android device appear as a native Apple
AirDrop peer. Apple interoperability remains dependent on the separate
AirDrop/AWDL protocol, identity, TLS, and real-hardware work.
