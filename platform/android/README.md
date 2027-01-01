# Android backend

Target: Android 10+ initially, with the protocol core built using the Android NDK (C11) and a thin JNI/Kotlin application shell. Use Android's supported Wi-Fi Aware (NAN) or Wi-Fi Direct APIs as OpenDrop-to-OpenDrop transports where available. These are not AWDL and do not provide native Apple AirDrop interoperability. AWDL would require compatible chipset firmware, vendor driver support, and privileged access that stock Android apps generally do not have. Do not require root for the baseline app.
