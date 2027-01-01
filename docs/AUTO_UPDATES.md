# Automatic updates

The Android app has an in-app **Check for updates** action. It fetches the official release manifest, validates the schema and version, restricts download URLs to the OpenDrop GitHub release and GitHub asset hosts, bounds download sizes, verifies exact byte count and SHA-256, then opens Android's package installer. Android's user confirmation is mandatory.

Desktop helper scripts are provided:

- Linux: `scripts/update-linux.sh`
- Windows PowerShell: `scripts/update-windows.ps1`

They download the official `index.json`, select exact platform asset names, validate release URLs, enforce size limits, verify SHA-256, stage both executables before replacing either, and preserve backups for rollback. They refuse to replace binaries while OpenDrop processes are running.

Linux usage:

```sh
chmod +x scripts/update-linux.sh
scripts/update-linux.sh
```

The Linux helper installs to `~/.local/lib/opendrop` by default. Override with `OPENDROP_INSTALL_DIR`.

Windows usage from PowerShell:

```powershell
.\scripts\update-windows.ps1
```

The Windows helper installs to `%LOCALAPPDATA%\OpenDrop\bin` by default. These helpers are currently explicit/manual update commands; automatic periodic desktop polling and launch integration are not yet wired into the desktop controller.

## Android signing limitation

The current Android release workflow still builds a debug APK. GitHub-hosted debug signing keys are not stable between independent runner jobs, so that APK cannot be relied on for updating an existing installation. Production Android updates require a stable signing key stored as protected GitHub Actions secrets and a signed release build. Do not distribute debug APKs as production updates.

The manifest SHA-256 detects corruption and mismatch but is not a detached publisher signature. A compromised release account could replace both manifest and asset. A pinned-key signed manifest remains required for stronger supply-chain authenticity.
