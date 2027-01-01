package org.opendrop

import android.Manifest
import android.app.Activity
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.view.Gravity
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import java.io.File

class MainActivity : Activity() {
    private lateinit var statusView: TextView
    private lateinit var peerList: LinearLayout
    private lateinit var shareView: TextView
    private lateinit var discovery: NearbyDiscovery
    private var stagedSession: String? = null
    private var stagedNames: ArrayList<String> = arrayListOf()
    private var selectedPeer: String? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        discovery = NearbyDiscovery(this) { snapshot -> render(snapshot) }
        consumeShareIntent(intent)

        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(24, 24, 24, 24)
        }
        root.addView(TextView(this).apply { text = "OpenDrop"; textSize = 30f })
        root.addView(TextView(this).apply {
            text = "Choose a nearby device, review the shared content, and approve transfers only when the secure transport is available."
            textSize = 15f
            setPadding(0, 8, 0, 16)
        })
        root.addView(TextView(this).apply { text = "Share preview"; textSize = 19f })
        shareView = TextView(this).apply {
            textSize = 14f
            setPadding(0, 8, 0, 16)
            text = if (stagedSession == null) "No incoming share. Use Android's Share menu to send content to OpenDrop."
                else stagedNames.joinToString("\n") { "• $it" } +
                    "\n\nContent is staged privately on this device. Nothing has been sent."
        }
        root.addView(shareView)
        root.addView(Button(this).apply {
            text = "Find nearby devices"
            setOnClickListener { beginDiscovery() }
        })
        root.addView(Button(this).apply {
            text = "Disconnect"
            setOnClickListener { discovery.disconnect(); selectedPeer = null }
        })
        statusView = TextView(this).apply {
            textSize = 15f
            setPadding(0, 16, 0, 16)
        }
        root.addView(statusView)
        root.addView(TextView(this).apply { text = "Nearby Wi-Fi Direct devices"; textSize = 19f })
        peerList = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(0, 8, 0, 16)
        }
        root.addView(peerList)
        root.addView(TextView(this).apply {
            text = "Wi-Fi Direct discovery does not authenticate peer identity. The secure transfer channel and actual file sending are not enabled in this build. Connecting does not send files.\n\n" +
                NearbyCapabilities.inspect(this@MainActivity).summary() + "\n\n" +
                NativeBridge.nativeBuildInfo() + "\nAWDL: " + NativeBridge.nativeAwdlStatus()
            textSize = 13f
            setPadding(0, 20, 0, 0)
        })
        setContentView(ScrollView(this).apply { addView(root) })
        statusView.text = "Ready. Grant nearby Wi-Fi permission to start discovery."
    }

    override fun onNewIntent(intent: android.content.Intent) {
        super.onNewIntent(intent)
        setIntent(intent)
        consumeShareIntent(intent)
        shareView.text = if (stagedSession == null) "No incoming share."
            else stagedNames.joinToString("\n") { "• $it" } +
                "\n\nContent is staged privately on this device. Nothing has been sent."
    }

    private fun consumeShareIntent(source: android.content.Intent?) {
        if (source == null || !source.hasExtra(EXTRA_STAGING_SESSION)) return
        stagedSession = source.getStringExtra(EXTRA_STAGING_SESSION)
        stagedNames = source.getStringArrayListExtra(EXTRA_ITEM_NAMES) ?: arrayListOf()
    }

    override fun onResume() {
        super.onResume()
        discovery.register()
    }

    override fun onPause() {
        discovery.unregister()
        super.onPause()
    }

    override fun onDestroy() {
        // Keep staged data until explicit cancellation or cache expiry.
        super.onDestroy()
    }

    private fun beginDiscovery() {
        val permission = nearbyPermission()
        if (checkSelfPermission(permission) != PackageManager.PERMISSION_GRANTED) {
            requestPermissions(arrayOf(permission), REQUEST_NEARBY_WIFI)
            return
        }
        discovery.discover()
    }

    private fun nearbyPermission(): String =
        if (Build.VERSION.SDK_INT >= 33) Manifest.permission.NEARBY_WIFI_DEVICES
        else Manifest.permission.ACCESS_FINE_LOCATION

    @Deprecated("Uses the platform runtime permission callback for broad API 29+ compatibility")
    override fun onRequestPermissionsResult(
        requestCode: Int, permissions: Array<out String>, grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == REQUEST_NEARBY_WIFI) {
            if (grantResults.isNotEmpty() && grantResults[0] == PackageManager.PERMISSION_GRANTED)
                discovery.discover()
            else statusView.text = "Permission denied. OpenDrop cannot scan Wi-Fi Direct peers without nearby Wi-Fi permission."
        }
    }

    private fun render(snapshot: NearbyDiscovery.Snapshot) {
        statusView.text = buildString {
            append(snapshot.message)
            if (snapshot.connected) {
                append("\nConnected through Wi-Fi Direct.")
                snapshot.groupOwnerAddress?.let { append("\nGroup owner: ").append(it) }
                append("\nPeer identity is not verified. No data transfer has started.")
            }
        }
        peerList.removeAllViews()
        if (snapshot.peers.isEmpty()) {
            peerList.addView(TextView(this).apply { text = "No devices discovered yet."; textSize = 14f })
            return
        }
        snapshot.peers.forEach { peer ->
            val row = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                gravity = Gravity.CENTER_VERTICAL
                setPadding(0, 8, 0, 8)
            }
            row.addView(TextView(this).apply { text = peer.name; textSize = 17f })
            row.addView(TextView(this).apply { text = peer.status + " · " + peer.address; textSize = 12f })
            row.addView(Button(this).apply {
                text = if (selectedPeer == peer.address) "Selected / connect again" else "Connect"
                isEnabled = !snapshot.connected
                setOnClickListener { selectedPeer = peer.address; discovery.connect(peer.address) }
            })
            peerList.addView(row)
        }
    }

    companion object {
        const val EXTRA_STAGING_SESSION = "org.opendrop.extra.STAGING_SESSION"
        const val EXTRA_ITEM_NAMES = "org.opendrop.extra.ITEM_NAMES"
        private const val REQUEST_NEARBY_WIFI = 4102
    }
}
