package org.opendrop

import android.Manifest
import android.app.Activity
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.view.Gravity
import android.view.View
import android.widget.Button
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView

class MainActivity : Activity() {
    private lateinit var statusView: TextView
    private lateinit var peerList: LinearLayout
    private lateinit var discovery: NearbyDiscovery

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        discovery = NearbyDiscovery(this) { snapshot -> render(snapshot) }

        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(24, 24, 24, 24)
        }
        root.addView(TextView(this).apply {
            text = "OpenDrop"
            textSize = 30f
        })
        root.addView(TextView(this).apply {
            text = "Find nearby devices using Android Wi-Fi Direct. Both devices need Wi-Fi Direct support and a compatible OpenDrop peer."
            textSize = 15f
            setPadding(0, 8, 0, 16)
        })
        root.addView(Button(this).apply {
            text = "Find nearby devices"
            setOnClickListener { beginDiscovery() }
        })
        root.addView(Button(this).apply {
            text = "Disconnect"
            setOnClickListener { discovery.disconnect() }
        })
        statusView = TextView(this).apply {
            textSize = 15f
            setPadding(0, 16, 0, 16)
        }
        root.addView(statusView)
        root.addView(TextView(this).apply {
            text = "Nearby Wi-Fi Direct devices"
            textSize = 19f
        })
        peerList = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(0, 8, 0, 16)
        }
        root.addView(peerList)
        root.addView(TextView(this).apply {
            text = "Connection status is shown above. File transfer is not enabled yet; connecting does not send anything.\n\n" +
                NearbyCapabilities.inspect(this@MainActivity).summary() + "\n\n" +
                NativeBridge.nativeBuildInfo() + "\nAWDL: " +
                NativeBridge.nativeAwdlStatus()
            textSize = 13f
            setPadding(0, 20, 0, 0)
        })

        val scroll = ScrollView(this).apply { addView(root) }
        setContentView(scroll)
        statusView.text = "Ready. Grant nearby Wi-Fi permission to start discovery."
    }

    override fun onResume() {
        super.onResume()
        discovery.register()
    }

    override fun onPause() {
        discovery.unregister()
        super.onPause()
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
        requestCode: Int,
        permissions: Array<out String>,
        grantResults: IntArray
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == REQUEST_NEARBY_WIFI) {
            if (grantResults.isNotEmpty() &&
                grantResults[0] == PackageManager.PERMISSION_GRANTED) {
                discovery.discover()
            } else {
                statusView.text = "Permission denied. OpenDrop cannot scan Wi-Fi Direct peers without nearby Wi-Fi permission."
            }
        }
    }

    private fun render(snapshot: NearbyDiscovery.Snapshot) {
        statusView.text = buildString {
            append(snapshot.message)
            if (snapshot.connected) {
                append("\nConnected through Wi-Fi Direct.")
                snapshot.groupOwnerAddress?.let { append("\nGroup owner: ").append(it) }
                append("\nThe transfer data channel is not implemented yet.")
            }
        }
        peerList.removeAllViews()
        if (snapshot.peers.isEmpty()) {
            peerList.addView(TextView(this).apply {
                text = "No devices discovered yet."
                textSize = 14f
            })
            return
        }
        snapshot.peers.forEach { peer ->
            val row = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                gravity = Gravity.CENTER_VERTICAL
                setPadding(0, 8, 0, 8)
            }
            row.addView(TextView(this).apply {
                text = peer.name
                textSize = 17f
            })
            row.addView(TextView(this).apply {
                text = peer.status + " · " + peer.address
                textSize = 12f
            })
            row.addView(Button(this).apply {
                text = "Connect"
                isEnabled = !snapshot.connected
                setOnClickListener { discovery.connect(peer.address) }
            })
            peerList.addView(row)
        }
    }

    companion object {
        private const val REQUEST_NEARBY_WIFI = 4102
    }
}
