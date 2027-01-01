# Startup and user-space operation

OpenDrop is designed as a **user-space service**, not a kernel driver. It must not install or replace Wi-Fi kernel drivers. Platform adapters call supported OS APIs and interact with existing radio drivers.

## Important current limitation

The current `opendrop` executable is only a foundation and does not yet implement a long-running service mode or wireless discovery. Therefore, the startup configurations below are design requirements, not installable service files yet. Do not enable a unit that points to a nonexistent `--daemon` mode.

## Linux

Use a systemd **user** unit (not a root system service) once the daemon mode is implemented. Enable lingering for the account if it must start before interactive login:

```sh
sudo loginctl enable-linger "$USER"
systemctl --user enable --now opendrop.service
```

The eventual unit should use the absolute path to the installed executable, restart on failure with a delay, set a restrictive umask, and run as the normal account. OWL's radio operations may still require narrowly scoped capabilities or a privileged setup helper depending on the adapter and driver. Do not run the whole file-transfer service as root just to obtain radio access.

## Windows

Register OpenDrop with Task Scheduler to start at user logon, using the normal user's account and the installed executable path. Use a restart-on-failure policy with a delay. A Windows service is not required for the initial user-space design; BLE and radio APIs may have session and permission constraints.

## Android

Use a user-visible, opt-in startup setting. Android's boot receiver can request startup after `BOOT_COMPLETED`, but background execution restrictions apply. A foreground service must show its persistent notification and comply with current Android service-type and permission requirements. Do not attempt to silently bypass battery restrictions or force-start after the user has force-stopped the app.

## Shared requirements

- Startup must be opt-in and reversible.
- Provide a visible running/stopped state and a clean shutdown path.
- Do not request administrator/root access for ordinary file transfers.
- Ask for elevated radio permissions only when a specific backend needs them.
- Never automatically accept incoming files.
- Do not expose a network listener until the user enables receiving.
