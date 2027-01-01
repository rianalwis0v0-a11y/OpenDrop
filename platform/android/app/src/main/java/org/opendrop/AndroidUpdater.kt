package org.opendrop

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.provider.Settings
import androidx.core.content.FileProvider
import org.json.JSONObject
import java.io.File
import java.io.FileOutputStream
import java.net.HttpURLConnection
import java.net.URL
import java.security.MessageDigest
import java.util.concurrent.Executors

/**
 * Checks the official OpenDrop release manifest, downloads a matching Android APK,
 * verifies its exact length and SHA-256, then hands installation to Android.
 * Android always controls the final install confirmation.
 */
class AndroidUpdater(private val activity: Activity, private val report: (String) -> Unit) {
    private val worker = Executors.newSingleThreadExecutor()
    private val manifestUrl = URL("https://github.com/rianalwis0v0-a11y/OpenDrop/releases/latest/download/index.json")
    private val maxManifestBytes = 256 * 1024
    private val maxApkBytes = 512L * 1024L * 1024L

    fun check() {
        report("Checking for updates…")
        worker.execute {
            try {
                val manifestBytes = downloadBytes(manifestUrl, maxManifestBytes.toLong())
                val root = JSONObject(String(manifestBytes, Charsets.UTF_8))
                require(root.getInt("schema_version") == 1) { "Unsupported update manifest." }
                require(root.getString("product") == "OpenDrop") { "Unexpected update product." }
                val latest = root.getString("version")
                require(latest.matches(Regex("[0-9]+\\.[0-9]+\\.[0-9]+(?:-[0-9A-Za-z.-]+)?"))) {
                    "Invalid version in update manifest."
                }
                val installed = activity.packageManager.getPackageInfo(activity.packageName, 0).versionName ?: "0.0.0"
                if (compareVersions(latest, installed) <= 0) {
                    post("OpenDrop is up to date (v$installed).")
                    return@execute
                }
                val assets = root.getJSONObject("platforms").getJSONArray("android-universal")
                require(assets.length() in 1..4) { "No Android release asset found." }
                var chosen: JSONObject? = null
                for (i in 0 until assets.length()) {
                    val candidate = assets.getJSONObject(i)
                    if (candidate.optString("name").endsWith(".apk")) { chosen = candidate; break }
                }
                val asset = chosen ?: error("Android APK missing from update manifest.")
                val uri = URL(asset.getString("url"))
                require(uri.protocol == "https" && uri.host == "github.com" &&
                    uri.path.startsWith("/rianalwis0v0-a11y/OpenDrop/releases/download/")) {
                    "Rejected untrusted update URL."
                }
                val expectedSize = asset.getLong("size")
                require(expectedSize in 1..maxApkBytes) { "APK size is outside the allowed limit." }
                val expectedHash = asset.getString("sha256").lowercase()
                require(expectedHash.matches(Regex("[0-9a-f]{64}"))) { "Invalid SHA-256 in manifest." }
                post("Downloading OpenDrop v$latest…")
                val apkPart = File(activity.cacheDir, "opendrop-update-$latest.apk.part")
                val apk = File(activity.cacheDir, "opendrop-update-$latest.apk")
                apkPart.delete()
                val digest = MessageDigest.getInstance("SHA-256")
                var total = 0L
                val connection = open(uri)
                try {
                    require(connection.contentLengthLong == -1L || connection.contentLengthLong == expectedSize) {
                        "Download length does not match manifest."
                    }
                    connection.inputStream.use { input ->
                        FileOutputStream(apkPart).use { output ->
                            val buffer = ByteArray(64 * 1024)
                            while (true) {
                                val n = input.read(buffer)
                                if (n < 0) break
                                total += n
                                require(total <= expectedSize && total <= maxApkBytes) { "APK exceeds expected size." }
                                digest.update(buffer, 0, n)
                                output.write(buffer, 0, n)
                            }
                            output.fd.sync()
                        }
                    }
                } finally {
                    connection.disconnect()
                }
                require(total == expectedSize) { "Downloaded APK has the wrong size." }
                require(digest.digest().joinToString("") { "%02x".format(it.toInt() and 0xff) } == expectedHash) {
                    "APK SHA-256 verification failed."
                }
                require(apkPart.renameTo(apk)) { "Could not finalize verified APK." }
                post("Verified OpenDrop v$latest. Preparing Android installer…")
                activity.runOnUiThread {
                    try {
                        if (Build.VERSION.SDK_INT >= 26 &&
                            !activity.packageManager.canRequestPackageInstalls()) {
                            val settings = Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                                Uri.parse("package:" + activity.packageName))
                            activity.startActivity(settings)
                            report("Enable 'Allow from this source' for OpenDrop, then tap Check for updates again.")
                            return@runOnUiThread
                        }
                        val contentUri = FileProvider.getUriForFile(
                            activity, activity.packageName + ".updates", apk
                        )
                        val install = Intent(Intent.ACTION_VIEW).apply {
                            setDataAndType(contentUri, "application/vnd.android.package-archive")
                            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_ACTIVITY_NEW_TASK)
                        }
                        activity.startActivity(install)
                        report("Android installer opened. Review and approve the update to install it.")
                    } catch (e: Exception) {
                        report("Could not open Android installer: ${e.message}")
                    }
                }
            } catch (e: Exception) {
                post("Update check failed: ${e.message ?: "unknown error"}")
            }
        }
    }

    fun close() { worker.shutdownNow() }

    private fun post(message: String) = activity.runOnUiThread { report(message) }

    private fun downloadBytes(url: URL, limit: Long): ByteArray {
        val connection = open(url)
        try {
            val length = connection.contentLengthLong
            require(length == -1L || length <= limit) { "Manifest is too large." }
            val output = java.io.ByteArrayOutputStream()
            connection.inputStream.use { input ->
                val buffer = ByteArray(8192)
                while (true) {
                    val n = input.read(buffer)
                    if (n < 0) break
                    require(output.size().toLong() + n <= limit) { "Manifest is too large." }
                    output.write(buffer, 0, n)
                }
            }
            return output.toByteArray()
        } finally { connection.disconnect() }
    }

    private fun open(url: URL, redirects: Int = 0): HttpURLConnection {
        require(redirects <= 5) { "Too many update redirects." }
        val connection = (url.openConnection() as HttpURLConnection).apply {
            connectTimeout = 15000
            readTimeout = 30000
            instanceFollowRedirects = false
            requestMethod = "GET"
        }
        connection.connect()
        if (connection.responseCode in 300..399) {
            val location = connection.getHeaderField("Location") ?: error("Missing redirect location.")
            connection.disconnect()
            val redirected = URL(url, location)
            require(redirected.protocol == "https" && redirected.host in setOf("github.com", "objects.githubusercontent.com", "release-assets.githubusercontent.com")) {
                "Rejected update redirect host."
            }
            return open(redirected, redirects + 1)
        }
        require(connection.responseCode == HttpURLConnection.HTTP_OK) {
            "Server returned HTTP ${connection.responseCode}."
        }
        return connection
    }

    private fun compareVersions(a: String, b: String): Int {
        fun core(value: String) = value.substringBefore('-').split('.').map { it.toLongOrNull() ?: 0L }
        val left = core(a)
        val right = core(b)
        for (i in 0..2) {
            val cmp = left.getOrElse(i) { 0L }.compareTo(right.getOrElse(i) { 0L })
            if (cmp != 0) return cmp
        }
        val aPre = a.substringAfter('-', "").split('.').filter { it.isNotEmpty() }
        val bPre = b.substringAfter('-', "").split('.').filter { it.isNotEmpty() }
        if (aPre.isEmpty() && bPre.isNotEmpty()) return 1
        if (aPre.isNotEmpty() && bPre.isEmpty()) return -1
        for (i in 0 until minOf(aPre.size, bPre.size)) {
            val x = aPre[i]
            val y = bPre[i]
            val xn = x.toLongOrNull()
            val yn = y.toLongOrNull()
            val cmp = when {
                xn != null && yn != null -> xn.compareTo(yn)
                xn != null -> -1
                yn != null -> 1
                else -> x.compareTo(y)
            }
            if (cmp != 0) return cmp
        }
        return aPre.size.compareTo(bPre.size)
    }
}
