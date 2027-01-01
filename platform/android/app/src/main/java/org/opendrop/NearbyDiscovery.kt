package org.opendrop

import android.Manifest
import android.app.Activity
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.pm.PackageManager
import android.net.wifi.p2p.WifiP2pConfig
import android.net.wifi.p2p.WifiP2pDevice
import android.net.wifi.p2p.WifiP2pDeviceList
import android.net.wifi.p2p.WifiP2pInfo
import android.net.wifi.p2p.WifiP2pManager
import android.os.Build
import android.os.Looper

/**
 * Wi-Fi Direct peer discovery and connection adapter.
 *
 * This is OpenDrop-to-OpenDrop discovery, not Apple AWDL/AirDrop discovery.
 * A successful P2P connection is only the network link. SecureTransfer adds
 * the separate authenticated and encrypted OpenDrop data channel.
 */
internal class NearbyDiscovery(
    private val activity: Activity,
    private val onChanged: (Snapshot) -> Unit
) {
    data class Peer(val name: String, val address: String, val status: String)
    data class Snapshot(
        val message: String,
        val peers: List<Peer>,
        val connected: Boolean,
        val groupOwnerAddress: String?,
        val isGroupOwner: Boolean
    )

    private val manager =
        activity.getSystemService(Context.WIFI_P2P_SERVICE) as? WifiP2pManager
    private val channel = manager?.initialize(activity, Looper.getMainLooper(), null)
    private var registered = false
    private var peers: List<Peer> = emptyList()
    private var message = "Nearby discovery has not started."
    private var connected = false
    private var groupOwnerAddress: String? = null
    private var isGroupOwner = false

    private val receiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context, intent: Intent) {
            when (intent.action) {
                WifiP2pManager.WIFI_P2P_STATE_CHANGED_ACTION -> {
                    val enabled = intent.getIntExtra(
                        WifiP2pManager.EXTRA_WIFI_STATE,
                        WifiP2pManager.WIFI_P2P_STATE_DISABLED
                    ) == WifiP2pManager.WIFI_P2P_STATE_ENABLED
                    message = if (enabled) "Wi-Fi Direct is enabled." else "Turn on Wi-Fi to discover nearby devices."
                    publish()
                }
                WifiP2pManager.WIFI_P2P_PEERS_CHANGED_ACTION -> requestPeers()
                WifiP2pManager.WIFI_P2P_CONNECTION_CHANGED_ACTION -> requestConnectionInfo()
                WifiP2pManager.WIFI_P2P_DISCOVERY_CHANGED_ACTION -> {
                    val state = intent.getIntExtra(
                        WifiP2pManager.EXTRA_DISCOVERY_STATE,
                        WifiP2pManager.WIFI_P2P_DISCOVERY_STOPPED
                    )
                    message = if (state == WifiP2pManager.WIFI_P2P_DISCOVERY_STARTED)
                        "Searching for nearby OpenDrop devices…"
                    else "Discovery is idle."
                    publish()
                }
            }
        }
    }

    fun register() {
        if (registered) return
        val filter = IntentFilter().apply {
            addAction(WifiP2pManager.WIFI_P2P_STATE_CHANGED_ACTION)
            addAction(WifiP2pManager.WIFI_P2P_PEERS_CHANGED_ACTION)
            addAction(WifiP2pManager.WIFI_P2P_CONNECTION_CHANGED_ACTION)
            addAction(WifiP2pManager.WIFI_P2P_DISCOVERY_CHANGED_ACTION)
        }
        if (Build.VERSION.SDK_INT >= 33) {
            activity.registerReceiver(receiver, filter, Context.RECEIVER_EXPORTED)
        } else {
            @Suppress("DEPRECATION")
            activity.registerReceiver(receiver, filter)
        }
        registered = true
    }

    fun unregister() {
        if (!registered) return
        try {
            activity.unregisterReceiver(receiver)
        } catch (_: IllegalArgumentException) {
            // Already unregistered by the host lifecycle.
        }
        registered = false
    }

    fun discover() {
        if (!hasPermission()) {
            message = "Nearby Wi-Fi permission is required before discovery."
            publish()
            return
        }
        if (manager == null || channel == null) {
            message = "This device does not expose the Wi-Fi Direct service."
            publish()
            return
        }
        manager.discoverPeers(channel, object : WifiP2pManager.ActionListener {
            override fun onSuccess() {
                message = "Discovery request accepted. Looking for nearby OpenDrop devices…"
                publish()
            }
            override fun onFailure(reason: Int) {
                message = "Discovery failed: " + failureText(reason)
                publish()
            }
        })
    }

    fun connect(address: String, groupOwnerIntent: Int = 0) {
        if (!hasPermission()) {
            message = "Nearby Wi-Fi permission is required before connecting."
            publish()
            return
        }
        if (manager == null || channel == null) {
            message = "Wi-Fi Direct is unavailable."
            publish()
            return
        }
        val peer = peers.firstOrNull { it.address == address }
        if (peer == null) {
            message = "That peer is no longer in the discovery list. Search again."
            publish()
            return
        }
        if (groupOwnerIntent !in 0..15) {
            message = "Invalid Wi-Fi Direct group-owner preference."
            publish()
            return
        }
        val config = WifiP2pConfig().apply {
            deviceAddress = peer.address
            this.groupOwnerIntent = groupOwnerIntent
        }
        manager.connect(channel, config, object : WifiP2pManager.ActionListener {
            override fun onSuccess() {
                message = "Connection request sent to ${peer.name}. Waiting for the other device…"
                publish()
            }
            override fun onFailure(reason: Int) {
                message = "Connection failed: " + failureText(reason)
                publish()
            }
        })
    }

    fun disconnect() {
        if (!hasPermission() || manager == null || channel == null) return
        manager.removeGroup(channel, object : WifiP2pManager.ActionListener {
            override fun onSuccess() {
                connected = false
                groupOwnerAddress = null
                isGroupOwner = false
                message = "Disconnected from the Wi-Fi Direct group."
                publish()
            }
            override fun onFailure(reason: Int) {
                message = "Disconnect failed: " + failureText(reason)
                publish()
            }
        })
    }

    private fun requestPeers() {
        if (!hasPermission() || manager == null || channel == null) return
        manager.requestPeers(channel) { list: WifiP2pDeviceList ->
            peers = list.deviceList.map { device ->
                Peer(device.deviceName.ifBlank { "OpenDrop device" },
                    device.deviceAddress, statusText(device.status))
            }.sortedBy { it.name.lowercase() }
            message = if (peers.isEmpty()) {
                "No Wi-Fi Direct peers found yet. Both devices need Wi-Fi and OpenDrop discovery."
            } else {
                "Found ${peers.size} nearby Wi-Fi Direct peer(s)."
            }
            publish()
        }
    }

    private fun requestConnectionInfo() {
        if (!hasPermission() || manager == null || channel == null) return
        manager.requestConnectionInfo(channel) { info: WifiP2pInfo ->
            connected = info.groupFormed
            groupOwnerAddress = if (info.groupFormed) info.groupOwnerAddress?.hostAddress else null
            isGroupOwner = info.groupFormed && info.isGroupOwner
            message = if (connected) {
                "Wi-Fi Direct connection established. OpenDrop secure transfer can now be started."
            } else {
                "No active Wi-Fi Direct connection."
            }
            publish()
        }
    }

    private fun hasPermission(): Boolean {
        val permission = if (Build.VERSION.SDK_INT >= 33) {
            Manifest.permission.NEARBY_WIFI_DEVICES
        } else {
            Manifest.permission.ACCESS_FINE_LOCATION
        }
        return activity.checkSelfPermission(permission) == PackageManager.PERMISSION_GRANTED
    }

    private fun failureText(reason: Int): String = when (reason) {
        WifiP2pManager.ERROR -> "internal Wi-Fi Direct error"
        WifiP2pManager.P2P_UNSUPPORTED -> "Wi-Fi Direct is not supported"
        WifiP2pManager.BUSY -> "Wi-Fi Direct is busy; try again"
        else -> "platform error $reason"
    }

    private fun statusText(status: Int): String = when (status) {
        WifiP2pDevice.AVAILABLE -> "Available"
        WifiP2pDevice.INVITED -> "Invited"
        WifiP2pDevice.CONNECTED -> "Connected"
        WifiP2pDevice.FAILED -> "Failed"
        WifiP2pDevice.UNAVAILABLE -> "Unavailable"
        else -> "Unknown"
    }

    private fun publish() {
        onChanged(Snapshot(message, peers, connected, groupOwnerAddress, isGroupOwner))
    }
}
