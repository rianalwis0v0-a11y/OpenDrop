# Implementation status after the five follow-on chunks

This update adds real building blocks, not a claim of full AirDrop compatibility.

## 1. TLS transport foundation
- Optional OpenSSL POSIX listener (od_tls_server_serve_once).
- TLS 1.2 minimum, certificate/private-key consistency check, bounded request/response buffers and socket timeouts.
- No plaintext fallback.
- The listener handles one request per invocation and requires the application to supply a request callback.
- It does not implement AirDrop mutual TLS, Apple identity certificates, trust evaluation, client authentication, a long-running accept loop, or certificate provisioning. Windows and non-OpenSSL builds use an explicit unavailable stub.

## 2. HTTP endpoint routing
- Routes POST /Discover, /Ask, and /Upload.
- Validates request framing and the binary-plist media type for /Discover and /Ask.
- Delegates the endpoint body to an application callback and returns a correctly framed HTTP response.
- It deliberately does not fabricate Apple plist schemas or success responses. With no callback it returns 501.
- Full recursive binary-plist support and Apple-specific request/response serialization are still required.

## 3. Approved file receive
- POSIX file receiver uses openat, O_EXCL, O_NOFOLLOW, mode 0600, write completion checks and fsync.
- Requires an explicit approval flag and safe single-component filename.
- Includes regression tests for approval, writing and traversal rejection.
- Windows currently has an explicit unavailable stub. Digest verification, staging/atomic rename, quotas, resumable transfer and Apple /Upload framing are not implemented.

## 4. OWL runtime target
- When the pinned OWL source and Linux runtime dependencies (libpcap, libev and libnl) are present, CMake builds the upstream daemon as opendrop-awdl.
- OWL requires a compatible Wi-Fi adapter with active monitor mode and frame injection, plus elevated network privileges. It is experimental and may disrupt the normal Wi-Fi connection.
- This daemon is a separate user-space process. OpenDrop does not yet supervise it or connect its AWDL IPv6 interface to the HTTPS/discovery services. No Windows AWDL implementation is claimed.

## 5. Android JNI foundation
- Android CMake builds libopendrop_android with JNI methods for build information, AWDL capability and TLS-build status.
- This is a native bridge only. There is no Android app, Java/Kotlin UI, permission flow, foreground service, Wi-Fi Aware integration or BLE wake-up implementation.
- iOS/iPadOS native app integration is not implemented.

## Build verification
Run the CI workflow on the current branch. A queued or running workflow is not a passing build. Linux OWL runtime compilation is conditional on the system packages being detected. Test results are the source of truth.

## Remaining interoperability blockers
1. Complete binary-plist parsing and writing (nested dictionaries/arrays, Unicode strings and required Apple value types).
2. Implement and validate exact Apple /Discover, /Ask, /Upload schemas and authentication from protocol captures and trusted reverse-engineering references.
3. Implement Apple-compatible TLS identity, mutual authentication and trust handling.
4. Connect OWL's awdl0 IPv6 path, Bonjour discovery and HTTPS endpoint into one running driver lifecycle.
5. Implement Android UI/permissions and assess iOS entitlements and platform restrictions.
6. Verify transfers with real Apple hardware and packet captures across supported OS versions.

Do not advertise this repository as fully AirDrop-compatible until these gates pass.
