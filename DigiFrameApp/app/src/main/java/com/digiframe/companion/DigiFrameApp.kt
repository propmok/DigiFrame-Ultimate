package com.digiframe.companion

import android.app.Application
import com.digiframe.companion.ble.BleManager
import com.digiframe.companion.data.PrefsStore
import com.digiframe.companion.media.EqVisualizerManager
import com.digiframe.companion.net.WifiApi

class DigiFrameApp : Application() {
    lateinit var prefs: PrefsStore
        private set
    lateinit var wifi: WifiApi
        private set
    lateinit var ble: BleManager
        private set
    lateinit var eq: EqVisualizerManager
        private set

    override fun onCreate() {
        super.onCreate()
        prefs = PrefsStore(this)
        wifi = WifiApi(this)
        ble = BleManager(this) { discoveredIp ->
            prefs.setWifiIp(discoveredIp)
        }
        eq = EqVisualizerManager(this, ble)
    }
}
