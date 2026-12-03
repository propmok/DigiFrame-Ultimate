package com.digiframe.companion.widget

import android.app.PendingIntent
import android.appwidget.AppWidgetManager
import android.appwidget.AppWidgetProvider
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.widget.RemoteViews
import com.digiframe.companion.DigiFrameApp
import com.digiframe.companion.MainActivity
import com.digiframe.companion.R
import com.digiframe.companion.ble.BleConnState
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch

class DigiFrameWidgetProvider : AppWidgetProvider() {

    override fun onUpdate(
        context: Context,
        appWidgetManager: AppWidgetManager,
        appWidgetIds: IntArray
    ) {
        for (id in appWidgetIds) {
            updateOne(context, appWidgetManager, id, null)
        }
    }

    override fun onReceive(context: Context, intent: Intent) {
        super.onReceive(context, intent)
        if (intent.action != ACTION_WIDGET_CMD) return
        val cmd = intent.getStringExtra(EXTRA_CMD) ?: return
        val app = context.applicationContext as DigiFrameApp
        val pending = goAsync()

        CoroutineScope(Dispatchers.IO).launch {
            val label: String
            when (cmd) {
                "clock" -> {
                    if (app.ble.state.value.state == BleConnState.Connected) app.ble.sendCommand("STOP")
                    val ip = app.prefs.wifiIp.value.trim()
                    if (ip.isNotBlank()) app.wifi.postForm(ip, "stop")
                    label = "Clock"
                }
                "celeb" -> {
                    if (app.ble.state.value.state == BleConnState.Connected) app.ble.sendCommand("CELEBRATE")
                    val ip = app.prefs.wifiIp.value.trim()
                    if (ip.isNotBlank()) app.wifi.postForm(ip, "celebrate")
                    label = "Party!"
                }
                "dim" -> {
                    val dimmed = !app.prefs.quickDimOn.value
                    app.prefs.setQuickDimOn(dimmed)
                    val v = if (dimmed) 8 else 110
                    if (app.ble.state.value.state == BleConnState.Connected) app.ble.sendCommand("BRIGHT:$v")
                    val ip = app.prefs.wifiIp.value.trim()
                    if (ip.isNotBlank()) app.wifi.postForm(ip, "brightness", mapOf("v" to v.toString()))
                    label = if (dimmed) "Dimmed" else "Bright"
                }
                "tmr15" -> {
                    if (app.ble.state.value.state == BleConnState.Connected) app.ble.sendCommand("TMR:900")
                    val ip = app.prefs.wifiIp.value.trim()
                    if (ip.isNotBlank()) app.wifi.postForm(ip, "timer", mapOf("s" to "900"))
                    label = "15m Timer"
                }
                else -> label = "OK"
            }

            val mgr = AppWidgetManager.getInstance(context)
            val ids = mgr.getAppWidgetIds(ComponentName(context, DigiFrameWidgetProvider::class.java))
            ids.forEach { updateOne(context, mgr, it, label) }
            pending.finish()
        }
    }

    companion object {
        const val ACTION_WIDGET_CMD = "com.digiframe.companion.WIDGET_ACTION"
        const val EXTRA_CMD = "cmd"

        private fun cmdPendingIntent(context: Context, reqCode: Int, cmd: String): PendingIntent {
            val i = Intent(context, DigiFrameWidgetProvider::class.java).apply {
                action = ACTION_WIDGET_CMD
                putExtra(EXTRA_CMD, cmd)
            }
            return PendingIntent.getBroadcast(
                context,
                reqCode,
                i,
                PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
            )
        }

        private fun updateOne(
            context: Context,
            mgr: AppWidgetManager,
            appWidgetId: Int,
            statusOverride: String?
        ) {
            val rv = RemoteViews(context.packageName, R.layout.digiframe_widget)
            val app = context.applicationContext as DigiFrameApp
            rv.setTextViewText(R.id.widget_status, statusOverride ?: (app.prefs.wifiIp.value.ifBlank { "Ready" }))

            val openApp = PendingIntent.getActivity(
                context, 0,
                Intent(context, MainActivity::class.java),
                PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
            )
            rv.setOnClickPendingIntent(R.id.widget_title, openApp)
            rv.setOnClickPendingIntent(R.id.btn_w_clock, cmdPendingIntent(context, 10, "clock"))
            rv.setOnClickPendingIntent(R.id.btn_w_celeb, cmdPendingIntent(context, 11, "celeb"))
            rv.setOnClickPendingIntent(R.id.btn_w_dim, cmdPendingIntent(context, 12, "dim"))
            rv.setOnClickPendingIntent(R.id.btn_w_timer, cmdPendingIntent(context, 13, "tmr15"))
            mgr.updateAppWidget(appWidgetId, rv)
        }
    }
}
