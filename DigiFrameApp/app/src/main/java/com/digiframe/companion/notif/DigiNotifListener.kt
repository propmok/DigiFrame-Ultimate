package com.digiframe.companion.notif

import android.app.Notification
import android.content.ComponentName
import android.content.Context
import android.content.pm.PackageManager
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.drawable.BitmapDrawable
import android.os.Build
import android.provider.Settings
import android.service.notification.NotificationListenerService
import android.service.notification.StatusBarNotification
import com.digiframe.companion.DigiFrameApp
import com.digiframe.companion.ble.BleConnState
import com.digiframe.companion.data.MirroredEvent
import com.digiframe.companion.data.NowPlayingTrack
import com.digiframe.companion.util.ImagePixelizer
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

class DigiNotifListener : NotificationListenerService() {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.IO)

    override fun onDestroy() {
        scope.cancel()
        super.onDestroy()
    }

    private fun extractNotificationArt64(n: Notification): ByteArray? {
        return try {
            @Suppress("DEPRECATION")
            var bmp: Bitmap? = n.extras?.getParcelable(Notification.EXTRA_LARGE_ICON_BIG) as? Bitmap
                ?: n.extras?.getParcelable(Notification.EXTRA_LARGE_ICON) as? Bitmap
                ?: n.largeIcon
            if (bmp == null && Build.VERSION.SDK_INT >= Build.VERSION_CODES.M) {
                val icon = n.getLargeIcon()
                if (icon != null) {
                    val dr = icon.loadDrawable(this)
                    if (dr is BitmapDrawable) {
                        bmp = dr.bitmap
                    } else if (dr != null && dr.intrinsicWidth > 0 && dr.intrinsicHeight > 0) {
                        val b = Bitmap.createBitmap(64, 64, Bitmap.Config.ARGB_8888)
                        val c = Canvas(b)
                        dr.setBounds(0, 0, 64, 64)
                        dr.draw(c)
                        bmp = b
                    }
                }
            }
            bmp?.let {
                ImagePixelizer.convertToPixelArt(
                    source = it,
                    dim = 64,
                    cropCenter = true,
                    retro8Bit = false,
                    contrastBoost = true
                ).rgb565Bytes
            }
        } catch (_: Exception) {
            null
        }
    }

    override fun onNotificationPosted(sbn: StatusBarNotification) {
        val pkg = sbn.packageName ?: return
        if (pkg == packageName || pkg == "android" || pkg == "com.android.systemui") return

        val n = sbn.notification ?: return
        if ((n.flags and Notification.FLAG_GROUP_SUMMARY) != 0) return

        val extras = n.extras ?: return
        val title = (extras.getCharSequence(Notification.EXTRA_TITLE)?.toString() ?: "").trim()
        val body = (extras.getCharSequence(Notification.EXTRA_TEXT)?.toString()
            ?: extras.getCharSequence(Notification.EXTRA_BIG_TEXT)?.toString()
            ?: "").trim()
        if (title.isBlank() && body.isBlank()) return

        val app = application as DigiFrameApp
        val appLabel = resolveAppLabel(pkg)

        // Track active media players (Spotify, YT Music, Apple Music, etc.) without treating as SMS alerts
        val hasMediaSession = extras.containsKey(Notification.EXTRA_MEDIA_SESSION) ||
            n.category == Notification.CATEGORY_TRANSPORT
        if (hasMediaSession || isMediaPackage(pkg)) {
            val ts = SimpleDateFormat("HH:mm:ss", Locale.US).format(Date())
            val changed = app.prefs.updateNowPlaying(
                NowPlayingTrack(appLabel, title, body, ts)
            )
            var artBytes: ByteArray? = null
            if (changed) {
                artBytes = extractNotificationArt64(n)
                app.prefs.setNowPlayingArt64(artBytes)
            }
            if (changed && (app.prefs.autoMediaBanner.value || app.prefs.autoMediaArt.value) && title.isNotBlank()) {
                val trackLine = if (body.isNotBlank()) "$body - $title" else title
                val text = cleanForFrame(trackLine, 60)
                val ip = app.prefs.wifiIp.value.trim()
                if (app.prefs.autoMediaArt.value && artBytes != null && ip.isNotBlank()) {
                    scope.launch {
                        app.wifi.pushStillFrame64(ip, artBytes, text)
                    }
                } else if (app.prefs.autoMediaBanner.value) {
                    if (app.ble.state.value.state == BleConnState.Connected) {
                        app.ble.sendCommand("MININOTIF:music|1|${cleanForFrame(appLabel, 18)}|$text")
                    } else if (ip.isNotBlank()) {
                        scope.launch {
                            app.wifi.postForm(
                                ip, "notif",
                                mapOf("id" to "music", "s" to cleanForFrame(appLabel, 18), "t" to text, "bar" to "1", "cnt" to "1")
                            )
                        }
                    }
                }
            }
            return
        }

        val isCall = n.category == Notification.CATEGORY_CALL || pkg.contains("dialer") || pkg.contains("incall")
        if ((n.flags and Notification.FLAG_ONGOING_EVENT) != 0 && !isCall) return

        app.prefs.recordSeenApp(pkg, appLabel)

        if (!app.prefs.mirrorEnabled.value || app.prefs.isPackageMuted(pkg)) return

        val vipMatch = app.prefs.matchVipOrBadge(title, body, pkg)
        val badgeId = vipMatch?.first ?: mapPackageToBadgeId(pkg, n.category)
        val isVip = vipMatch != null
        val barOnly = if (isVip && vipMatch!!.second) false else app.prefs.mirrorBarOnly.value

        val sender = cleanForFrame(title.ifBlank { appLabel }, 28)
        val text = cleanForFrame(body, 64)
        val cnt = countActiveForTarget(app, badgeId).coerceAtLeast(1)

        sendToFrame(app, badgeId, sender, text, cnt, barOnly, isVip, pkg, appLabel)
    }

    override fun onNotificationRemoved(sbn: StatusBarNotification) {
        val pkg = sbn.packageName ?: return
        if (pkg == packageName) return
        val n = sbn.notification ?: return
        if (n.extras?.containsKey(Notification.EXTRA_MEDIA_SESSION) == true ||
            n.category == Notification.CATEGORY_TRANSPORT || isMediaPackage(pkg)
        ) return

        val app = application as DigiFrameApp
        if (!app.prefs.mirrorEnabled.value || !app.prefs.mirrorClearOnDismiss.value) return
        if (app.prefs.isPackageMuted(pkg)) return

        val extras = n.extras
        val title = (extras?.getCharSequence(Notification.EXTRA_TITLE)?.toString() ?: "").trim()
        val body = (extras?.getCharSequence(Notification.EXTRA_TEXT)?.toString() ?: "").trim()
        val targetId = app.prefs.matchVipOrBadge(title, body, pkg)?.first
            ?: mapPackageToBadgeId(pkg, n.category)

        val remaining = countActiveForTarget(app, targetId, excludeKey = sbn.key)
        if (remaining > 0) {
            if (app.ble.state.value.state == BleConnState.Connected) {
                app.ble.sendCommand("MININOTIF:$targetId|$remaining||")
            } else {
                val ip = app.prefs.wifiIp.value
                if (ip.isNotBlank()) {
                    scope.launch {
                        app.wifi.postForm(
                            ip, "notif",
                            mapOf("id" to targetId, "cnt" to remaining.toString(), "bar" to "1")
                        )
                    }
                }
            }
            return
        }

        if (app.ble.state.value.state == BleConnState.Connected) {
            app.ble.sendCommand("NOTIFCLEAR:$targetId")
        } else {
            val ip = app.prefs.wifiIp.value
            if (ip.isNotBlank()) {
                scope.launch {
                    app.wifi.postForm(ip, "notifclear", mapOf("id" to targetId))
                }
            }
        }
    }

    private fun countActiveForTarget(
        app: DigiFrameApp,
        targetId: String,
        excludeKey: String? = null
    ): Int {
        val active = try {
            activeNotifications ?: emptyArray()
        } catch (_: Exception) {
            emptyArray()
        }
        var count = 0
        for (item in active) {
            if (excludeKey != null && item.key == excludeKey) continue
            val p = item.packageName ?: continue
            if (p == packageName || p == "android" || p == "com.android.systemui") continue
            val notif = item.notification ?: continue
            if ((notif.flags and Notification.FLAG_GROUP_SUMMARY) != 0) continue
            if (notif.extras?.containsKey(Notification.EXTRA_MEDIA_SESSION) == true ||
                notif.category == Notification.CATEGORY_TRANSPORT || isMediaPackage(p)
            ) continue
            val isCall = notif.category == Notification.CATEGORY_CALL || p.contains("dialer")
            if ((notif.flags and Notification.FLAG_ONGOING_EVENT) != 0 && !isCall) continue
            val ex = notif.extras
            val t = (ex?.getCharSequence(Notification.EXTRA_TITLE)?.toString() ?: "").trim()
            val b = (ex?.getCharSequence(Notification.EXTRA_TEXT)?.toString() ?: "").trim()
            val itemId = app.prefs.matchVipOrBadge(t, b, p)?.first
                ?: mapPackageToBadgeId(p, notif.category)
            if (itemId == targetId) count++
        }
        return count
    }

    private fun sendToFrame(
        app: DigiFrameApp,
        badgeId: String,
        sender: String,
        text: String,
        cnt: Int,
        barOnly: Boolean,
        isVip: Boolean,
        pkg: String,
        appLabel: String
    ) {
        val ts = SimpleDateFormat("HH:mm:ss", Locale.US).format(Date())
        if (app.ble.state.value.state == BleConnState.Connected) {
            val cmd = if (barOnly) {
                "MININOTIF:$badgeId|$cnt|$sender|$text"
            } else {
                "NOTIF:$badgeId|$sender|$text"
            }
            val ok = app.ble.sendCommand(cmd)
            if (ok) {
                app.prefs.recordMirrorEvent(
                    MirroredEvent(ts, pkg, appLabel, badgeId, sender, text, cnt, "BLE", isVip)
                )
                return
            }
        }

        val ip = app.prefs.wifiIp.value
        if (ip.isNotBlank()) {
            scope.launch {
                val params = buildMap {
                    put("id", badgeId)
                    put("s", sender)
                    put("t", text)
                    put("cnt", cnt.toString())
                    if (barOnly) put("bar", "1")
                }
                val res = app.wifi.postForm(ip, "notif", params)
                app.prefs.recordMirrorEvent(
                    MirroredEvent(
                        ts,
                        pkg,
                        appLabel,
                        badgeId,
                        sender,
                        text,
                        cnt,
                        if (res.isSuccess) "Wi-Fi" else "Wi-Fi ERR",
                        isVip
                    )
                )
            }
        }
    }

    private fun resolveAppLabel(pkg: String): String {
        return try {
            val ai = packageManager.getApplicationInfo(pkg, 0)
            packageManager.getApplicationLabel(ai).toString()
        } catch (_: PackageManager.NameNotFoundException) {
            pkg.substringAfterLast('.')
        }
    }

    companion object {
        fun isNotificationAccessEnabled(context: Context): Boolean {
            val flat = Settings.Secure.getString(
                context.contentResolver,
                "enabled_notification_listeners"
            ) ?: return false
            val me = ComponentName(context, DigiNotifListener::class.java).flattenToString()
            return flat.split(':').any { it.equals(me, ignoreCase = true) }
        }

        fun isMediaPackage(pkg: String): Boolean {
            val p = pkg.lowercase(Locale.US)
            return p.contains("spotify") || p.contains("youtubemusic") ||
                p.contains("apple.android.music") || p.contains("soundcloud") ||
                p.contains("tidal") || p.contains("pandora") || p.contains("bandcamp")
        }

        fun mapPackageToBadgeId(pkg: String, category: String?): String {
            val p = pkg.lowercase(Locale.US)
            return when {
                category == Notification.CATEGORY_CALL || p.contains("dialer") || p.contains("incall") -> "call"
                p.contains("whatsapp") -> "wa"
                p.contains("discord") -> "dc"
                p.contains("telegram") -> "tg"
                p.contains("twitch") -> "tw"
                p.contains("youtube") -> "yt"
                p.contains("android.gm") || p.contains("outlook") -> "mail"
                category == Notification.CATEGORY_MESSAGE || p.contains("messaging") || p.contains("mms") -> "sms"
                else -> p.substringAfterLast('.').replace(Regex("[^a-z0-9]"), "").take(8).ifBlank { "app" }
            }
        }

        private fun cleanForFrame(s: String, maxLen: Int): String {
            return s.replace('|', ' ')
                .replace('\n', ' ')
                .replace('\r', ' ')
                .trim()
                .take(maxLen)
        }
    }
}
