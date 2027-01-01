package org.opendrop

import android.app.Activity
import android.os.Bundle
import android.view.Gravity
import android.widget.LinearLayout
import android.widget.TextView

class MainActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(32, 32, 32, 32)
        }
        root.addView(TextView(this).apply {
            text = "OpenDrop"
            textSize = 30f
        })
        root.addView(TextView(this).apply {
            text = "Choose a nearby recipient, then choose content to share.\n\n" +
                "Android share-target support is enabled. Nearby-device discovery " +
                "and transfer are not connected in this app shell yet.\n\n" +
                NativeBridge.nativeBuildInfo() + "\nAWDL: " +
                NativeBridge.nativeAwdlStatus()
            textSize = 16f
            setPadding(0, 24, 0, 0)
        })
        setContentView(root)
    }
}
