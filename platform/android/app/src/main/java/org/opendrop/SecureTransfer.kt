package org.opendrop

import android.util.Base64
import java.io.BufferedInputStream
import java.io.BufferedOutputStream
import java.io.DataInputStream
import java.io.DataOutputStream
import java.io.File
import java.io.FileOutputStream
import java.net.InetSocketAddress
import java.net.ServerSocket
import java.net.Socket
import java.security.MessageDigest
import java.security.SecureRandom
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import javax.crypto.Cipher
import javax.crypto.Mac
import javax.crypto.spec.GCMParameterSpec
import javax.crypto.spec.SecretKeySpec

/**
 * OpenDrop Android v1 authenticated transfer channel.
 *
 * Both peers must exchange the randomly generated 256-bit pairing secret out
 * of band. A fresh nonce-bound HMAC handshake authenticates both endpoints;
 * AES-256-GCM protects every application record. No certificate authority or
 * unauthenticated fallback is used. This is an OpenDrop protocol, not TLS or
 * Apple's AirDrop TLS profile.
 */
internal class SecureTransfer(
    private val onStatus: (String) -> Unit,
    private val onIncomingOffer: (String, Long) -> Boolean
) {
    data class Host(val pairingCode: String, val port: Int)

    @Volatile private var server: ServerSocket? = null
    @Volatile private var closed = false
    private val random = SecureRandom()

    fun startReceiver(bindAddress: String, port: Int = DEFAULT_PORT): Host {
        check(server == null) { "Receiver is already running." }
        val secret = ByteArray(32).also(random::nextBytes)
        val code = Base64.encodeToString(secret, Base64.URL_SAFE or Base64.NO_WRAP or Base64.NO_PADDING)
        secret.fill(0)
        val listener = ServerSocket()
        listener.reuseAddress = false
        listener.bind(InetSocketAddress(bindAddress, port), 1)
        server = listener
        closed = false
        Thread({
            onStatus("Secure receiver listening on TCP $port. Share the pairing code privately.")
            try {
                while (!closed) {
                    val socket = listener.accept()
                    receiveOne(socket, code)
                }
            } catch (e: Exception) {
                if (!closed) onStatus("Receiver stopped: ${e.message ?: "network error"}")
            }
        }, "opendrop-receiver").apply { isDaemon = true; start() }
        return Host(code, port)
    }

    fun sendFiles(host: String, port: Int, pairingCode: String, files: List<Pair<File, String>>) {
        require(files.isNotEmpty()) { "There are no staged files to send." }
        require(files.size <= 32) { "Too many files in one share." }
        require(files.all { it.first.isFile && it.first.length() <= MAX_FILE_BYTES } &&
            files.sumOf { it.first.length() } <= MAX_SESSION_BYTES) { "Share exceeds transfer size limits." }
        val secret = decodeSecret(pairingCode)
        Thread({
            try {
                Socket().use { socket ->
                    socket.connect(InetSocketAddress(host, port), CONNECT_TIMEOUT_MS)
                    socket.soTimeout = IO_TIMEOUT_MS
                    val input = DataInputStream(BufferedInputStream(socket.getInputStream()))
                    val output = DataOutputStream(BufferedOutputStream(socket.getOutputStream()))
                    val crypto = clientHandshake(input, output, secret)
                    secret.fill(0)
                    files.forEach { entry ->
                        val file = entry.first
                        val displayName = safeName(entry.second)
                        if (!file.isFile || !file.canRead()) throw IllegalArgumentException("Cannot read staged file.")
                        val offer = java.io.ByteArrayOutputStream()
                        DataOutputStream(offer).use { data ->
                            data.writeByte(MSG_OFFER)
                            data.writeUTF(displayName)
                            data.writeLong(file.length())
                        }
                        val requestId = files.indexOf(entry) + 1
                        crypto.write(output, encodeFrame(MSG_OFFER, requestId, offer.toByteArray()))
                        val reply = decodeFrame(crypto.read(input))
                        if (reply.requestId != requestId)
                            throw SecurityException("Receiver response request ID mismatch.")
                        if (reply.type == MSG_REJECT) throw IllegalStateException("Receiver declined ${file.name}.")
                        if (reply.type != MSG_ACCEPT || reply.payload.isNotEmpty())
                            throw SecurityException("Invalid receiver response.")
                        onStatus("Sending ${file.name}…")
                        file.inputStream().buffered().use { source ->
                            val buffer = ByteArray(CHUNK_SIZE)
                            while (true) {
                                val count = source.read(buffer)
                                if (count < 0) break
                                val chunk = java.io.ByteArrayOutputStream(count + 1)
                                chunk.write(MSG_DATA)
                                chunk.write(buffer, 0, count)
                                crypto.write(output, encodeFrame(MSG_DATA, requestId, chunk.toByteArray()))
                            }
                        }
                        crypto.write(output, encodeFrame(MSG_COMPLETE, requestId, ByteArray(0)))
                        val stored = decodeFrame(crypto.read(input))
                        if (stored.type != MSG_COMPLETE || stored.requestId != requestId ||
                            !stored.payload.contentEquals(FILE_STORED))
                            throw SecurityException("Receiver did not confirm the saved file.")
                    }
                    crypto.write(output, encodeFrame(MSG_COMPLETE, 0, SESSION_END))
                    val finished = decodeFrame(crypto.read(input))
                    if (finished.type != MSG_COMPLETE || finished.requestId != 0 ||
                        !finished.payload.contentEquals(SESSION_STORED))
                        throw SecurityException("Receiver did not confirm the session.")
                    onStatus("Receiver confirmed that all selected files were saved.")
                }
            } catch (e: Exception) {
                onStatus("Transfer failed: ${e.message ?: e.javaClass.simpleName}")
            } finally {
                secret.fill(0)
            }
        }, "opendrop-sender").apply { isDaemon = true; start() }
    }

    fun stop() {
        closed = true
        try { server?.close() } catch (_: Exception) {}
        server = null
    }

    private fun receiveOne(socket: Socket, code: String) {
        socket.use {
            try {
                socket.soTimeout = IO_TIMEOUT_MS
                val input = DataInputStream(BufferedInputStream(socket.getInputStream()))
                val output = DataOutputStream(BufferedOutputStream(socket.getOutputStream()))
                val secret = decodeSecret(code)
                val crypto = try {
                    serverHandshake(input, output, secret)
                } finally {
                    secret.fill(0)
                }
                var totalReceived = 0L
                while (true) {
                    val message = decodeFrame(crypto.read(input))
                    when (message.type) {
                        MSG_OFFER -> {
                            if (message.requestId <= 0) throw SecurityException("Invalid offer request ID.")
                            val data = DataInputStream(message.payload.inputStream())
                            val name = safeName(data.readUTF())
                            val length = data.readLong()
                            if (data.available() != 0 || length < 0 || length > MAX_FILE_BYTES ||
                                totalReceived + length > MAX_SESSION_BYTES)
                                throw SecurityException("Invalid file offer or session quota exceeded.")
                            val destinationDir = File(receivedRoot(), "OpenDrop").apply {
                                if (!exists() && !mkdirs()) throw IllegalStateException("Cannot create receive directory.")
                            }
                            val usedStorage = destinationDir.listFiles()?.filter { it.isFile }?.sumOf { it.length() } ?: 0L
                            if (usedStorage + length > MAX_RECEIVED_STORAGE_BYTES)
                                throw SecurityException("OpenDrop receive-storage quota exceeded.")
                            val accepted = onIncomingOffer(name, length)
                            crypto.write(output, encodeFrame(
                                if (accepted) MSG_ACCEPT else MSG_REJECT,
                                message.requestId,
                                ByteArray(0)
                            ))
                            if (!accepted) continue
                            val temporary = File(destinationDir, ".opendrop-${java.util.UUID.randomUUID()}.part")
                            var destinationName = uniqueName(destinationDir, name)
                            var received = 0L
                            try {
                                if (!temporary.createNewFile()) throw IllegalStateException("Cannot create temporary receive file.")
                                FileOutputStream(temporary, false).use { fileOut ->
                                    var finished = false
                                    while (!finished) {
                                        val frame = decodeFrame(crypto.read(input))
                                        if (frame.requestId != message.requestId)
                                            throw SecurityException("Transfer request ID mismatch.")
                                        when (frame.type) {
                                            MSG_DATA -> {
                                                val bytes = frame.payload.size
                                                if (bytes <= 0 || received + bytes > length)
                                                    throw SecurityException("File data exceeds its offer.")
                                                fileOut.write(frame.payload)
                                                received += bytes
                                            }
                                            MSG_COMPLETE -> {
                                                if (frame.payload.isNotEmpty() || received != length)
                                                    throw SecurityException("File length mismatch.")
                                                fileOut.fd.sync()
                                                finished = true
                                            }
                                            else -> throw SecurityException("Unexpected transfer record.")
                                        }
                                    }
                                }
                                var destination = File(destinationDir, destinationName)
                                while (destination.exists()) {
                                    destinationName = uniqueName(destinationDir, name)
                                    destination = File(destinationDir, destinationName)
                                }
                                if (!temporary.renameTo(destination))
                                    throw IllegalStateException("Could not atomically finalize received file.")
                            } catch (e: Exception) {
                                temporary.delete()
                                throw e
                            }
                            totalReceived += received
                            crypto.write(output, encodeFrame(MSG_COMPLETE, message.requestId, FILE_STORED))
                            onStatus("Received ${destinationName} (${received} bytes) in app-private storage.")
                        }
                        MSG_COMPLETE -> {
                            if (message.requestId != 0 || !message.payload.contentEquals(SESSION_END))
                                throw SecurityException("Invalid session completion record.")
                            crypto.write(output, encodeFrame(MSG_COMPLETE, 0, SESSION_STORED))
                            onStatus("Sender finished the transfer session.")
                            return
                        }
                        else -> throw SecurityException("Unexpected message from peer.")
                    }
                }
            } catch (e: Exception) {
                onStatus("Incoming transfer failed: ${e.message ?: e.javaClass.simpleName}")
            }
        }
    }


    private data class Frame(val type: Int, val requestId: Int, val payload: ByteArray)

    /** Byte-for-byte compatible with include/opendrop/protocol.h's 16-byte ODRP header. */
    private fun encodeFrame(type: Int, requestId: Int, payload: ByteArray): ByteArray {
        require(type in 1..10 && requestId >= 0 && payload.size <= ODRP_MAX_PAYLOAD) {
            "Invalid ODRP frame."
        }
        return java.nio.ByteBuffer.allocate(ODRP_HEADER_SIZE + payload.size)
            .put("ODRP".toByteArray(Charsets.US_ASCII))
            .putShort(ODRP_VERSION.toShort())
            .putShort(type.toShort())
            .putInt(payload.size)
            .putInt(requestId)
            .put(payload)
            .array()
    }

    private fun decodeFrame(bytes: ByteArray): Frame {
        if (bytes.size < ODRP_HEADER_SIZE) throw SecurityException("Truncated ODRP frame.")
        val buffer = java.nio.ByteBuffer.wrap(bytes)
        val magic = ByteArray(4).also { buffer.get(it) }
        if (!magic.contentEquals("ODRP".toByteArray(Charsets.US_ASCII)))
            throw SecurityException("Invalid ODRP magic.")
        val version = buffer.short.toInt() and 0xffff
        val type = buffer.short.toInt() and 0xffff
        val payloadLength = buffer.int
        val requestId = buffer.int
        if (version != ODRP_VERSION || type !in 1..10 || payloadLength < 0 ||
            payloadLength > ODRP_MAX_PAYLOAD || requestId < 0 ||
            payloadLength != buffer.remaining())
            throw SecurityException("Invalid ODRP frame header or length.")
        return Frame(type, requestId, ByteArray(payloadLength).also { buffer.get(it) })
    }

    private fun receivedRoot(): File = receiverContextFiles
        ?: throw IllegalStateException("Receiver storage is not configured.")

    // Set by the activity before starting the receiver.
    @Volatile var receiverContextFiles: File? = null

    private fun clientHandshake(input: DataInputStream, output: DataOutputStream, secret: ByteArray): RecordCrypto {
        val clientNonce = ByteArray(32).also(random::nextBytes)
        output.write(clientNonce); output.flush()
        val serverNonce = ByteArray(32).also { input.readFully(it) }
        val key = sessionKey(secret, clientNonce, serverNonce)
        val expected = mac(key, "server-auth".toByteArray())
        val clientProof = mac(key, "client-auth".toByteArray())
        output.write(clientProof); output.flush()
        val received = ByteArray(32).also { input.readFully(it) }
        if (!MessageDigest.isEqual(expected, received)) throw SecurityException("Peer authentication failed.")
        val encryptionKey = mac(key, "opendrop-aes-256-gcm".toByteArray())
        key.fill(0)
        return RecordCrypto(encryptionKey)
    }

    private fun serverHandshake(input: DataInputStream, output: DataOutputStream, secret: ByteArray): RecordCrypto {
        val clientNonce = ByteArray(32).also { input.readFully(it) }
        val serverNonce = ByteArray(32).also(random::nextBytes)
        output.write(serverNonce); output.flush()
        val key = sessionKey(secret, clientNonce, serverNonce)
        val received = ByteArray(32).also { input.readFully(it) }
        val expected = mac(key, "client-auth".toByteArray())
        if (!MessageDigest.isEqual(expected, received)) throw SecurityException("Peer authentication failed.")
        output.write(mac(key, "server-auth".toByteArray())); output.flush()
        val encryptionKey = mac(key, "opendrop-aes-256-gcm".toByteArray())
        key.fill(0)
        return RecordCrypto(encryptionKey)
    }

    private fun sessionKey(secret: ByteArray, client: ByteArray, server: ByteArray): ByteArray =
        mac(secret, "OpenDrop-v1".toByteArray() + client + server)

    private fun mac(key: ByteArray, value: ByteArray): ByteArray {
        val hmac = Mac.getInstance("HmacSHA256")
        hmac.init(SecretKeySpec(key, "HmacSHA256"))
        return hmac.doFinal(value)
    }

    private fun decodeSecret(code: String): ByteArray {
        val decoded = try { Base64.decode(code.trim(), Base64.URL_SAFE or Base64.NO_WRAP or Base64.NO_PADDING) }
        catch (_: IllegalArgumentException) { throw SecurityException("Invalid pairing code.") }
        if (decoded.size != 32) throw SecurityException("Pairing code must be the full 256-bit code.")
        return decoded
    }

    private fun safeName(value: String): String {
        val name = value.substringAfterLast('/').substringAfterLast('\\')
            .filter { it >= ' ' && it != '\u007f' }.take(180)
        if (name.isBlank() || name == "." || name == "..") throw SecurityException("Unsafe filename.")
        return name
    }

    private fun uniqueName(dir: File, name: String): String {
        if (!File(dir, name).exists()) return name
        val dot = name.lastIndexOf('.').takeIf { it > 0 } ?: name.length
        val base = name.substring(0, dot)
        val ext = name.substring(dot)
        var i = 1
        while (File(dir, "$base ($i)$ext").exists()) i++
        return "$base ($i)$ext"
    }

    private class RecordCrypto(private val key: ByteArray) {
        private val random = SecureRandom()
        private var sendCounter = 0L
        private var receiveCounter = 0L
        fun write(output: DataOutputStream, plain: ByteArray) {
            require(plain.size <= MAX_RECORD_BYTES) { "Record too large." }
            val counted = java.nio.ByteBuffer.allocate(8 + plain.size)
                .putLong(sendCounter++).put(plain).array()
            val nonce = ByteArray(12).also(random::nextBytes)
            val cipher = Cipher.getInstance("AES/GCM/NoPadding")
            cipher.init(Cipher.ENCRYPT_MODE, SecretKeySpec(key, "AES"), GCMParameterSpec(128, nonce))
            cipher.updateAAD(nonce)
            val encrypted = cipher.doFinal(counted)
            output.writeInt(nonce.size + encrypted.size)
            output.write(nonce)
            output.write(encrypted)
            output.flush()
        }
        fun read(input: DataInputStream): ByteArray {
            val size = input.readInt()
            if (size !in 52..(MAX_RECORD_BYTES + 36)) throw SecurityException("Invalid encrypted record size.")
            val nonce = ByteArray(12).also { input.readFully(it) }
            val encrypted = ByteArray(size - 12).also { input.readFully(it) }
            val cipher = Cipher.getInstance("AES/GCM/NoPadding")
            cipher.init(Cipher.DECRYPT_MODE, SecretKeySpec(key, "AES"), GCMParameterSpec(128, nonce))
            cipher.updateAAD(nonce)
            val counted = cipher.doFinal(encrypted)
            if (counted.size < 8) throw SecurityException("Invalid encrypted record.")
            val buffer = java.nio.ByteBuffer.wrap(counted)
            val sequence = buffer.long
            if (sequence != receiveCounter++) throw SecurityException("Replayed or out-of-order transfer record.")
            return ByteArray(counted.size - 8).also { buffer.get(it) }
        }
    }

    companion object {
        const val DEFAULT_PORT = 42424
        private const val CONNECT_TIMEOUT_MS = 10_000
        private const val IO_TIMEOUT_MS = 120_000
        private const val CHUNK_SIZE = 64 * 1024
        private const val MAX_RECORD_BYTES = 65_552
        private const val MAX_FILE_BYTES = 128L * 1024L * 1024L
        private const val MAX_SESSION_BYTES = 256L * 1024L * 1024L
        private const val MAX_RECEIVED_STORAGE_BYTES = 512L * 1024L * 1024L
        private const val MSG_OFFER = 4
        private const val MSG_ACCEPT = 5
        private const val MSG_REJECT = 6
        private const val MSG_DATA = 7
        private const val MSG_COMPLETE = 8
        private const val ODRP_VERSION = 1
        private const val ODRP_HEADER_SIZE = 16
        private const val ODRP_MAX_PAYLOAD = 1024 * 1024
        private val FILE_STORED = "stored".toByteArray(Charsets.US_ASCII)
        private val SESSION_END = "session-end".toByteArray(Charsets.US_ASCII)
        private val SESSION_STORED = "session-stored".toByteArray(Charsets.US_ASCII)
    }
}
