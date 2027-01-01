# Android Sharesheet adapter contract

This document defines the Android application-shell work required to expose
OpenDrop as a receive target in the Android Sharesheet. The portable C library
already accepts a bounded file path/URI in an `OD_SHARE_FILE` item and records
whether a bundle came from `OD_SHARE_ENTRY_SYSTEM_SHARE`.

## Manifest registration

The Android application module must declare an exported activity with an
intent filter for both single and multiple shares. Keep the MIME filters broad;
the activity must still validate every item and reject unsupported content.

```xml
<activity
    android:name=".ShareEntryActivity"
    android:exported="true"
    android:label="OpenDrop"
    android:theme="@style/Theme.OpenDrop">
    <intent-filter>
        <action android:name="android.intent.action.SEND" />
        <category android:name="android.intent.category.DEFAULT" />
        <data android:mimeType="*/*" />
    </intent-filter>
    <intent-filter>
        <action android:name="android.intent.action.SEND_MULTIPLE" />
        <category android:name="android.intent.category.DEFAULT" />
        <data android:mimeType="*/*" />
    </intent-filter>
    <intent-filter>
        <action android:name="android.intent.action.SEND" />
        <category android:name="android.intent.category.DEFAULT" />
        <data android:mimeType="text/plain" />
    </intent-filter>
</activity>
```

## Intent normalization rules

The activity should normalize `Intent.ACTION_SEND` and
`Intent.ACTION_SEND_MULTIPLE` into one native `od_share_bundle_t`:

- Set the entry kind to `OD_SHARE_ENTRY_SYSTEM_SHARE`.
- Read `Intent.EXTRA_TEXT` as text. If it is a valid HTTP(S) URL, it may be
  represented as `OD_SHARE_URL`; preserve non-URL content as `OD_SHARE_TEXT`.
- Read `Intent.EXTRA_STREAM` or the stream list as content URIs. Do not treat
  a content URI as a filesystem path and do not assume its display name is safe.
- Resolve display name and MIME type through `ContentResolver`; sanitize the
  display name to a single filename component before adding it to the bundle.
- Retain the URI read grant for the lifetime of the pending share. Copy content
  into app-private staging storage before a background transfer if the grant
  cannot be retained.
- Reject a bundle that exceeds `OD_SHARE_MAX_ITEMS`, a value that exceeds the
  fixed C field capacities, or an unsupported MIME/content type.
- Never auto-send from `onCreate`. Open the nearby-recipient screen, let the
  user select a device, show a review screen, and require an explicit Send tap.

## Lifecycle and security

Do not put untrusted shared data into shell commands or construct paths from
untrusted display names. Use `ContentResolver.openInputStream(uri)` and copy
to a newly created file in app-private storage with a generated staging name.
Treat provider metadata as untrusted. Close streams on every path and handle
revoked URI permissions and provider failures visibly.

The Android activity, manifest, Kotlin-to-JNI conversion, persistent URI
handling, foreground transfer service, and recipient UI are **not yet part of
the current CMake-only repository build**. This contract is not a claim that
OpenDrop is already registered in Android's Sharesheet. It is the
implementation specification for the Android application module.
