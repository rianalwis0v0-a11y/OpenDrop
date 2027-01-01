# Windows backend

Target: Windows 10/11, native C11. Keep the core portable and use Winsock for IPv6/TCP. BLE discovery can use the Windows Runtime Bluetooth APIs through a small C-compatible adapter. AWDL is not provided by standard Windows Wi-Fi APIs; evaluate the community W2L port and driver requirements before promising Apple-device interoperability. Never silently report AWDL as available when the driver cannot expose the required 802.11 frame operations.
