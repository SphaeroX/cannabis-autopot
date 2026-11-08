package com.sphaerox.autopot

import android.content.Context
import android.net.wifi.WifiManager
import io.flutter.embedding.android.FlutterActivity
import io.flutter.embedding.engine.FlutterEngine
import io.flutter.plugin.common.MethodChannel

/// Holds a Wi-Fi multicast lock while the app browses mDNS (many Android devices drop
/// multicast packets without it). Channel "autopot/multicast": acquire / release.
class MainActivity : FlutterActivity() {
    private var lock: WifiManager.MulticastLock? = null

    override fun configureFlutterEngine(flutterEngine: FlutterEngine) {
        super.configureFlutterEngine(flutterEngine)
        MethodChannel(flutterEngine.dartExecutor.binaryMessenger, "autopot/multicast")
            .setMethodCallHandler { call, result ->
                when (call.method) {
                    "acquire" -> {
                        if (lock == null) {
                            val wifi = applicationContext.getSystemService(Context.WIFI_SERVICE) as WifiManager
                            lock = wifi.createMulticastLock("autopot-mdns").apply {
                                setReferenceCounted(false)
                            }
                        }
                        lock?.acquire()
                        result.success(null)
                    }
                    "release" -> {
                        lock?.release()
                        result.success(null)
                    }
                    else -> result.notImplemented()
                }
            }
    }
}
