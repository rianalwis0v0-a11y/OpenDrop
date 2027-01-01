# OpenDrop

OpenDrop is an experimental C11 peer-to-peer file-sharing project. Its goals are OpenDrop-to-OpenDrop transfers across Linux, Windows and Android, with Apple AirDrop interoperability as the primary protocol-compatibility target.

> **Status:** early foundation. The project builds separate user-space driver and controller binaries. Persistent device IDs, a bounded internal IPC frame codec and a platform-neutral notification event API are implemented. Linux and Windows desktop notification smoke-test adapters are implemented. The Apple AirDrop stack is still incomplete: BLE wake-up, operational AWDL radio integration, Apple-compatible TLS identity/mutual authentication, full Apple request schemas, authentication and end-to-end file transfer remain unimplemented. A generic TLS listener foundation, endpoint router and explicitly approved POSIX file receiver are present, but they are not yet wired into an Apple-compatible transfer flow. A bounded binary-plist scalar-dictionary reader, DNS-SD PTR/SRV/TXT response parser, Linux mDNS multicast query/receive path, and explicit AWDL capability reporting are available. The mDNS implementation is an initial IPv4 browse path, not a complete Bonjour implementation.

## Platform plan

| Platform | Implementation direction | Current status |
|---|---|---|
| Linux | C11 core, OWL AWDL protocol core, Linux radio I/O, optional BlueZ BLE | OWL protocol core build integrated; Linux sysfs Wi-Fi/Bluetooth adapter enumeration; native desktop notification adapter implemented; BlueZ operations, radio daemon supervision and tray UI remain |
| Windows | C11 core, Winsock transport, WinRT BLE; evaluate W2L for AWDL | Native Win32 notification-area balloon adapter implemented; native AWDL radio access and tray UI unresolved |
| Android | C11 core built with Android NDK, Kotlin UI, Wi-Fi Direct fallback | Share intents, peer discovery, experimental authenticated file transfer and verified APK update handoff implemented; Android installer approval and stable release signing required |
| iOS/iPadOS | Shared C core with native app integration | Investigation/planning; Apple notification adapter not implemented |

Apple interoperability requires the Apple AirDrop stack over AWDL; Wi-Fi Aware and Wi-Fi Direct are only fallback transports for OpenDrop-to-OpenDrop sharing. They must never be advertised as Apple AirDrop compatibility. The `ODRP` frame codec is reserved for private local OpenDrop component IPC and must not be sent to Apple devices.

## Device identity

Each desktop installation creates a random 128-bit device ID once and stores it in the current user's configuration directory. It remains stable across restarts:

- Linux: `$XDG_CONFIG_HOME/OpenDrop/device.id`, or `~/.config/OpenDrop/device.id`.
- Windows: `%APPDATA%\OpenDrop\device.id`.

Print it with:

```sh
./build/opendrop-controller --id
```

The ID is an identifier, **not a password or proof of identity**. Pairing must still authenticate the peer and establish trusted keys. Android persistence will be implemented in the Android app layer.

## Notifications

The portable C event API in `include/opendrop/notifications.h` defines nearby-device, incoming-request, completed, failed, cancelled and disconnected events. Linux submits native desktop notifications through `notify-send` and the Freedesktop notification service. Windows uses the Win32 Shell_NotifyIcon notification-area balloon API. These are real OS notification paths; the Windows adapter is not yet the newer Windows App SDK toast API.

Test a desktop adapter with:

```sh
./build/opendrop-driver --notify-test
```

On Windows use `build/Debug/opendrop-driver.exe --notify-test`. Linux requires `notify-send` and an active desktop notification service. Android `NotificationManager` and iOS/iPadOS `UserNotifications` adapters remain future work. Actual OpenDrop activity will not trigger notifications until discovery, transfer events and driver/controller IPC are implemented. See [docs/NOTIFICATIONS.md](docs/NOTIFICATIONS.md).

Native wrappers are platform integration only; the shared protocol and event core remains C. Incoming notifications must never auto-accept a transfer, and private notifications must hide filenames/message contents on lock screens.

## Quick-access interface

The planned desktop experience is a compact OpenDrop tray/flyout:

- Windows: notification-area icon with a native flyout; integrate with Windows Quick Settings only if a supported public extension point exists.
- Linux: StatusNotifierItem/AppIndicator where the desktop supports it, with a GTK/libadwaita menu.
- Both: visibility/receiving toggle, nearby device list with stable short IDs, send-file action, pairing approval, transfer progress and settings.

The UI will communicate with the C driver through authenticated local IPC. The UI must not pretend devices are nearby or transfers are available before discovery and IPC are implemented. See [docs/QUICK_ACCESS_UI.md](docs/QUICK_ACCESS_UI.md).

## OWL integration and licensing

The upstream [SEEMOO-Lab OWL](https://github.com/SEEMOO-Lab/owl) is a C implementation of AWDL. It is pinned as a Git submodule at `third_party/owl` (upstream commit `0ee3263f944ea721c355f826aa90d636d012a512`). Initialize it after cloning:

```sh
git clone --recurse-submodules https://github.com/rianalwis0v0-a11y/OpenDrop.git
# Or, after a normal clone:
git submodule update --init --recursive
```

OWL is GPL-3.0 and its upstream repository is archived. OpenDrop adopts GPL-3.0 for this combined distribution; preserve upstream copyright and license notices. See [COPYING](COPYING) and [third_party/README.md](third_party/README.md).

OWL requires compatible Wi-Fi hardware and driver support for active monitor mode and 802.11 frame injection. It is not supported by ordinary WSL/VM virtual adapters and does not guarantee compatibility with every Wi-Fi card. Linux is the first AWDL integration target. The separate SEEMOO-Lab OpenDrop project documents the higher-level AirDrop protocol: Bonjour `_airdrop._tcp.local.` discovery, IPv6 over AWDL, HTTPS on port 8771, binary property-list `/Discover` and `/Ask` requests, and chunked `application/x-cpio` `/Upload`. OpenDrop now has a bounded DNS response parser, an initial Linux IPv4 mDNS query/receive path, an AWDL capability boundary, and a binary-plist reader for scalar root-dictionary entries. The Linux mDNS path sends a PTR query to 224.0.0.251:5353 and parses a response; it does not yet maintain a continuous browse cache, resolve IPv6 targets, or monitor interface changes. AWDL capability reporting is deliberately conservative: it does not yet initialize OWL radio I/O or transmit frames. A bounded HTTP/1.1 request parser, limited sender-metadata extraction from scalar plists, an incoming-request approval/expiry state machine, a strict CPIO newc reader, and file-offer validation requiring explicit approval have also been added. These are protocol-building blocks only: there is no listening HTTPS server, TLS certificate identity, complete Apple `/Discover` or `/Ask` schema, Apple-compatible response generation, or authenticated end-to-end upload. The current plist reader intentionally rejects nested containers, dates, reals, UIDs and non-ASCII strings. This repository must implement those Apple-facing semantics in C; it must not substitute its private ODRP framing. Windows and Android need distinct AWDL backend work and may report native AirDrop transport as unavailable.

## Build

Requirements: CMake 3.20+ and a C11 compiler. On Linux, initialize the OWL submodule to build its AWDL protocol core.

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/opendrop-driver --help
./build/opendrop-controller --help
./build/opendrop-controller --id
```

On Windows, use a Visual Studio Developer PowerShell or another CMake-supported generator. The binaries are `build/Debug/opendrop-driver.exe` and `build/Debug/opendrop-controller.exe` for the Visual Studio Debug configuration.

The driver `--list-radios` command enumerates Wi-Fi and Bluetooth adapters exposed by Linux sysfs; it does not scan, pair, connect, or control radios. Windows and Android currently use an explicit unsupported-platform stub. The driver `--service` command currently provides lifecycle supervision only, not wireless functionality. See [docs/BOOT_START.md](docs/BOOT_START.md).

## Repository layout

- `src/core/`: portable C core, persistent device identity and notification event dispatch.
- `src/driver/`: user-space backend process.
- `src/controller/`: command-line controller.
- `include/opendrop/`: public headers.
- `platform/linux/`, `platform/windows/`, `platform/android/`: platform integration.
- `third_party/owl`: pinned OWL upstream submodule.
- `tests/`: hardware-independent tests.
- `.github/workflows/`: CI, CodeQL and release workflows.

## Security requirements

- Never auto-accept incoming files.
- Treat device IDs as public identifiers, not secrets.
- Authenticate peers before trusting metadata or network credentials.
- Use modern TLS for data transport.
- Verify a cryptographic digest before exposing a received file.
- Bound temporary storage and network sessions; clean up on failure.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Hardware testing must record OS version, adapter chipset, driver version, regulatory domain and capability results.


## Transfer and platform integration status

The CPIO reader accepts the 070701 newc archive format with bounded entry counts and filename checks. It rejects absolute paths, traversal components, device nodes, symbolic links and hard links. It exposes borrowed entry data to a callback; it does not write files to disk. The transfer-offer validator requires an explicit approval flag, rejects unsafe filenames and caps individual offers at 4 GiB. These checks are defense-in-depth, not a complete transfer implementation.

The portable C core and hardware-independent tests are built on Linux, Windows (MSVC) and macOS (Clang) in CI. The POSIX mDNS socket adapter is Linux-only. Android currently has no NDK/JNI application or native Wi-Fi Aware backend. Windows currently has no Winsock HTTPS listener or AWDL backend. iOS/iPadOS is not an implemented target; Apple's platform restrictions and entitlement requirements need a separate feasibility assessment. The current CI matrix does not prove AirDrop interoperability.

**Security and interoperability gate:** Do not advertise OpenDrop as AirDrop-compatible yet. Before connecting to Apple devices, implement a real TLS 1.2+ HTTPS server on the expected endpoint, certificate/identity handling, the exact Apple binary-plist request and response schemas, IPv6/AWDL data paths, authenticated `/Ask` negotiation, and `/Upload` framing. Verify with packet captures and real Apple hardware. No plaintext HTTP fallback is permitted.


## Follow-on implementation status

See [docs/FIVE_FOLLOW_ON_CHUNKS.md](docs/FIVE_FOLLOW_ON_CHUNKS.md) for the TLS listener, endpoint routing, approved POSIX file receiving, optional OWL daemon target, Android JNI bridge, and the remaining Apple interoperability blockers. These additions are foundations; full AirDrop compatibility is not yet achieved.


## First alpha release

The initial public milestone is planned as **v0.1.0-alpha.1**. It is a source-code preview for developers, not an end-user AirDrop replacement. No prebuilt platform binaries are promised in this alpha. See [the alpha release notes](docs/RELEASE_v0.1.0-alpha.1.md) for implemented foundations, known limitations, build steps and safety notes. Publish only after the CI and CodeQL workflows pass on the exact tagged commit.


## Automatic update distribution

Tagged releases publish a platform-indexed `index.json` manifest and SHA-256 checksums for Android, Linux, Windows and macOS assets. See [automatic update design and platform constraints](docs/AUTO_UPDATES.md). The manifest/release pipeline is implemented; in-app update checking and OS-specific installation are still pending. Android release signing is also required before production APK updates can be installed over an existing build.

## Automatic updates

Tagged releases publish the versioned `index.json` manifest and platform assets. Android checks the manifest on app startup and exposes a manual **Check for updates** action; verified APKs are handed to Android's package installer for user approval. Linux and Windows provide launch scripts that check and apply verified updates before starting the controller:

- Linux: `scripts/launch-linux.sh`
- Windows PowerShell: `scripts/launch-windows.ps1`

See [automatic update documentation](docs/AUTO_UPDATES.md) for installation locations, signing setup and limitations. Production Android in-place updates require the stable release-signing secrets configured in GitHub Actions. SHA-256 validation protects against corrupted/mismatched downloads but is not a detached publisher signature.
