package org.opendrop

import android.content.Context
import android.content.pm.PackageManager
import android.net.wifi.aware.WifiAwareManager

/**
 * Reports platform transport capabilities without starting scans or requesting
 * location/nearby-device permissions. Availability is not proof that a peer is
 * discoverable; the selected transport still needs an active session adapter.
 */
internal object NearbyCapabilities {
    data class Snapshot(
        val wifiAwareSupported: Boolean,
        val wifiAwareAvailable: Boolean,
        val wifiDirectSupported: Boolean,
        val bleSupported: Boolean
    ) {
        fun summary(): String = buildList {
            add("Wi-Fi Aware: " + if (wifiAwareAvailable) "available" else if (wifiAwareSupported) "supported, currently unavailable" else "not supported")
            add("Wi-Fi Direct: " + if (wifiDirectSupported) "supported" else "not supported")
            add("Bluetooth LE: " + if (bleSupported) "supported" else "not supported")
        }.joinToString("\n")
    }

    fun inspect(context: Context): Snapshot {
        val manager = context.getSystemService(WifiAwareManager::class.java)
        val awareSupported = context.packageManager.hasSystemFeature(PackageManager.FEATURE_WIFI_AWARE)
        return Snapshot(
            wifiAwareSupported = awareSupported,
            wifiAwareAvailable = awareSupported && manager?.isAvailable == true,
            wifiDirectSupported = context.packageManager.hasSystemFeature(PackageManager.FEATURE_WIFI_DIRECT),
            bleSupported = context.packageManager.hasSystemFeature(PackageManager.FEATURE_BLUETOOTH_LE)
        )
    }
}
