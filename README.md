# OpenDrop

OpenDrop is an experimental, open-source, cross-platform file-sharing service written in C. Its goal is router-free peer-to-peer sharing between Windows and Linux, with Apple AirDrop interoperability investigated as a separate compatibility target.

> **Status:** early foundation. This repository does not yet implement AWDL, BLE discovery, AirDrop HTTP endpoints, or file transfer. Hardware support is not assumed.

## Design goals

- C11 core with a small, stable platform-adapter API.
- User-space only: use existing OS wireless drivers and supported APIs; no custom kernel driver.
- Separate protocol logic from BLE, AWDL, mDNS, and transport adapters.
- OpenDrop-to-OpenDrop interoperability first; Apple AirDrop compatibility only where protocol, security, and hardware permit.
- Explicit receive consent, authenticated peers, encrypted transfers, and integrity verification.
- CI builds on Windows, Linux, and macOS. CI proves compilation/tests, not radio compatibility.

## Build

Requirements: CMake 3.20+ and a C11 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

On Windows, use a Visual Studio Developer PowerShell or another CMake-supported generator.

Run the starter executable:

```sh
./build/opendrop --version
./build/opendrop --self-test
```

## Architecture

- `core/`: portable protocol-independent validation and session logic.
- `platform/`: OS adapters (planned).
- `protocol/`: AirDrop/AWDL protocol parsing and serialization (planned).
- `tests/`: hardware-independent tests.
- `.github/workflows/`: automated build and test workflows.

## Wireless compatibility reality

Apple AirDrop uses Apple Wireless Direct Link (AWDL), not an ordinary hotspot. The reverse-engineered [OWL project](https://github.com/seemoo-lab/owl) is a C user-space AWDL implementation for Linux/macOS, but it was archived in October 2026 and has hardware/driver constraints. Its upstream implementation is GPL-3.0. We will review licensing before copying, linking, or vendoring any of its code.

The [SEEMOO OpenDrop project](https://github.com/seemoo-lab/opendrop) documents AirDrop's higher-level protocol, but its implementation is Python and it has known protocol/security limitations. It will initially be used as a protocol reference, not as a runtime dependency.

Windows AWDL is a separate research and engineering problem. A successful Windows C build does not mean AWDL works on every adapter. We will expose capability detection and report unsupported hardware rather than pretending all devices are compatible.

## Security requirements

- Never auto-accept incoming files.
- Authenticate the peer before trusting transfer metadata or network credentials.
- Use modern TLS for data transport.
- Verify a cryptographic digest before making a received file visible.
- Keep temporary files and network sessions bounded and clean them up on failure.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Hardware-specific testing must record OS version, adapter chipset, driver version, regulatory domain, and the exact capability results.

## License

License selection is pending because the project is evaluating GPL-licensed AWDL implementation code. Do not assume that third-party protocol references are licensed for copying.
