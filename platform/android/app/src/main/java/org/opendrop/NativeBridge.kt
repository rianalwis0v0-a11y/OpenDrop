package org.opendrop

internal object NativeBridge {
    init { System.loadLibrary("opendrop_android") }

    external fun nativeBuildInfo(): String
    external fun nativeAwdlStatus(): String
    external fun nativeHasTlsServer(): Boolean
    external fun nativeValidateShare(
        entry: Int,
        types: IntArray,
        names: Array<String>,
        mimes: Array<String>,
        values: Array<String>
    ): Boolean
}
