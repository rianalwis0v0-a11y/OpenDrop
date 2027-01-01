package org.opendrop

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.os.Build
import android.provider.OpenableColumns
import android.view.Gravity
import android.widget.LinearLayout
import android.widget.TextView
import java.io.File
import java.io.FileOutputStream
import java.io.IOException
import java.util.Locale
import java.util.UUID

class ShareEntryActivity : Activity() {
    private data class Item(val type: Int, val name: String, val mime: String, val value: String)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val staged = stageShare(intent)
        val items = staged.first
        val valid = items.isNotEmpty() && NativeBridge.nativeValidateShare(
            2,
            items.map { it.type }.toIntArray(),
            items.map { it.name }.toTypedArray(),
            items.map { it.mime }.toTypedArray(),
            items.map { it.value }.toTypedArray()
        )
        if (!valid && staged.second != null) staged.second?.deleteRecursively()
        if (valid && staged.second != null) {
            val handoff = Intent(this, MainActivity::class.java).apply {
                addFlags(Intent.FLAG_ACTIVITY_CLEAR_TOP or Intent.FLAG_ACTIVITY_SINGLE_TOP)
                putExtra(MainActivity.EXTRA_STAGING_SESSION, staged.second!!.absolutePath)
                putStringArrayListExtra(
                    MainActivity.EXTRA_ITEM_NAMES,
                    ArrayList(items.map { it.name })
                )
                val fileItems = items.filter { it.type == 1 }
                putStringArrayListExtra(
                    MainActivity.EXTRA_STAGED_FILE_NAMES,
                    ArrayList(fileItems.map { File(it.value).name })
                )
                putStringArrayListExtra(
                    MainActivity.EXTRA_STAGED_DISPLAY_NAMES,
                    ArrayList(fileItems.map { it.name })
                )
            }
            startActivity(handoff)
            finish()
            return
        }

        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(28, 28, 28, 28)
        }
        root.addView(TextView(this).apply {
            textSize = 25f
            text = if (valid) "Ready to share" else "Couldn't read this share"
        })
        root.addView(TextView(this).apply {
            textSize = 16f
            setPadding(0, 16, 0, 0)
            text = if (valid) {
                items.joinToString("\n") { "• " + it.name } +
                    "\n\nContent copied into private temporary storage and validated. " +
                    "Nearby recipient discovery and sending are not connected yet. " +
                    "Nothing has been sent."
            } else {
                staged.third.ifBlank { "The content type, size, or file could not be read." }
            }
        })
        setContentView(root)
    }

    private fun stageShare(source: Intent): Triple<List<Item>, File?, String> {
        if (source.action != Intent.ACTION_SEND &&
            source.action != Intent.ACTION_SEND_MULTIPLE) {
            return Triple(emptyList(), null, "Unsupported share action.")
        }

        cleanExpiredStaging()
        val session = File(cacheDir, "opendrop-share/${UUID.randomUUID()}")
        if (!session.mkdirs()) return Triple(emptyList(), null, "Couldn't create private staging storage.")

        val items = mutableListOf<Item>()
        var totalBytes = 0L
        try {
            val text = source.getCharSequenceExtra(Intent.EXTRA_TEXT)?.toString()
            if (!text.isNullOrBlank()) {
                val trimmed = text.trim()
                val isUrl = trimmed.startsWith("https://", true) ||
                    trimmed.startsWith("http://", true)
                val normalized = if (isUrl) normalizeHttpScheme(trimmed) else trimmed
                items.add(Item(
                    if (isUrl) 3 else 2,
                    if (isUrl) "Shared link" else "Shared text",
                    if (isUrl) "text/uri-list" else "text/plain",
                    normalized
                ))
            }

            for ((index, uri) in readStreams(source).withIndex()) {
                if (items.size >= MAX_ITEMS) throw IOException("Too many shared items.")
                val mime = (contentResolver.getType(uri) ?: "application/octet-stream")
                    .substringBefore(';').trim().lowercase(Locale.ROOT)
                val displayName = displayName(uri)
                val stagedFile = File(session, safeStagedName(index, displayName))
                val remaining = MAX_TOTAL_BYTES - totalBytes
                if (remaining <= 0L) throw IOException("Shared content exceeds the 256 MiB limit.")
                val copied = copyBounded(uri, stagedFile, minOf(MAX_ITEM_BYTES, remaining))
                totalBytes += copied
                items.add(Item(1, displayName, mime, stagedFile.absolutePath))
            }

            if (items.isEmpty()) throw IOException("No supported text or files were provided.")
            if (!NativeBridge.nativeValidateShare(
                    2,
                    items.map { it.type }.toIntArray(),
                    items.map { it.name }.toTypedArray(),
                    items.map { it.mime }.toTypedArray(),
                    items.map { it.value }.toTypedArray()
                )) throw IOException("The shared content failed validation.")
            return Triple(items, session, "")
        } catch (error: Exception) {
            session.deleteRecursively()
            return Triple(emptyList(), null, error.message ?: "Couldn't stage shared content.")
        }
    }

    private fun copyBounded(uri: Uri, destination: File, limit: Long): Long {
        val parent = destination.parentFile?.canonicalFile
            ?: throw IOException("Invalid staging destination.")
        val root = File(cacheDir, "opendrop-share").canonicalFile
        if (parent != root && !parent.path.startsWith(root.path + File.separator)) {
            throw IOException("Invalid staging path.")
        }

        var copied = 0L
        val input = contentResolver.openInputStream(uri)
            ?: throw IOException("The shared file provider returned no data.")
        input.use { source ->
            FileOutputStream(destination, false).use { output ->
                val buffer = ByteArray(64 * 1024)
                while (true) {
                    val count = source.read(buffer)
                    if (count < 0) break
                    copied += count
                    if (copied > limit) throw IOException("A shared file exceeds the 128 MiB limit.")
                    output.write(buffer, 0, count)
                }
                output.fd.sync()
            }
        }
        return copied
    }

    private fun safeStagedName(index: Int, original: String): String {
        val extension = original.substringAfterLast('.', "")
            .lowercase(Locale.ROOT)
            .takeIf { it.matches(Regex("[a-z0-9]{1,12}")) }
        return "item-%02d".format(Locale.ROOT, index) +
            if (extension == null) ".bin" else ".$extension"
    }

    private fun normalizeHttpScheme(value: String): String {
        return when {
            value.startsWith("https://", true) -> "https://" + value.substring(8)
            value.startsWith("http://", true) -> "http://" + value.substring(7)
            else -> value
        }
    }

    private fun cleanExpiredStaging() {
        val root = File(cacheDir, "opendrop-share")
        root.listFiles()?.forEach { directory ->
            if (System.currentTimeMillis() - directory.lastModified() > STAGING_TTL_MS) {
                directory.deleteRecursively()
            }
        }
    }

    @Suppress("DEPRECATION")
    private fun readStreams(source: Intent): List<Uri> {
        if (source.action == Intent.ACTION_SEND_MULTIPLE) {
            val streams = if (Build.VERSION.SDK_INT >= 33) {
                source.getParcelableArrayListExtra(Intent.EXTRA_STREAM, Uri::class.java).orEmpty()
            } else {
                source.getParcelableArrayListExtra<Uri>(Intent.EXTRA_STREAM).orEmpty()
            }
            return if (streams.isNotEmpty()) streams else clipDataUris(source)
        }
        val uri = if (Build.VERSION.SDK_INT >= 33) {
            source.getParcelableExtra(Intent.EXTRA_STREAM, Uri::class.java)
        } else {
            source.getParcelableExtra<Uri>(Intent.EXTRA_STREAM)
        }
        return if (uri != null) listOf(uri) else clipDataUris(source)
    }

    private fun clipDataUris(source: Intent): List<Uri> {
        val clip = source.clipData ?: return emptyList()
        return (0 until clip.itemCount).mapNotNull { index ->
            clip.getItemAt(index).uri
        }
    }

    private fun displayName(uri: Uri): String {
        var name = "shared-file"
        contentResolver.query(uri, arrayOf(OpenableColumns.DISPLAY_NAME), null, null, null)
            ?.use { cursor ->
                if (cursor.moveToFirst()) {
                    val index = cursor.getColumnIndex(OpenableColumns.DISPLAY_NAME)
                    if (index >= 0) name = cursor.getString(index) ?: name
                }
            }
        name = name.substringAfterLast('/').substringAfterLast('\\')
            .filter { it >= ' ' && it != '\u007f' }
            .take(255)
        return name.ifBlank { "shared-file" }
    }

    companion object {
        private const val MAX_ITEMS = 32
        private const val MAX_ITEM_BYTES = 128L * 1024L * 1024L
        private const val MAX_TOTAL_BYTES = 256L * 1024L * 1024L
        private const val STAGING_TTL_MS = 24L * 60L * 60L * 1000L
    }
}
