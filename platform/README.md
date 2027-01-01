# Platform layout

OpenDrop is C11. Shared transfer/protocol code belongs in `src/core` and public interfaces in `include/opendrop`. OS-specific radio, discovery, and networking code must stay isolated by platform.

| Platform | Initial backend | Status |
|---|---|---|
| Linux | OWL AWDL + Linux netlink/pcap; BlueZ for BLE discovery where supported | Integration work; requires compatible Wi-Fi hardware |
| Windows | Native Winsock/WinRT adapter; investigate the W2L OWL port before implementation | Not implemented; Windows Wi-Fi driver access is a major blocker |
| Android | Android NDK C core + JNI/Kotlin shell; Android Wi-Fi Aware/Wi-Fi Direct fallback | Not AWDL-compatible by default; vendor firmware/permissions vary |

The common transfer protocol must work over ordinary IPv6/TCP sockets independently of AWDL. AWDL is a transport/discovery backend, not the file-transfer engine.
