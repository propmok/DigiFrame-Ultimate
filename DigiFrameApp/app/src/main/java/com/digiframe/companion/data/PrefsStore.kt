package com.digiframe.companion.data

import android.content.Context
import android.content.SharedPreferences
import androidx.core.content.edit
import com.digiframe.companion.net.BadgeInfo
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import org.json.JSONArray
import org.json.JSONObject

data class MirroredEvent(
    val timeLabel: String,
    val pkg: String,
    val appName: String,
    val notifId: String,
    val sender: String,
    val text: String,
    val count: Int,
    val transport: String,
    val isVip: Boolean = false
)

data class SeenApp(
    val pkg: String,
    val appName: String,
    val muted: Boolean
)

data class VipRule(
    val matchText: String,
    val badgeId: String,
    val fullCard: Boolean = true
)

data class NowPlayingTrack(
    val appName: String,
    val title: String,
    val artist: String,
    val updatedAtLabel: String
)

class PrefsStore(context: Context) {
    private val prefs: SharedPreferences =
        context.getSharedPreferences("digiframe_prefs", Context.MODE_PRIVATE)

    private val _wifiIp = MutableStateFlow(prefs.getString(KEY_WIFI_IP, "10.54.31.245") ?: "")
    val wifiIp: StateFlow<String> = _wifiIp.asStateFlow()

    private val _bleMac = MutableStateFlow(prefs.getString(KEY_BLE_MAC, "") ?: "")
    val bleMac: StateFlow<String> = _bleMac.asStateFlow()

    private val _mirrorEnabled = MutableStateFlow(prefs.getBoolean(KEY_MIRROR_ENABLED, true))
    val mirrorEnabled: StateFlow<Boolean> = _mirrorEnabled.asStateFlow()

    private val _mirrorBarOnly = MutableStateFlow(prefs.getBoolean(KEY_MIRROR_BAR_ONLY, true))
    val mirrorBarOnly: StateFlow<Boolean> = _mirrorBarOnly.asStateFlow()

    private val _mirrorClearOnDismiss =
        MutableStateFlow(prefs.getBoolean(KEY_MIRROR_CLEAR_DISMISS, true))
    val mirrorClearOnDismiss: StateFlow<Boolean> = _mirrorClearOnDismiss.asStateFlow()

    private val _autoMediaBanner =
        MutableStateFlow(prefs.getBoolean(KEY_AUTO_MEDIA_BANNER, false))
    val autoMediaBanner: StateFlow<Boolean> = _autoMediaBanner.asStateFlow()

    private val _autoMediaArt =
        MutableStateFlow(prefs.getBoolean(KEY_AUTO_MEDIA_ART, true))
    val autoMediaArt: StateFlow<Boolean> = _autoMediaArt.asStateFlow()

    private val _nowPlayingArt64 = MutableStateFlow<ByteArray?>(null)
    val nowPlayingArt64: StateFlow<ByteArray?> = _nowPlayingArt64.asStateFlow()

    private val _bleAutoReconnect =
        MutableStateFlow(prefs.getBoolean(KEY_BLE_AUTO_RECONNECT, false))
    val bleAutoReconnect: StateFlow<Boolean> = _bleAutoReconnect.asStateFlow()

    private val _quickDimOn =
        MutableStateFlow(prefs.getBoolean(KEY_QUICK_DIM_ON, false))
    val quickDimOn: StateFlow<Boolean> = _quickDimOn.asStateFlow()

    private val _mutedPackages = MutableStateFlow(
        prefs.getStringSet(KEY_MUTED_PKGS, emptySet())?.toSet() ?: emptySet()
    )
    val mutedPackages: StateFlow<Set<String>> = _mutedPackages.asStateFlow()

    private val _vipRules = MutableStateFlow(loadVipRules())
    val vipRules: StateFlow<List<VipRule>> = _vipRules.asStateFlow()

    private val _syncedBadges = MutableStateFlow(loadSyncedBadges())
    val syncedBadges: StateFlow<List<BadgeInfo>> = _syncedBadges.asStateFlow()

    private val _seenApps = MutableStateFlow<List<SeenApp>>(emptyList())
    val seenApps: StateFlow<List<SeenApp>> = _seenApps.asStateFlow()

    private val _mirrorEvents = MutableStateFlow<List<MirroredEvent>>(emptyList())
    val mirrorEvents: StateFlow<List<MirroredEvent>> = _mirrorEvents.asStateFlow()

    private val _nowPlaying = MutableStateFlow<NowPlayingTrack?>(null)
    val nowPlaying: StateFlow<NowPlayingTrack?> = _nowPlaying.asStateFlow()

    fun setWifiIp(ip: String) {
        val clean = ip.trim()
        prefs.edit { putString(KEY_WIFI_IP, clean) }
        _wifiIp.value = clean
    }

    fun setBleMac(mac: String) {
        prefs.edit { putString(KEY_BLE_MAC, mac) }
        _bleMac.value = mac
    }

    fun setMirrorEnabled(enabled: Boolean) {
        prefs.edit { putBoolean(KEY_MIRROR_ENABLED, enabled) }
        _mirrorEnabled.value = enabled
    }

    fun setMirrorBarOnly(barOnly: Boolean) {
        prefs.edit { putBoolean(KEY_MIRROR_BAR_ONLY, barOnly) }
        _mirrorBarOnly.value = barOnly
    }

    fun setMirrorClearOnDismiss(clear: Boolean) {
        prefs.edit { putBoolean(KEY_MIRROR_CLEAR_DISMISS, clear) }
        _mirrorClearOnDismiss.value = clear
    }

    fun setAutoMediaBanner(enabled: Boolean) {
        prefs.edit { putBoolean(KEY_AUTO_MEDIA_BANNER, enabled) }
        _autoMediaBanner.value = enabled
    }

    fun setAutoMediaArt(enabled: Boolean) {
        prefs.edit { putBoolean(KEY_AUTO_MEDIA_ART, enabled) }
        _autoMediaArt.value = enabled
    }

    fun setNowPlayingArt64(bytes8192: ByteArray?) {
        _nowPlayingArt64.value = bytes8192
    }

    fun setBleAutoReconnect(enabled: Boolean) {
        prefs.edit { putBoolean(KEY_BLE_AUTO_RECONNECT, enabled) }
        _bleAutoReconnect.value = enabled
    }

    fun setQuickDimOn(dimmed: Boolean) {
        prefs.edit { putBoolean(KEY_QUICK_DIM_ON, dimmed) }
        _quickDimOn.value = dimmed
    }

    fun updateNowPlaying(track: NowPlayingTrack): Boolean {
        val prev = _nowPlaying.value
        val changed = prev == null || prev.title != track.title || prev.artist != track.artist
        _nowPlaying.value = track
        return changed
    }

    fun toggleMutedPackage(pkg: String) {
        val next = _mutedPackages.value.toMutableSet()
        if (!next.add(pkg)) next.remove(pkg)
        prefs.edit { putStringSet(KEY_MUTED_PKGS, next) }
        _mutedPackages.value = next.toSet()
        _seenApps.update { list ->
            list.map { if (it.pkg == pkg) it.copy(muted = next.contains(pkg)) else it }
        }
    }

    fun isPackageMuted(pkg: String): Boolean = _mutedPackages.value.contains(pkg)

    fun upsertVipRule(matchText: String, badgeId: String, fullCard: Boolean = true) {
        val cleanMatch = matchText.trim()
        val cleanBadge = badgeId.trim().lowercase()
        if (cleanMatch.isBlank() || cleanBadge.isBlank()) return
        val next = _vipRules.value.filterNot {
            it.matchText.equals(cleanMatch, ignoreCase = true)
        } + VipRule(cleanMatch, cleanBadge, fullCard)
        saveVipRules(next)
        _vipRules.value = next
    }

    fun removeVipRule(matchText: String) {
        val next = _vipRules.value.filterNot { it.matchText.equals(matchText, ignoreCase = true) }
        saveVipRules(next)
        _vipRules.value = next
    }

    fun setSyncedBadges(list: List<BadgeInfo>) {
        val arr = JSONArray()
        list.forEach {
            arr.put(JSONObject().apply {
                put("id", it.id)
                put("name", it.name)
                put("hex", it.hex)
                put("img", it.hasImg)
            })
        }
        prefs.edit { putString(KEY_SYNCED_BADGES, arr.toString()) }
        _syncedBadges.value = list
    }

    fun matchVipOrBadge(title: String, body: String, pkg: String): Pair<String, Boolean>? {
        val haystack = "$title\n$body\n$pkg".lowercase()
        for (rule in _vipRules.value) {
            if (haystack.contains(rule.matchText.lowercase())) {
                return rule.badgeId to rule.fullCard
            }
        }
        val tLow = title.lowercase()
        for (b in _syncedBadges.value) {
            if (b.name.isNotBlank() && tLow.contains(b.name.lowercase())) {
                return b.id to true
            }
            if (b.id.length >= 2 && tLow == b.id.lowercase()) {
                return b.id to true
            }
        }
        return null
    }

    fun recordSeenApp(pkg: String, appName: String) {
        _seenApps.update { cur ->
            if (cur.any { it.pkg == pkg }) cur
            else (listOf(SeenApp(pkg, appName, isPackageMuted(pkg))) + cur).take(25)
        }
    }

    fun recordMirrorEvent(ev: MirroredEvent) {
        _mirrorEvents.update { cur -> (listOf(ev) + cur).take(25) }
    }

    private fun saveVipRules(list: List<VipRule>) {
        val arr = JSONArray()
        list.forEach {
            arr.put(JSONObject().apply {
                put("match", it.matchText)
                put("badge", it.badgeId)
                put("full", it.fullCard)
            })
        }
        prefs.edit { putString(KEY_VIP_RULES, arr.toString()) }
    }

    private fun loadVipRules(): List<VipRule> {
        val raw = prefs.getString(KEY_VIP_RULES, null) ?: return emptyList()
        return try {
            val arr = JSONArray(raw)
            buildList {
                for (i in 0 until arr.length()) {
                    val o = arr.getJSONObject(i)
                    add(VipRule(o.getString("match"), o.getString("badge"), o.optBoolean("full", true)))
                }
            }
        } catch (_: Exception) {
            emptyList()
        }
    }

    private fun loadSyncedBadges(): List<BadgeInfo> {
        val raw = prefs.getString(KEY_SYNCED_BADGES, null) ?: return emptyList()
        return try {
            val arr = JSONArray(raw)
            buildList {
                for (i in 0 until arr.length()) {
                    val o = arr.getJSONObject(i)
                    add(
                        BadgeInfo(
                            id = o.optString("id"),
                            name = o.optString("name"),
                            hex = o.optString("hex", "#64dcff"),
                            hasImg = o.optBoolean("img", false)
                        )
                    )
                }
            }
        } catch (_: Exception) {
            emptyList()
        }
    }

    companion object {
        private const val KEY_WIFI_IP = "wifi_ip"
        private const val KEY_BLE_MAC = "ble_mac"
        private const val KEY_MIRROR_ENABLED = "mirror_enabled"
        private const val KEY_MIRROR_BAR_ONLY = "mirror_bar_only"
        private const val KEY_MIRROR_CLEAR_DISMISS = "mirror_clear_dismiss"
        private const val KEY_AUTO_MEDIA_BANNER = "auto_media_banner"
        private const val KEY_AUTO_MEDIA_ART = "auto_media_art"
        private const val KEY_BLE_AUTO_RECONNECT = "ble_auto_reconnect"
        private const val KEY_QUICK_DIM_ON = "quick_dim_on"
        private const val KEY_MUTED_PKGS = "muted_pkgs"
        private const val KEY_VIP_RULES = "vip_rules"
        private const val KEY_SYNCED_BADGES = "synced_badges"
    }
}
