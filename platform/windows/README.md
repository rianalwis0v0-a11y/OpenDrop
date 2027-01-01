# Windows backend

Target: Windows 10/11, native C11. Keep the core portable and use Winsock for IPv6/TCP. BLE discovery can use the Windows Runtime Bluetooth APIs through a small C-compatible adapter. AWDL is not provided by standard Windows Wi-Fi APIs; evaluate the community W2L port and driver requirements before promising Apple-device interoperability. Never silently report AWDL as available when the driver cannot expose the required 802.11 frame operations.

## User startup

After building or extracting the executable, run `powershell -ExecutionPolicy Bypass -File platform/windows/install-startup.ps1` from the repository root. This registers a non-elevated Task Scheduler task at user sign-in. Remove it with `Unregister-ScheduledTask -TaskName OpenDrop -Confirm:$false`. The executable's `--service` mode remains in the foreground and is supervised by Task Scheduler.
