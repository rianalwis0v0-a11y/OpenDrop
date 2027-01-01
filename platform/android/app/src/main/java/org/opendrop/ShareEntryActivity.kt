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
import java.util.Locale

class ShareEntryActivity : Activity() {
    private data class Item(val type: Int, val name: String, val mime: String, val value: String)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val result = normalizeShare(intent)
        val valid = result.first.isNotEmpty() && NativeBridge.nativeValidateShare(
            2,
            result.first.map { it.type }.toIntArray(),
            result.first.map { it.name }.toTypedArray(),
            result.first.map { it.mime }.toTypedArray(),
            result.first.map { it.value }.toTypedArray()
        )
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
                result.first.joinToString("\n") { "• " + it.name } +
                    "\n\nYour content was validated. Nearby recipient discovery " +
                    "and sending are not connected yet. Nothing has been sent."
            } else {
                result.second.ifBlank { "The content type or size is unsupported." }
            }
        })
        setContentView(root)
    }

    private fun normalizeShare(source: Intent): Pair<List<Item>, String> {
        if (source.action != Intent.ACTION_SEND &&
            source.action != Intent.ACTION_SEND_MULTIPLE) {
            return Pair(emptyList(), "Unsupported share action.")
        }
        val items = mutableListOf<Item>()
        val text = source.getCharSequenceExtra(Intent.EXTRA_TEXT)?.toString()
        if (!text.isNullOrBlank()) {
            val trimmed = text.trim()
            val type = if (trimmed.startsWith("https://", true) ||
                trimmed.startsWith("http://", true)) 3 else 2
            items.add(Item(type, if (type == 3) "Shared link" else "Shared text",
                if (type == 3) "text/uri-list" else "text/plain", trimmed))
        }

        val streams = readStreams(source)
        for (uri in streams) {
            if (items.size >= 32) return Pair(emptyList(), "Too many shared items.")
            val mime = contentResolver.getType(uri) ?: "application/octet-stream"
            val name = displayName(uri)
            items.add(Item(1, name, mime.lowercase(Locale.ROOT), uri.toString()))
        }
        if (items.isEmpty()) return Pair(emptyList(), "No supported text or files were provided.")
        return Pair(items, "")
    }

    @Suppress("DEPRECATION")
    private fun readStreams(source: Intent): List<Uri> {
        if (source.action == Intent.ACTION_SEND_MULTIPLE) {
            return if (Build.VERSION.SDK_INT >= 33) {
                source.getParcelableArrayListExtra(Intent.EXTRA_STREAM, Uri::class.java).orEmpty()
            } else {
                source.getParcelableArrayListExtra<Uri>(Intent.EXTRA_STREAM).orEmpty()
            }
        }
        val uri = if (Build.VERSION.SDK_INT >= 33) {
            source.getParcelableExtra(Intent.EXTRA_STREAM, Uri::class.java)
        } else {
            source.getParcelableExtra<Uri>(Intent.EXTRA_STREAM)
        }
        return listOfNotNull(uri)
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
}
