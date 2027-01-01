# Android backend

Target: Android 10+ initially, with the protocol core built using the Android NDK (C11) and a thin JNI/Kotlin application shell. Use Android's supported Wi-Fi Aware (NAN) or Wi-Fi Direct APIs as OpenDrop-to-OpenDrop transports where available. These are not AWDL and do not provide native Apple AirDrop interoperability. AWDL would require compatible chipset firmware, vendor driver support, and privileged access that stock Android apps generally do not have. Do not require root for the baseline app.

## Android application shell

A minimal Gradle application module now lives in this directory:

- `app/src/main/AndroidManifest.xml` registers a launcher activity and
  `ACTION_SEND` / `ACTION_SEND_MULTIPLE` share targets.
- `ShareEntryActivity.kt` normalizes shared text, links and content URIs.
  It queries provider display names and MIME types and sanitizes filenames.
- `NativeBridge.kt` and `src/platform/android_jni.c` pass the normalized
  bundle through the portable C validator.
- `MainActivity.kt` is an initial status screen.

Build with Android Studio or an installed Android SDK/NDK:

```sh
cd platform/android
gradle :app:assembleDebug
```

The Android Gradle build invokes the repository-root CMake project and builds
only the `opendrop_android` native target. The app targets Android 10 (API 29)
and newer.

**Current limitation:** this is an integration shell, not a usable transfer
client yet. It validates incoming shares and explicitly tells the user that
nearby discovery and sending are not connected. URI content is not yet copied
to app-private staging storage or handed to a foreground transfer service.
There is no Wi-Fi Aware/Bluetooth discovery implementation, recipient picker,
review/send action, or receive flow. Do not advertise this build as able to
send files to other devices.
