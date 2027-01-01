# Apple AirDrop compatibility architecture

## Compatibility rule

OpenDrop's Apple-facing network traffic must follow the reverse-engineered Apple AirDrop protocol. The private `ODRP` frame format is not an AirDrop protocol and must only be used for local OpenDrop process IPC (if that IPC is retained).

## Protocol layers

1. **BLE discovery and wake-up.** Apple devices may use a proprietary BLE advertisement to wake their AWDL/AirDrop services. Normal mDNS browsing alone is not sufficient to guarantee that an iPhone or Mac will become discoverable. Implement the advertisement only from documented/reverse-engineered evidence and never claim universal BLE wake-up support.
2. **AWDL link.** Apple AirDrop uses Apple Wireless Direct Link. On Linux, OWL is the existing C reference implementation for AWDL. It requires supported Wi-Fi hardware and privileged radio operations. An ordinary TCP socket over the normal LAN is not an equivalent implementation.
3. **Bonjour discovery.** Browse and advertise `_airdrop._tcp.local.` on the AWDL IPv6 link. Preserve service instance, TXT record, IPv6 address and port data. Do not publish a fake service when the AWDL interface is unavailable.
4. **HTTPS session.** Connect to the discovered IPv6 endpoint on the advertised service port (the reference implementation uses 8771). Bind the connection to the AWDL interface. Use TLS and preserve the Apple AirDrop certificate and trust behaviour; a self-signed certificate is not proof of Apple identity.
5. **AirDrop HTTP endpoints.** The reverse-engineered reference implementation uses:
   - `POST /Discover`: binary property-list request and response.
   - `POST /Ask`: binary property-list transfer offer/negotiation.
   - `POST /Upload`: chunked HTTP upload with `application/x-cpio` archive data.
   - Additional endpoints and fields may vary by protocol version and must be confirmed against captures/reference tests.
6. **Authentication and authorization.** Contacts-only mode uses Apple identity material and validation records. Public device identifiers, device names and mDNS TXT fields are not authentication. Never bypass verification and label the result secure.
7. **Transfer lifecycle.** Model offer, user approval, upload, integrity verification, completion, cancellation and failure explicitly. Never auto-accept incoming files. Extract archives into a confined destination and reject path traversal, links escaping the destination, oversized files and malformed archives.

## C implementation plan

Keep the implementation in C11. Separate modules by protocol layer:

- `src/airdrop/bonjour_*.c`: service parsing and discovery.
- `src/airdrop/plist_*.c`: bounded binary/XML property-list encoding and decoding.
- `src/airdrop/http_*.c`: HTTPS client/server and exact AirDrop endpoint semantics.
- `src/airdrop/identity_*.c`: certificate, validation-record and peer trust handling.
- `src/airdrop/transfer_*.c`: state machine, safe archive handling and digest verification.
- `src/platform/*`: BLE, AWDL and OS-specific networking adapters.
- `src/core/protocol.c`: private local IPC only; never used on Apple-facing sockets.

## Platform truth

- **Linux:** OWL is the initial AWDL backend. It requires compatible radio hardware and system privileges. BLE support and the higher-level AirDrop service still need implementation.
- **macOS:** native AWDL and network APIs are available, but platform integration must use supported APIs and entitlements.
- **Windows:** there is no drop-in OWL backend. AWDL radio access needs a separate implementation or a compatible driver/hardware path.
- **Android:** stock Android Wi-Fi Aware/Direct is not AWDL. It can support OpenDrop-native fallback transfers, not Apple AirDrop interoperability. A real AWDL backend depends on chipset/firmware/driver access and Android permissions.
- **iOS/iPadOS:** third-party apps cannot simply replace Apple's system AirDrop service. App Store distribution, sandboxing, entitlements and background execution impose platform constraints. Treat native integration as a separate feasibility track.

## Reference implementations

- [SEEMOO-Lab OWL](https://github.com/SEEMOO-Lab/owl): C implementation of AWDL.
- [SEEMOO-Lab OpenDrop](https://github.com/seemoo-lab/opendrop): reverse-engineered higher-level AirDrop implementation. Its documented flow uses Bonjour `_airdrop._tcp.local.`, IPv6 over AWDL, HTTPS, binary property lists and the `/Discover`, `/Ask` and `/Upload` endpoints.

## Completion criteria

A feature is not considered Apple-compatible until it has protocol-level tests and a real-device interoperability test against current macOS/iOS versions. Unit tests using two OpenDrop peers do not establish Apple compatibility. Report each platform and each capability independently.
