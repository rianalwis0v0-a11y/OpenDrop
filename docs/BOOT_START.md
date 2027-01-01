# Startup and user-space operation

OpenDrop is a **user-space service**, not a kernel driver. It never replaces or installs Wi-Fi kernel drivers. Platform adapters use existing OS drivers and documented APIs.

## Service mode

The executable now has a foreground `--service` mode. It stays running until it receives SIGINT or SIGTERM (Windows console Ctrl+C is also handled). Service managers should supervise this foreground process; OpenDrop does not fork itself into the background.

**Important:** this is currently a lifecycle host only. It does not yet perform wireless discovery, advertise the device, listen for incoming files, or transfer data. Startup does not make those features exist.

## Linux (systemd user service)

Install the executable to `~/.local/bin/opendrop-driver`, then copy `platform/linux/opendrop.service` to `~/.config/systemd/user/opendrop.service`:

```sh
mkdir -p ~/.config/systemd/user
cp platform/linux/opendrop.service ~/.config/systemd/user/
systemctl --user daemon-reload
systemctl --user enable --now opendrop.service
```

To start it at boot even before the user logs in, enable lingering once:

```sh
sudo loginctl enable-linger "$USER"
```

Check with `systemctl --user status opendrop.service`; stop it with `systemctl --user disable --now opendrop.service`.

OWL radio operations may still require narrowly scoped capabilities or a separate privileged setup helper depending on the adapter/driver. Do not run the whole file-transfer service as root.

## Windows (Task Scheduler)

Run `powershell -ExecutionPolicy Bypass -File platform/windows/install-startup.ps1` from the repository root after building the Release executable. The script registers an **AtLogOn** task for the current user, not a privileged system service. It starts the foreground `opendrop.exe --service` process and restarts it after a failure. Remove it with:

```powershell
Unregister-ScheduledTask -TaskName OpenDrop -Confirm:$false
```

Windows startup is tied to the user's sign-in because the first implementation is a user-session process. A future Windows service wrapper can be considered if radio APIs and session access require it.

## Android

Android requires a native application wrapper, not a Windows/Linux-style background executable. The planned app will use the C11 core through JNI and an opt-in boot receiver to request a foreground service after `BOOT_COMPLETED`. Android's background-start, notification, foreground-service-type and runtime permission rules must be followed. Force-stopped apps are not silently restarted. Android's Wi-Fi Aware/Wi-Fi Direct transports are alternatives for OpenDrop-to-OpenDrop transfers, not AWDL.

## Shared requirements

- Startup is opt-in and reversible.
- Show a visible running/stopped state and provide clean shutdown.
- Do not require administrator/root for ordinary file transfers.
- Request elevated radio permissions only for a backend that demonstrably needs them.
- Never auto-accept incoming files.
- Do not expose a receive listener until the user enables receiving.
