# Platform integration status

This document distinguishes portable protocol code from operational platform support.

| Capability | Linux | Windows | Android | iOS/iPadOS |
|---|---|---|---|---|
| Portable C11 core | CI target | CI target | Buildable in principle with NDK; not wired | Buildable in principle; not wired |
| Native mDNS browse | Initial IPv4 POSIX adapter | Not implemented | Not implemented | Not implemented |
| AWDL radio I/O | Not implemented; OWL core is linked only | Not implemented | Not implemented | Not implemented |
| OS radio enumeration | Linux sysfs Wi-Fi and Bluetooth adapter discovery | Stub; native WLAN/WinRT adapter pending | Stub; Android framework adapter pending | Stub; native framework adapter pending |\n| BLE wake-up | Not implemented | Not implemented | Not implemented | Not implemented |
| TLS HTTPS server | Not implemented | Not implemented | Not implemented | Not implemented |
| Native notifications | Desktop adapter | Win32 balloon adapter | Not implemented | Not implemented |
| File receive/write | Not implemented | Not implemented | Not implemented | Not implemented |

## Integration rules

- Keep the driver and controller as separate user-space processes.
- Keep shared protocol and validation logic in portable C.
- Put OS APIs behind platform-specific adapters; do not introduce kernel drivers.
- Never map Wi-Fi Direct or Wi-Fi Aware to an AirDrop/AWDL capability.
- Apple-facing traffic must use Apple's actual AirDrop wire protocol over authenticated TLS. Private ODRP IPC is never sent to Apple devices.
- Incoming transfers require an explicit user decision before writing any bytes to persistent storage.
- Reject traversal paths, symlinks, device files, hard links and oversized payloads.
- Do not silently fall back from HTTPS to HTTP.

## Build verification

The CI workflow compiles the portable project on Linux (GCC and Clang), Windows (MSVC), and macOS (Clang), and runs hardware-independent tests. This is source portability validation only; it does not certify Android/iOS app integration, AWDL hardware support, or Apple interoperability.

## Remaining engineering work

1. Implement TLS server adapters for Linux, Windows and Android, with certificate lifecycle and peer identity checks.
2. Complete binary plist parsing/serialization for nested dictionaries, arrays, UTF-16 strings and all required Apple value types.
3. Implement exact Apple /Discover, /Ask and /Upload request/response schemas.
4. Wire a live AWDL radio backend and IPv6 transport; validate against supported chipsets.
5. Implement durable receive staging, digest verification, quotas, cleanup and atomic finalization.
6. Build native Android UI/JNI integration and separately evaluate iOS/iPadOS feasibility.
7. Run packet-capture-based interoperability tests against real Apple devices and document OS-version coverage.
