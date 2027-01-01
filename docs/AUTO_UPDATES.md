# Automatic updates

The Android app has an in-app **Check for updates** action. It fetches the official release manifest, validates the schema and version, restricts download URLs to the OpenDrop GitHub release and GitHub asset hosts, bounds download sizes, verifies exact byte count and SHA-256, then opens Android's package installer. Android's user confirmation is mandatory.

Desktop helper scripts are provided:

- Linux: `scripts/update-linux.sh`
- Windows PowerShell: `scripts/update-windows.ps1`

They download the official `index.json`, select exact platform asset names, validate release URLs, enforce size limits, verify SHA-256, stage both executables before replacing either, and preserve backups for rollback. They refuse to replace binaries while OpenDrop processes are running.

Linux usage:

```sh
bash scripts/update-linux.sh
# Or launch the controller with an update check first:
bash scripts/launch-linux.sh
```

The Linux helper installs to `~/.local/lib/opendrop` by default. Override with `OPENDROP_INSTALL_DIR`.

Windows usage from PowerShell:

```powershell
.\scripts\update-windows.ps1
```

The Windows helper installs to `%LOCALAPPDATA%\OpenDrop\bin` by default. To check and update before launching the controller, run `powershell -ExecutionPolicy Bypass -File scripts/launch-windows.ps1`. Linux and Windows desktop checks currently happen when launched through these scripts; the native controller does not yet contain its own background polling service.

## Android signing limitation

To enable production Android updates, add these repository Actions secrets: `OPENDROP_KEYSTORE_BASE64` (base64-encoded JKS/PKCS12 keystore), `OPENDROP_KEYSTORE_PASSWORD`, `OPENDROP_KEY_ALIAS`, and `OPENDROP_KEY_PASSWORD`. When all four are configured, the release workflow builds a signed release APK using that stable key. Without them, CI deliberately publishes a debug APK with a warning; GitHub-hosted debug signing keys are not stable between independent runner jobs, so that APK cannot update an existing installation reliably. Do not distribute debug APKs as production updates. Keep a secure offline backup of the signing keystore; losing it prevents in-place Android updates.

The manifest SHA-256 detects corruption and mismatch but is not a detached publisher signature. A compromised release account could replace both manifest and asset. A pinned-key signed manifest remains required for stronger supply-chain authenticity.
