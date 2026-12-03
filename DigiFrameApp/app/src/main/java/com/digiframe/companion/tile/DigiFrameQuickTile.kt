package com.digiframe.companion.tile

import android.service.quicksettings.Tile
import android.service.quicksettings.TileService
import com.digiframe.companion.DigiFrameApp
import com.digiframe.companion.ble.BleConnState
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch

class DigiFrameQuickTile : TileService() {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.IO)

    override fun onStartListening() {
        super.onStartListening()
        syncTileUi()
    }

    override fun onClick() {
        super.onClick()
        val app = application as DigiFrameApp
        val dimmed = !app.prefs.quickDimOn.value
        app.prefs.setQuickDimOn(dimmed)
        val targetBri = if (dimmed) 8 else 110

        if (app.ble.state.value.state == BleConnState.Connected) {
            app.ble.sendCommand("BRIGHT:$targetBri")
        }
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isNotBlank()) {
            scope.launch {
                app.wifi.postForm(ip, "brightness", mapOf("v" to targetBri.toString()))
            }
        }
        syncTileUi()
    }

    override fun onDestroy() {
        scope.cancel()
        super.onDestroy()
    }

    private fun syncTileUi() {
        val tile = qsTile ?: return
        val app = application as DigiFrameApp
        val dimmed = app.prefs.quickDimOn.value
        tile.state = if (dimmed) Tile.STATE_ACTIVE else Tile.STATE_INACTIVE
        tile.label = if (dimmed) "DigiFrame Dim" else "DigiFrame"
        tile.subtitle = if (dimmed) "Night level (8)" else "Tap to dim"
        tile.updateTile()
    }
}
