# OpenDrop automatic update distribution

## Update manifest

Every tagged release publishes `index.json` as a GitHub Release asset. Clients should fetch the stable URL:

`https://github.com/rianalwis0v0-a11y/OpenDrop/releases/latest/download/index.json`

The manifest uses schema version 1:

- `version`: semantic version without the leading `v`.
- `tag` and `commit`: immutable release provenance.
- `platforms`: platform key to one or more downloadable assets.
- Each asset has a release `url`, exact `size`, and lowercase SHA-256 digest.

Supported platform keys currently published: `android-universal`, `linux-x86_64`, `windows-x86_64`, and `macos-arm64`.

## Required client behavior

1. Fetch the manifest over HTTPS with bounded response size and strict JSON/schema validation.
2. Compare semantic versions (not lexicographic strings). Ignore prereleases unless the user opted into the prerelease channel.
3. Select only the exact platform/architecture key. Never execute an asset URL from an unknown host; require `https://github.com/rianalwis0v0-a11y/OpenDrop/releases/download/`.
4. Download to a new temporary file with a strict size cap. Verify the byte count and SHA-256 before installation.
5. Keep the current installation intact until verification succeeds. On any error, discard the temporary file.
6. Show the version, release notes, and requested permissions before installing. Never auto-accept permissions or bypass OS security prompts.

SHA-256 detects corruption and mismatched downloads; because the manifest and assets are hosted by the same GitHub release, it is not an independent publisher signature. A future signed-manifest format should use a pinned public key and a detached signature.

## Platform installation constraints

- **Android:** the release workflow currently produces a debug APK. It is suitable for CI/development only. A production self-update requires a stable release-signing key and a signed release APK/AAB. Android must display the system package-installer confirmation; OpenDrop cannot silently install an APK.
- **Windows:** replacing a running executable requires a separate updater/helper process or an installer package. Do not overwrite a running binary.
- **Linux:** distribution should eventually use an AppImage or package-specific update path. Replacing files under a package manager's ownership is not supported.
- **macOS:** the current CI asset is a command-line build, not a signed/notarized app bundle.

## Current implementation boundary

This release pipeline publishes a versioned manifest and checksummed platform assets. It is the distribution foundation, **not yet a completed in-app updater**. The platform clients still need manifest polling, UI, download, verification, and OS-specific installation integration. Do not advertise automatic installation as available until those clients and the platform signing/install paths are implemented and tested.
