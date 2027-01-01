# F-Droid distribution

OpenDrop is preparing a dedicated `fdroid` Android flavor. The flavor disables the GitHub APK updater and removes `REQUEST_INSTALL_PACKAGES`, leaving updates to the F-Droid client. The `standard` flavor retains the verified GitHub-release updater.

## Source-repository metadata

The Fastlane English descriptions live in `fastlane/metadata/android/en-US/`. These are the upstream store descriptions recommended by F-Droid.

## Why this is not submitted yet

The current project version is an alpha. Do not submit alpha tags to the main F-Droid repository. First publish a stable, immutable version tag and confirm that the F-Droid flavor builds from that exact source commit.

Before submitting to [fdroiddata](https://gitlab.com/fdroid/fdroiddata), verify:

1. The stable Android version name and monotonically increasing version code are fixed in the tagged source.
2. `gradle :app:assembleFdroidRelease` succeeds in a clean environment without developer signing secrets.
3. The resulting APK has no `REQUEST_INSTALL_PACKAGES` permission and no active external self-updater.
4. All dependencies are free/open-source and available to the F-Droid build environment.
5. The native C/NDK build is reproducible enough for F-Droid's build environment; compare repeated builds and investigate binary differences.
6. Prepare an fdroiddata metadata entry for package ID `org.opendrop`, with a build recipe for the `fdroid` flavor, the stable tag/commit, source URL, license, categories, summary, and description.

F-Droid's maintainers review and build submissions. Adding this flavor and metadata to the upstream repository does not automatically list the app in the official F-Droid catalogue.

## Versioning

Every stable GitHub release uses a `vX.Y.Z` tag. The Android release pipeline builds the standard APK for direct installation and the F-Droid-flavor APK for source-build/reproducibility checks. F-Droid should build and sign its own official catalogue APK from source; users who install that build receive updates through F-Droid, not the GitHub updater.

## References

- [F-Droid submission guide](https://f-droid.org/docs/Submitting_to_F-Droid_Quick_Start_Guide/)
- [F-Droid reproducible builds](https://f-droid.org/docs/Reproducible_Builds/)
- [F-Droid build metadata reference](https://f-droid.org/docs/Build_Metadata_Reference/)
