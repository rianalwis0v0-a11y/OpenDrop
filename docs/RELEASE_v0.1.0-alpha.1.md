# OpenDrop v0.1.0-alpha.1

**Status: experimental pre-release. Source-code preview only.**

OpenDrop is a C11 peer-to-peer file-sharing project. This first alpha publishes the architecture and protocol-building foundations for a cross-platform implementation. It is not a finished AirDrop replacement and has not been validated for end-to-end transfers with Apple devices.

## Included in this alpha

- Separate user-space `opendrop-driver` and `opendrop-controller` executables.
- Portable C core, persistent random device identifier, and bounded private ODRP IPC framing.
- Initial AirDrop discovery metadata, DNS-SD PTR/SRV/TXT parsing, and Linux IPv4 mDNS query/receive foundation.
- Bounded binary-plist scalar dictionary reader and bounded HTTP/1.1 request parser.
- Incoming request approval/expiry state machine, endpoint routing foundation, strict CPIO newc reader, and transfer-offer validation.
- Optional OpenSSL TLS listener foundation (TLS 1.2 minimum) and approved POSIX file receiver.
- Pinned upstream OWL AWDL protocol core and optional Linux daemon target.
- Linux sysfs Wi-Fi/Bluetooth adapter enumeration via `opendrop-driver --list-radios`.
- Linux and Windows notification adapters, plus an Android JNI bridge foundation.
- Hardware-independent C tests and CI workflows for Linux, Windows and macOS.

## Important limitations

- **No Apple AirDrop interoperability claim.** Real Apple-device discovery, negotiation, authentication and file transfer have not been validated.
- The binary-plist reader is deliberately limited; it does not support the complete Apple plist type system or nested containers.
- The TLS listener is generic. Apple identity certificates, mutual TLS, trust evaluation and Apple-specific TLS behavior are not implemented.
- The endpoint router delegates request semantics to callbacks; it does not implement Apple's complete `/Discover`, `/Ask` or `/Upload` schemas.
- The POSIX receiver is not yet connected to a complete authenticated Apple upload flow. It is not a substitute for digest verification, quotas or atomic staging.
- OWL is a protocol/runtime foundation, not a complete OpenDrop-managed AWDL service. Compatible Linux Wi-Fi hardware, monitor mode, frame injection and elevated privileges may be required. It may disrupt normal Wi-Fi operation.
- Linux radio enumeration only lists adapters exposed by sysfs. It does not scan Bluetooth devices, pair, connect, manage Wi-Fi, or activate AWDL.
- Windows and Android radio operations are not implemented; their current radio API backend is an unavailable stub. Android has no complete app, permission flow, foreground service or Wi-Fi Aware integration.
- iOS/iPadOS is not an implemented target.
- No prebuilt binaries are supplied by this source-only alpha.

## Build from source

Requirements: CMake 3.20+, a C11 compiler, and Git with submodule support.

```sh
git clone --recurse-submodules https://github.com/rianalwis0v0-a11y/OpenDrop.git
cd OpenDrop
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/opendrop-driver --help
./build/opendrop-controller --help
./build/opendrop-driver --list-radios
```

On Linux, optional OWL daemon support requires the dependencies documented in the repository build configuration and suitable wireless hardware. On Windows, use a Visual Studio Developer PowerShell and run the executables under `build/Release/` (or `build/Debug/` for a Debug build).

## Safety

Only test radio injection/AWDL functionality on hardware and networks you own or are authorized to test. Never auto-accept incoming transfers. Do not expose the generic TLS listener to untrusted networks without adding the missing authentication, authorization, rate limits, quotas and complete protocol validation.

## Licensing

OpenDrop is distributed under GPL-3.0. The pinned OWL submodule is also GPL-3.0; retain its upstream notices.
