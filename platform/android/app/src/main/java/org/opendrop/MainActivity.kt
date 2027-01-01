package org.opendrop

import android.Manifest
import android.app.Activity
import android.app.AlertDialog
import android.content.Intent
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.text.InputType
import android.view.Gravity
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import java.io.File
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit

class MainActivity : Activity() {
    private lateinit var statusView: TextView
    private lateinit var peerList: LinearLayout
    private lateinit var shareView: TextView
    private lateinit var targetAddressInput: EditText
    private lateinit var pairingCodeInput: EditText
    private lateinit var discovery: NearbyDiscovery
    private lateinit var transfer: SecureTransfer
    private lateinit var updater: AndroidUpdater
    private var lastSnapshot: NearbyDiscovery.Snapshot? = null
    private var stagedSession: String? = null
    private var stagedNames: ArrayList<String> = arrayListOf()
    private var stagedFiles: ArrayList<String> = arrayListOf()
    private var stagedDisplayNames: ArrayList<String> = arrayListOf()
    private var selectedPeer: String? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        consumeShareIntent(intent)
        transfer = SecureTransfer(
            onStatus = { message -> runOnUiThread { statusView.text = message } },
            onIncomingOffer = { name, size -> requestIncomingApproval(name, size) }
        )
        transfer.receiverContextFiles = filesDir
        discovery = NearbyDiscovery(this) { snapshot -> render(snapshot) }

        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(24, 24, 24, 24)
        }
        root.addView(TextView(this).apply { text = "OpenDrop"; textSize = 30f })
        root.addView(Button(this).apply {
            text = if (BuildConfig.FLAVOR == "fdroid") "Updates managed by F-Droid" else "Check for updates"
            isEnabled = BuildConfig.FLAVOR != "fdroid"
            setOnClickListener { if (BuildConfig.FLAVOR != "fdroid") updater.check() }
        })
        root.addView(TextView(this).apply {
            text = "OpenDrop-to-OpenDrop sharing over Wi-Fi Direct. The receiver should be the Wi-Fi Direct group owner."
            textSize = 15f
            setPadding(0, 8, 0, 16)
        })
        root.addView(TextView(this).apply { text = "Share preview"; textSize = 19f })
        shareView = TextView(this).apply {
            textSize = 14f
            setPadding(0, 8, 0, 16)
        }
        root.addView(shareView)
        root.addView(Button(this).apply {
            text = "Find nearby devices"
            setOnClickListener { beginDiscovery() }
        })
        root.addView(Button(this).apply {
            text = "Disconnect"
            setOnClickListener {
                transfer.stop()
                pairingCodeInput.setText("")
                discovery.disconnect()
                selectedPeer = null
            }
        })
        statusView = TextView(this).apply { textSize = 15f; setPadding(0, 16, 0, 16) }
        root.addView(statusView)
        root.addView(TextView(this).apply { text = "Nearby Wi-Fi Direct devices"; textSize = 19f })
        peerList = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(0, 8, 0, 16)
        }
        root.addView(peerList)

        root.addView(TextView(this).apply { text = "Secure transfer"; textSize = 19f })
        targetAddressInput = EditText(this).apply {
            hint = "Receiver group-owner IP address"
            inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_VARIATION_URI
            singleLine = true
        }
        root.addView(targetAddressInput)
        pairingCodeInput = EditText(this).apply {
            hint = "256-bit pairing code"
            inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
            singleLine = true
        }
        root.addView(pairingCodeInput)
        root.addView(Button(this).apply {
            text = "Start secure receiver (group owner)"
            setOnClickListener { startSecureReceiver() }
        })
        root.addView(Button(this).apply {
            text = "Send staged files to receiver"
            setOnClickListener { sendStagedFiles() }
        })
        root.addView(TextView(this).apply {
            text = "Security: a random 256-bit pairing secret authenticates both endpoints with nonce-bound HMAC; AES-256-GCM encrypts transfer records. Share the code privately. This is an OpenDrop protocol, not TLS, and has not had an independent security audit. Received files are stored in app-private storage."
            textSize = 12f
            setPadding(0, 20, 0, 0)
        })
        setContentView(ScrollView(this).apply { addView(root) })
        updateSharePreview()
        statusView.text = "Ready. Discover and connect both devices first."
        if (BuildConfig.FLAVOR != "fdroid") {
            updater = AndroidUpdater(this) { message ->
                if (::statusView.isInitialized) statusView.text = message
            }
            updater.check()
        }
    }

    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        setIntent(intent)
        consumeShareIntent(intent)
        updateSharePreview()
    }

    private fun consumeShareIntent(source: Intent?) {
        if (source == null || !source.hasExtra(EXTRA_STAGING_SESSION)) return
        val suppliedSession = source.getStringExtra(EXTRA_STAGING_SESSION) ?: return
        val stagingRoot = File(cacheDir, "opendrop-share").canonicalFile
        val candidate = File(suppliedSession).canonicalFile
        if (candidate.parentFile != stagingRoot || !candidate.isDirectory) {
            stagedSession = null
            stagedFiles.clear()
            stagedDisplayNames.clear()
            return
        }
        stagedSession = candidate.absolutePath
        stagedNames = source.getStringArrayListExtra(EXTRA_ITEM_NAMES) ?: arrayListOf()
        stagedFiles = source.getStringArrayListExtra(EXTRA_STAGED_FILE_NAMES) ?: arrayListOf()
        stagedDisplayNames = source.getStringArrayListExtra(EXTRA_STAGED_DISPLAY_NAMES) ?: arrayListOf()
    }

    private fun updateSharePreview() {
        shareView.text = if (stagedSession == null) {
            "No incoming share. Use Android's Share menu to send content to OpenDrop."
        } else {
            stagedNames.joinToString("\n") { "• $it" } +
                "\n\n${stagedFiles.size} file(s) staged privately. Text/link-only shares are not transferred by this initial file-transfer milestone."
        }
    }

    override fun onResume() { super.onResume(); discovery.register() }

    override fun onPause() { discovery.unregister(); super.onPause() }

    override fun onDestroy() {
        transfer.stop()
        if (::updater.isInitialized) updater.close()
        super.onDestroy()
    }

    private fun beginDiscovery() {
        val permission = if (Build.VERSION.SDK_INT >= 33) Manifest.permission.NEARBY_WIFI_DEVICES
            else Manifest.permission.ACCESS_FINE_LOCATION
        if (checkSelfPermission(permission) != PackageManager.PERMISSION_GRANTED) {
            requestPermissions(arrayOf(permission), REQUEST_NEARBY_WIFI)
        } else discovery.discover()
    }

    @Deprecated("Uses the platform runtime permission callback for broad API 29+ compatibility")
    override fun onRequestPermissionsResult(requestCode: Int, permissions: Array<out String>, grantResults: IntArray) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode == REQUEST_NEARBY_WIFI) {
            if (grantResults.isNotEmpty() && grantResults[0] == PackageManager.PERMISSION_GRANTED) discovery.discover()
            else statusView.text = "Nearby Wi-Fi permission denied."
        }
    }

    private fun startSecureReceiver() {
        val snapshot = lastSnapshot
        if (snapshot?.connected != true || !snapshot.isGroupOwner) {
            Toast.makeText(this, "Connect first, and make this device the Wi-Fi Direct group owner (receiver).", Toast.LENGTH_LONG).show()
            return
        }
        try {
            val bindAddress = snapshot.groupOwnerAddress
                ?: throw IllegalStateException("Wi-Fi Direct did not provide this receiver's group-owner address.")
            val host = transfer.startReceiver(bindAddress)
            pairingCodeInput.setText(host.pairingCode)
            AlertDialog.Builder(this)
                .setTitle("Secure receiver is ready")
                .setMessage("Share this 256-bit pairing code privately with the sender. Do not post it publicly.\n\n${host.pairingCode}\n\nPort: ${host.port}\nReceived files are saved inside OpenDrop's private app storage.")
                .setPositiveButton("OK", null)
                .show()
        } catch (e: Exception) {
            statusView.text = "Could not start receiver: ${e.message}"
        }
    }

    private fun sendStagedFiles() {
        val snapshot = lastSnapshot
        if (snapshot?.connected != true || snapshot.isGroupOwner) {
            Toast.makeText(this, "Connect as the Wi-Fi Direct client. The receiver must be group owner.", Toast.LENGTH_LONG).show()
            return
        }
        val session = stagedSession?.let(::File)
        if (session == null || !session.isDirectory) {
            Toast.makeText(this, "Share files into OpenDrop first.", Toast.LENGTH_LONG).show()
            return
        }
        val code = pairingCodeInput.text.toString().trim()
        val address = targetAddressInput.text.toString().trim().ifBlank { snapshot.groupOwnerAddress.orEmpty() }
        if (address.isBlank() || code.isBlank()) {
            Toast.makeText(this, "Enter the receiver address and pairing code.", Toast.LENGTH_LONG).show()
            return
        }
        val pairs = stagedFiles.zip(stagedDisplayNames).mapNotNull { (stored, display) ->
            val file = File(session, stored)
            if (file.isFile && file.canonicalFile.parentFile == session.canonicalFile) file to display else null
        }
        if (pairs.isEmpty()) {
            Toast.makeText(this, "This share contains no staged files to send.", Toast.LENGTH_LONG).show()
            return
        }
        try {
            transfer.sendFiles(address, SecureTransfer.DEFAULT_PORT, code, pairs)
        } catch (e: Exception) {
            statusView.text = "Cannot start transfer: ${e.message ?: "invalid pairing code or share"}"
        }
    }

    private fun requestIncomingApproval(name: String, size: Long): Boolean {
        if (isFinishing || isDestroyed) return false
        val latch = CountDownLatch(1)
        var accepted = false
        runOnUiThread {
            if (isFinishing || isDestroyed) {
                latch.countDown()
            } else {
                AlertDialog.Builder(this)
                    .setTitle("Incoming file")
                    .setMessage("Accept '$name' (${size} bytes)?")
                    .setPositiveButton("Accept") { _, _ -> accepted = true; latch.countDown() }
                    .setNegativeButton("Decline") { _, _ -> latch.countDown() }
                    .setOnCancelListener { latch.countDown() }
                    .show()
            }
        }
        return try { latch.await(2, TimeUnit.MINUTES) && accepted } catch (_: InterruptedException) { false }
    }

    private fun render(snapshot: NearbyDiscovery.Snapshot) {
        lastSnapshot = snapshot
        if (snapshot.connected && !snapshot.isGroupOwner && targetAddressInput.text.isNullOrBlank()) {
            targetAddressInput.setText(snapshot.groupOwnerAddress.orEmpty())
        }
        statusView.text = buildString {
            append(snapshot.message)
            if (snapshot.connected) {
                append("\nWi-Fi Direct group owner: ").append(snapshot.groupOwnerAddress ?: "unknown")
                append(if (snapshot.isGroupOwner) "\nThis device is group owner (receiver role)." else "\nThis device is group client (sender role).")
            }
        }
        peerList.removeAllViews()
        if (snapshot.peers.isEmpty()) {
            peerList.addView(TextView(this).apply { text = "No devices discovered yet."; textSize = 14f })
            return
        }
        snapshot.peers.forEach { peer ->
            val row = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER_VERTICAL; setPadding(0, 8, 0, 8) }
            row.addView(TextView(this).apply { text = peer.name; textSize = 17f })
            row.addView(TextView(this).apply { text = peer.status + " · " + peer.address; textSize = 12f })
            row.addView(Button(this).apply {
                text = "Connect as receiver (prefer group owner)"
                isEnabled = !snapshot.connected
                setOnClickListener {
                    selectedPeer = peer.address
                    discovery.connect(peer.address, 15)
                }
            })
            row.addView(Button(this).apply {
                text = "Connect as sender (prefer group client)"
                isEnabled = !snapshot.connected
                setOnClickListener {
                    selectedPeer = peer.address
                    discovery.connect(peer.address, 0)
                }
            })
            peerList.addView(row)
        }
    }

    companion object {
        const val EXTRA_STAGING_SESSION = "org.opendrop.extra.STAGING_SESSION"
        const val EXTRA_ITEM_NAMES = "org.opendrop.extra.ITEM_NAMES"
        const val EXTRA_STAGED_FILE_NAMES = "org.opendrop.extra.STAGED_FILE_NAMES"
        const val EXTRA_STAGED_DISPLAY_NAMES = "org.opendrop.extra.STAGED_DISPLAY_NAMES"
        private const val REQUEST_NEARBY_WIFI = 4102
    }
}
