# OpenDrop

OpenDrop is an experimental C11 peer-to-peer file-sharing project. Its goals are OpenDrop-to-OpenDrop transfers across Linux, Windows and Android, with Apple AirDrop interoperability investigated as a separate compatibility target.

> **Status:** early foundation. The foreground service lifecycle mode exists. On Linux, the pinned OWL AWDL protocol core is now included in the build when its submodule is present. Radio I/O, peer discovery, AirDrop negotiation and file transfer are not implemented yet.

## Platform plan

| Platform | Implementation direction | Current status |
|---|---|---|
| Linux | C11 core, OWL AWDL protocol core, Linux radio I/O, optional BlueZ BLE | OWL protocol core build integrated; radio daemon adapter remains |
| Windows | C11 core, Winsock transport, WinRT BLE; evaluate W2L for AWDL | User startup task added; native AWDL radio access unresolved |
| Android | C11 core built with Android NDK, JNI/Kotlin UI, Wi-Fi Aware/Wi-Fi Direct fallback | Planned; Android app/boot receiver not implemented |

The common transfer engine must work independently of AWDL. Wi-Fi Aware and Wi-Fi Direct are alternative transports for OpenDrop-to-OpenDrop sharing; they are not Apple AWDL and do not make Android a native AirDrop device.

## OWL integration and licensing

The upstream [SEEMOO-Lab OWL](https://github.com/SEEMOO-Lab/owl) is a C implementation of AWDL. It is pinned as a Git submodule at `third_party/owl` (upstream commit `0ee3263f944ea721c355f826aa90d636d012a512`). Initialize it after cloning:

```sh
git clone --recurse-submodules https://github.com/rianalwis0v0-a11y/OpenDrop.git
# Or, after a normal clone:
git submodule update --init --recursive
```

OWL is GPL-3.0 and its upstream repository is archived. OpenDrop adopts GPL-3.0 for this combined distribution; preserve upstream copyright and license notices. See [COPYING](COPYING) and [third_party/README.md](third_party/README.md).

OWL requires compatible Wi-Fi hardware and driver support for active monitor mode and 802.11 frame injection. It is not supported by ordinary WSL/VM virtual adapters and does not guarantee compatibility with every Wi-Fi card. Linux is the first AWDL integration target. Windows and Android need distinct backend work and may report AWDL as unavailable.

## Network interface inspection\n\nOn POSIX systems, run `opendrop-driver --list-interfaces` to print configured IPv4/IPv6 interface addresses and flags. This is read-only and does not require root. It does **not** prove that an adapter supports AWDL, monitor mode, or frame injection.\n\n## Build the current OpenDrop core

Requirements: CMake 3.20+ and a C11 compiler. On Linux, initialize the OWL submodule to build its AWDL protocol core.

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

On Windows, use a Visual Studio Developer PowerShell or another CMake-supported generator.

```sh
./build/opendrop-driver-driver --version
./build/opendrop-driver-driver --self-test
./build/opendrop-driver-driver --service
```

On Linux, `./build/opendrop-driver-driver --owl-version` confirms the OWL protocol core is linked. The `opendrop-driver --service` command runs in the foreground until stopped. It currently provides lifecycle supervision only, not wireless functionality. See [docs/BOOT_START.md](docs/BOOT_START.md).

## Repository layout

- `src/core/`: portable C core.
- `include/opendrop/`: public headers.
- `platform/linux/`: Linux user service and backend plan.
- `platform/windows/`: Windows startup task and backend plan.
- `platform/android/`: Android NDK/JNI backend plan.
- `third_party/owl`: pinned OWL upstream submodule.
- `tests/`: hardware-independent tests.
- `.github/workflows/`: CI, CodeQL and release workflows.

## Security requirements

- Never auto-accept incoming files.
- Authenticate peers before trusting metadata or network credentials.
- Use modern TLS for data transport.
- Verify a cryptographic digest before exposing a received file.
- Bound temporary storage and network sessions; clean up on failure.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Hardware testing must record OS version, adapter chipset, driver version, regulatory domain and capability results.
