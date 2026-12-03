package com.digiframe.companion

import android.Manifest
import android.annotation.SuppressLint
import android.app.Application
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Bitmap
import android.graphics.Color
import android.location.LocationManager
import android.net.Uri
import androidx.core.content.ContextCompat
import androidx.core.net.toUri
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.digiframe.companion.ble.BleConnState
import com.digiframe.companion.ble.BleReconnectService
import com.digiframe.companion.ble.BleStatusSnapshot
import com.digiframe.companion.data.MirroredEvent
import com.digiframe.companion.data.NowPlayingTrack
import com.digiframe.companion.data.SeenApp
import com.digiframe.companion.data.VipRule
import com.digiframe.companion.media.ScreenCastService
import com.digiframe.companion.net.BadgeInfo
import com.digiframe.companion.net.CityMatch
import com.digiframe.companion.net.DiscoveredHost
import com.digiframe.companion.net.EventItem
import com.digiframe.companion.net.FrameConfig
import com.digiframe.companion.net.FrameNotifItem
import com.digiframe.companion.net.GifItem
import com.digiframe.companion.net.WifiNetItem
import com.digiframe.companion.notif.DigiNotifListener
import com.digiframe.companion.util.ImagePixelizer
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.combine
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch

data class PixelStudioState(
    val sourceUri: Uri? = null,
    val sourceBitmap: Bitmap? = null,
    val targetDim: Int = 24,
    val cropCenter: Boolean = true,
    val retro8Bit: Boolean = true,
    val contrastBoost: Boolean = true,
    val previewBitmap: Bitmap? = null,
    val mini8Bitmap: Bitmap? = null,
    val rgb565Bytes: ByteArray? = null,
    val badge24Bitmap: Bitmap? = null,
    val badge8Bitmap: Bitmap? = null,
    val badgeRgb565Bytes: ByteArray? = null,
    val doodle64Bitmap: Bitmap? = null,
    val doodleFrames: List<Bitmap> = emptyList(),
    val doodleFrameIdx: Int = 0,
    val doodleDelayMs: Int = 200,
    val doodleOnionSkin: Boolean = true,
    val busy: Boolean = false
)

data class EqUiState(
    val running: Boolean = false,
    val hasAudioPerm: Boolean = false,
    val bands: List<Int> = List(16) { 0 },
    val error: String = ""
)

data class SlideshowUiState(
    val slideCount: Int = 0,
    val playing: Boolean = false,
    val intervalSec: Int = 5,
    val currentIdx: Int = 0
)

data class ScreenCastUiState(
    val active: Boolean = false,
    val fps: Int = 0,
    val fitMode: String = "fit"
)

data class MainUiState(
    val ble: BleStatusSnapshot = BleStatusSnapshot(),
    val bleAutoReconnect: Boolean = false,
    val wifiIp: String = "",
    val mdnsHosts: List<DiscoveredHost> = emptyList(),
    val mdnsScanning: Boolean = false,
    val wifiConfig: FrameConfig? = null,
    val wifiStatusMsg: String = "Not tested yet",
    val wifiBusy: Boolean = false,
    val activeNotifs: List<FrameNotifItem> = emptyList(),
    val syncedBadges: List<BadgeInfo> = emptyList(),
    val gifs: List<GifItem> = emptyList(),
    val events: List<EventItem> = emptyList(),
    val wifiNets: List<WifiNetItem> = emptyList(),
    val frameLogs: String = "",
    val vipRules: List<VipRule> = emptyList(),
    val mirrorEnabled: Boolean = true,
    val mirrorBarOnly: Boolean = true,
    val mirrorClearOnDismiss: Boolean = true,
    val autoMediaBanner: Boolean = false,
    val autoMediaArt: Boolean = true,
    val hasNowPlayingArt: Boolean = false,
    val nowPlaying: NowPlayingTrack? = null,
    val cityResults: List<CityMatch> = emptyList(),
    val notifAccessGranted: Boolean = false,
    val blePermGranted: Boolean = false,
    val eq: EqUiState = EqUiState(),
    val slideshow: SlideshowUiState = SlideshowUiState(),
    val screenCast: ScreenCastUiState = ScreenCastUiState(),
    val seenApps: List<SeenApp> = emptyList(),
    val mirrorEvents: List<MirroredEvent> = emptyList(),
    val pixel: PixelStudioState = PixelStudioState(),
    val lastActionStatus: String = ""
)

class MainViewModel(application: Application) : AndroidViewModel(application) {
    private val app = application as DigiFrameApp

    private val mdnsHosts = MutableStateFlow<List<DiscoveredHost>>(emptyList())
    private val mdnsScanning = MutableStateFlow(false)
    private val wifiConfig = MutableStateFlow<FrameConfig?>(null)
    private val wifiStatusMsg = MutableStateFlow("Tap Verify Wi-Fi to test /api/config")
    private val wifiBusy = MutableStateFlow(false)

    private val activeNotifs = MutableStateFlow<List<FrameNotifItem>>(emptyList())
    private val gifs = MutableStateFlow<List<GifItem>>(emptyList())
    private val events = MutableStateFlow<List<EventItem>>(emptyList())
    private val wifiNets = MutableStateFlow<List<WifiNetItem>>(emptyList())
    private val frameLogs = MutableStateFlow("")
    private val cityResults = MutableStateFlow<List<CityMatch>>(emptyList())

    private val notifAccessGranted = MutableStateFlow(false)
    private val blePermGranted = MutableStateFlow(false)
    private val audioPermGranted = MutableStateFlow(false)
    private val pixelState = MutableStateFlow(PixelStudioState())
    private val lastActionStatus = MutableStateFlow("")

    private val slidePayloads = MutableStateFlow<List<ByteArray>>(emptyList())
    private val slideshowState = MutableStateFlow(SlideshowUiState())
    private var slideshowJob: Job? = null

    private val netFlow = combine(
        mdnsHosts, mdnsScanning, wifiConfig, wifiStatusMsg, wifiBusy
    ) { hosts, scanning, cfg, msg, busy -> MiscNetState(hosts, scanning, cfg, msg, busy) }

    private val frameDataFlow = combine(
        activeNotifs, gifs, events, wifiNets, frameLogs
    ) { n, g, e, w, l -> MiscFrameData(n, g, e, w, l) }

    private val permEqFlow = combine(
        notifAccessGranted,
        blePermGranted,
        audioPermGranted,
        app.eq.running,
        app.eq.bands
    ) { n, b, a, eqRun, eqBands -> MiscPermEq(n, b, a, eqRun, eqBands) }

    private val mirrorFlow = combine(
        app.prefs.mirrorEnabled,
        app.prefs.mirrorBarOnly,
        app.prefs.mirrorClearOnDismiss,
        app.prefs.autoMediaBanner,
        app.prefs.nowPlaying
    ) { en, bar, clr, autoMed, np -> MiscMirrorFlags(en, bar, clr, autoMed, np) }

    private val logsFlow = combine(
        app.prefs.seenApps,
        app.prefs.mirrorEvents,
        app.prefs.syncedBadges,
        app.prefs.vipRules,
        pixelState
    ) { apps, evs, badges, rules, px -> MiscLists(apps, evs, badges, rules, px) }

    private val mediaAuxFlow = combine(
        combine(
            slideshowState,
            ScreenCastService.active,
            ScreenCastService.fps,
            ScreenCastService.fitMode,
            app.prefs.bleAutoReconnect
        ) { sl, castOn, castFps, castFit, bleAuto ->
            MiscMediaAux(sl, ScreenCastUiState(castOn, castFps, castFit), bleAuto)
        },
        combine(app.prefs.autoMediaArt, app.prefs.nowPlayingArt64, cityResults) { artOn, artBytes, cities ->
            Triple(artOn, artBytes != null, cities)
        }
    ) { aux, extra -> aux to extra }

    val uiState: StateFlow<MainUiState> = combine(
        combine(app.ble.state, app.prefs.wifiIp, lastActionStatus, app.eq.error, mediaAuxFlow) { b, i, act, eqErr, auxPair ->
            MiscHeader(b, i, act, eqErr, auxPair.first, auxPair.second.first, auxPair.second.second, auxPair.second.third)
        },
        netFlow,
        frameDataFlow,
        permEqFlow,
        combine(mirrorFlow, logsFlow) { m, l -> m to l }
    ) { hdr, net, fdata, peq, (mir, lists) ->
        MainUiState(
            ble = hdr.ble,
            bleAutoReconnect = hdr.aux.bleAutoReconnect,
            wifiIp = hdr.ip,
            mdnsHosts = net.hosts,
            mdnsScanning = net.scanning,
            wifiConfig = net.cfg,
            wifiStatusMsg = net.msg,
            wifiBusy = net.busy,
            activeNotifs = fdata.notifs,
            syncedBadges = lists.badges,
            gifs = fdata.gifs,
            events = fdata.events,
            wifiNets = fdata.wifiNets,
            frameLogs = fdata.logs,
            vipRules = lists.rules,
            mirrorEnabled = mir.enabled,
            mirrorBarOnly = mir.barOnly,
            mirrorClearOnDismiss = mir.clearDismiss,
            autoMediaBanner = mir.autoMedia,
            autoMediaArt = hdr.autoMediaArt,
            hasNowPlayingArt = hdr.hasArt,
            nowPlaying = mir.nowPlaying,
            cityResults = hdr.cities,
            notifAccessGranted = peq.notif,
            blePermGranted = peq.ble,
            eq = EqUiState(peq.eqRun, peq.audio, peq.bands, hdr.eqErr),
            slideshow = hdr.aux.slideshow,
            screenCast = hdr.aux.screenCast,
            seenApps = lists.apps,
            mirrorEvents = lists.events,
            pixel = lists.pixel,
            lastActionStatus = hdr.action
        )
    }.stateIn(viewModelScope, SharingStarted.WhileSubscribed(5000), MainUiState())

    init {
        refreshPermissions()
        if (app.prefs.wifiIp.value.isNotBlank()) verifyWifi()
        if (app.prefs.bleAutoReconnect.value && app.prefs.bleMac.value.isNotBlank()) {
            BleReconnectService.start(app)
        }
    }

    fun refreshPermissions() {
        notifAccessGranted.value = DigiNotifListener.isNotificationAccessEnabled(app)
        blePermGranted.value = app.ble.hasBlePermissions()
        audioPermGranted.value = app.eq.hasAudioPermission()
    }

    fun updateWifiIp(ip: String) = app.prefs.setWifiIp(ip)
    fun startBleScan() = app.ble.startScan()
    fun stopBleScan() = app.ble.stopScan()

    fun connectBle(address: String) {
        app.prefs.setBleMac(address)
        app.ble.connect(address)
        if (app.prefs.bleAutoReconnect.value) BleReconnectService.start(app)
    }

    fun disconnectBle() {
        if (app.eq.running.value) app.eq.stop()
        app.ble.disconnect()
    }

    fun setBleAutoReconnect(enabled: Boolean) {
        app.prefs.setBleAutoReconnect(enabled)
        if (enabled) BleReconnectService.start(app) else BleReconnectService.stop(app)
    }

    fun pingBle() {
        val ok = app.ble.sendCommand("STATUS")
        lastActionStatus.value = if (ok) "BLE STATUS sent" else "BLE not connected"
    }

    fun startMdnsScan() {
        mdnsHosts.value = emptyList()
        mdnsScanning.value = true
        app.wifi.startMdnsDiscovery(
            onFound = { host ->
                val cur = mdnsHosts.value.filterNot { it.hostIp == host.hostIp }
                mdnsHosts.value = cur + host
                if (host.serviceName.contains("digiframe", ignoreCase = true)) {
                    app.prefs.setWifiIp(host.hostIp)
                }
            },
            onError = { err ->
                mdnsScanning.value = false
                wifiStatusMsg.value = err
            }
        )
    }

    fun stopMdnsScan() {
        mdnsScanning.value = false
        app.wifi.stopMdnsDiscovery()
    }

    fun verifyWifi() {
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isBlank()) {
            wifiStatusMsg.value = "Enter an IP or run mDNS scan"
            return
        }
        viewModelScope.launch {
            wifiBusy.value = true
            wifiStatusMsg.value = "Checking http://$ip/api/config..."
            app.wifi.getConfig(ip).onSuccess { cfg ->
                wifiConfig.value = cfg
                wifiStatusMsg.value = "Online: ${cfg.devName} (fw ${cfg.fw}, ${cfg.ssid}, ${cfg.heapKb} KB)"
                refreshAllWifiLists()
            }.onFailure { e ->
                wifiConfig.value = null
                wifiStatusMsg.value = "Wi-Fi failed: ${e.message}"
            }
            wifiBusy.value = false
        }
    }

    fun refreshAllWifiLists() {
        refreshNotifs(); refreshBadges(); refreshGifs(); refreshEvents(); refreshWifiNets(); refreshLogs()
    }

    fun refreshNotifs() = launchIpCall { ip -> app.wifi.getNotifs(ip).onSuccess { activeNotifs.value = it } }
    fun refreshBadges() = launchIpCall { ip -> app.wifi.getBadges(ip).onSuccess { app.prefs.setSyncedBadges(it) } }
    fun refreshGifs() = launchIpCall { ip -> app.wifi.getGifs(ip).onSuccess { gifs.value = it } }
    fun refreshEvents() = launchIpCall { ip -> app.wifi.getEvents(ip).onSuccess { events.value = it } }
    fun refreshWifiNets() = launchIpCall { ip -> app.wifi.getWifiNets(ip).onSuccess { wifiNets.value = it } }
    fun refreshLogs() = launchIpCall { ip -> app.wifi.getLogs(ip).onSuccess { frameLogs.value = it } }

    private inline fun launchIpCall(crossinline block: suspend (String) -> Unit) {
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isBlank()) return
        viewModelScope.launch { block(ip) }
    }

    // ---- Focus / Pomodoro Timer ----
    fun startTimerSec(seconds: Int) =
        dispatchAction("TMR:$seconds", "timer", mapOf("s" to seconds.toString()))

    fun startPomodoroLoop(workSec: Int = 1500, breakSec: Int = 300) =
        dispatchAction(
            "POM:$workSec,$breakSec,1",
            "timer",
            mapOf("loop" to "1", "w" to workSec.toString(), "b" to breakSec.toString())
        )

    fun stopTimer() = dispatchAction("TMR:0", "timer", mapOf("s" to "0"))

    // ---- Media: EQ Visualizer + Screen Cast + Photo Slideshow + Pixel Art ----
    fun toggleEqVisualizer() {
        if (app.eq.running.value) {
            app.eq.stop()
            lastActionStatus.value = "Music EQ stream stopped"
            return
        }
        if (app.ble.state.value.state != BleConnState.Connected) {
            lastActionStatus.value = "Connect BLE first to stream live EQ"
            return
        }
        if (!app.eq.hasAudioPermission()) {
            lastActionStatus.value = "Grant Microphone permission to read audio spectrum"
            return
        }
        app.ble.sendCommand("AMB:5")
        val ok = app.eq.start()
        lastActionStatus.value = if (ok) "Streaming 16-band EQ over BLE (Ambient #5)" else app.eq.error.value
    }

    fun setScreenCastFit(mode: String) = ScreenCastService.setFitMode(mode)
    fun stopScreenCast() = ScreenCastService.stop(app)

    fun onPickSlides(uris: List<Uri>) {
        if (uris.isEmpty()) return
        viewModelScope.launch(Dispatchers.IO) {
            val frames = uris.mapNotNull { u ->
                val bmp = ImagePixelizer.decodeSourceBitmap(app, u) ?: return@mapNotNull null
                ImagePixelizer.convertToPixelArt(
                    bmp, 64, pixelState.value.cropCenter,
                    pixelState.value.retro8Bit, pixelState.value.contrastBoost
                ).rgb565Bytes
            }
            slidePayloads.value = frames
            slideshowState.value = slideshowState.value.copy(slideCount = frames.size, currentIdx = 0)
            lastActionStatus.value = "Prepared ${frames.size} 64×64 slideshow frames"
        }
    }

    fun startSlideshow(intervalSec: Int) {
        val ip = app.prefs.wifiIp.value.trim()
        val frames = slidePayloads.value
        if (ip.isBlank() || frames.isEmpty()) {
            lastActionStatus.value = "Pick photos and verify Wi-Fi IP first"
            return
        }
        slideshowJob?.cancel()
        val iv = intervalSec.coerceIn(2, 120)
        slideshowState.value = slideshowState.value.copy(playing = true, intervalSec = iv)
        slideshowJob = viewModelScope.launch(Dispatchers.IO) {
            app.wifi.postForm(ip, "caststart")
            var idx = 0
            while (isActive && slideshowState.value.playing) {
                val payload = slidePayloads.value
                if (payload.isEmpty()) break
                val i = idx % payload.size
                slideshowState.value = slideshowState.value.copy(currentIdx = i)
                app.wifi.postCastFrameOnly(ip, payload[i])
                idx++
                delay(iv * 1000L)
            }
        }
    }

    fun stopSlideshow() {
        slideshowJob?.cancel()
        slideshowJob = null
        slideshowState.value = slideshowState.value.copy(playing = false)
        sendStop()
    }

    fun setAutoMediaBanner(enabled: Boolean) = app.prefs.setAutoMediaBanner(enabled)
    fun setAutoMediaArt(enabled: Boolean) = app.prefs.setAutoMediaArt(enabled)

    fun sendNowPlayingArtToFrame() {
        val ip = app.prefs.wifiIp.value.trim()
        val art = app.prefs.nowPlayingArt64.value
        val np = app.prefs.nowPlaying.value ?: return
        if (ip.isBlank() || art == null) {
            sendNowPlayingToFrame(asCard = true)
            return
        }
        val ticker = if (np.artist.isNotBlank()) "${np.artist} - ${np.title}" else np.title
        viewModelScope.launch {
            app.wifi.pushStillFrame64(ip, art, ticker.take(72))
                .onSuccess { lastActionStatus.value = "Pushed 64×64 album art + ticker" }
                .onFailure { sendNowPlayingToFrame(asCard = true) }
        }
    }

    fun startPlaylist(on: Boolean, spec: String = "") {
        val cmd = if (on) (if (spec.isNotBlank()) "PL:1:${spec.trim()}" else "PL:1") else "PL:0"
        val params = buildMap {
            put("on", if (on) "1" else "0")
            if (spec.isNotBlank()) put("spec", spec.trim())
        }
        dispatchAction(cmd, "playlist", params)
    }

    fun showQrCard(kind: String, customText: String = "") {
        when (kind) {
            "web" -> postWifiOnly("qr", mapOf("web" to "1"))
            "wifi" -> postWifiOnly("qr", mapOf("wifi" to "1"))
            else -> {
                val txt = customText.trim()
                if (txt.isNotBlank()) dispatchAction("QR:$txt", "qr", mapOf("t" to txt))
            }
        }
    }

    fun saveStickyNote(note: String, streak: Int, bump: Boolean, clr: Boolean) {
        val params = buildMap {
            if (clr) put("clr", "1")
            else {
                put("t", note.trim())
                if (bump) put("bump", "1") else put("st", streak.coerceAtLeast(0).toString())
            }
        }
        if (app.ble.state.value.state == BleConnState.Connected && !clr) {
            app.ble.sendCommand("STICKY:${if (bump) streak + 1 else streak}|${note.trim()}")
        }
        postWifiOnly("sticky", params)
    }

    fun saveSpaceTrackers(rocket: Boolean, flight: Boolean) =
        postWifiOnly("space", mapOf("rocket" to if (rocket) "1" else "0", "flight" to if (flight) "1" else "0"))

    fun searchCities(query: String) {
        val q = query.trim()
        if (q.isBlank()) {
            cityResults.value = emptyList()
            return
        }
        viewModelScope.launch {
            lastActionStatus.value = "Searching '$q'..."
            app.wifi.searchCities(q)
                .onSuccess { list ->
                    cityResults.value = list
                    lastActionStatus.value = if (list.isEmpty()) "No matching city found" else "Tap a city below to save location"
                }
                .onFailure { e ->
                    lastActionStatus.value = "City search error: ${e.message}"
                }
        }
    }

    fun selectCity(city: CityMatch) {
        cityResults.value = emptyList()
        if (app.ble.state.value.state == BleConnState.Connected) {
            app.ble.sendCommand("LOC:${city.lat},${city.lon}")
        }
        postWifiOnly("loc", mapOf("la" to city.lat, "lo" to city.lon, "city" to city.label))
    }

    @SuppressLint("MissingPermission")
    fun usePhoneGps(onNeedLocationPerm: () -> Unit) {
        val fine = ContextCompat.checkSelfPermission(app, Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED
        val coarse = ContextCompat.checkSelfPermission(app, Manifest.permission.ACCESS_COARSE_LOCATION) == PackageManager.PERMISSION_GRANTED
        if (!fine && !coarse) {
            onNeedLocationPerm()
            return
        }
        val lm = app.getSystemService(Context.LOCATION_SERVICE) as LocationManager
        val loc = listOf(LocationManager.GPS_PROVIDER, LocationManager.NETWORK_PROVIDER, LocationManager.PASSIVE_PROVIDER)
            .firstNotNullOfOrNull { prov -> runCatching { lm.getLastKnownLocation(prov) }.getOrNull() }
        if (loc == null) {
            lastActionStatus.value = "Phone GPS unavailable — use City Search above"
            return
        }
        val la = String.format(java.util.Locale.US, "%.4f", loc.latitude)
        val lo = String.format(java.util.Locale.US, "%.4f", loc.longitude)
        if (app.ble.state.value.state == BleConnState.Connected) app.ble.sendCommand("LOC:$la,$lo")
        postWifiOnly("loc", mapOf("la" to la, "lo" to lo, "city" to "Phone GPS"))
    }

    fun sendNowPlayingToFrame(asCard: Boolean) {
        val np = app.prefs.nowPlaying.value ?: return
        val track = if (np.artist.isNotBlank()) "${np.title} - ${np.artist}" else np.title
        if (asCard) sendCard(np.appName.take(18), track.take(64), "bolt", "#1db954")
        else sendMessage(track)
    }

    fun onPickImage(uri: Uri) {
        viewModelScope.launch(Dispatchers.IO) {
            val bmp = ImagePixelizer.decodeSourceBitmap(app, uri)
            if (bmp == null) {
                lastActionStatus.value = "Could not decode image"
                return@launch
            }
            pixelState.value = pixelState.value.copy(sourceUri = uri, sourceBitmap = bmp)
            renderPixelPreview()
        }
    }

    fun onPickBadgeImage(uri: Uri) {
        viewModelScope.launch(Dispatchers.IO) {
            val bmp = ImagePixelizer.decodeSourceBitmap(app, uri)
            if (bmp == null) {
                lastActionStatus.value = "Could not decode photo"
                return@launch
            }
            pixelState.value = pixelState.value.copy(sourceUri = uri, sourceBitmap = bmp, targetDim = 24)
            renderBadgeFromSource()
            renderPixelPreview()
        }
    }

    fun updatePixelOptions(
        targetDim: Int = pixelState.value.targetDim,
        cropCenter: Boolean = pixelState.value.cropCenter,
        retro8Bit: Boolean = pixelState.value.retro8Bit,
        contrastBoost: Boolean = pixelState.value.contrastBoost
    ) {
        pixelState.value = pixelState.value.copy(
            targetDim = targetDim, cropCenter = cropCenter,
            retro8Bit = retro8Bit, contrastBoost = contrastBoost
        )
        renderBadgeFromSource()
        renderPixelPreview()
    }

    private fun renderBadgeFromSource() {
        val st = pixelState.value
        val src = st.sourceBitmap ?: return
        viewModelScope.launch(Dispatchers.Default) {
            val res = ImagePixelizer.convertToPixelArt(src, 24, st.cropCenter, st.retro8Bit, st.contrastBoost)
            pixelState.value = pixelState.value.copy(
                badge24Bitmap = res.primaryBitmap,
                badge8Bitmap = res.mini8Bitmap,
                badgeRgb565Bytes = res.rgb565Bytes
            )
        }
    }

    private fun renderPixelPreview() {
        val st = pixelState.value
        val src = st.sourceBitmap ?: return
        viewModelScope.launch(Dispatchers.Default) {
            val res = ImagePixelizer.convertToPixelArt(src, st.targetDim, st.cropCenter, st.retro8Bit, st.contrastBoost)
            pixelState.value = pixelState.value.copy(
                previewBitmap = res.primaryBitmap,
                mini8Bitmap = res.mini8Bitmap,
                rgb565Bytes = res.rgb565Bytes
            )
        }
    }

    fun paintBadgePixel(base: Bitmap, gx: Int, gy: Int, argb: Int, mirrorX: Boolean) {
        val next = base.copy(Bitmap.Config.ARGB_8888, true)
        next.setPixel(gx.coerceIn(0, 23), gy.coerceIn(0, 23), argb)
        if (mirrorX) next.setPixel((23 - gx).coerceIn(0, 23), gy.coerceIn(0, 23), argb)
        setCustomBadgeBitmap(next)
    }

    private fun blankDoodle64(): Bitmap =
        Bitmap.createBitmap(64, 64, Bitmap.Config.ARGB_8888).apply { eraseColor(Color.BLACK) }

    private fun ensuredDoodleFrames(): Pair<List<Bitmap>, Int> {
        val px = pixelState.value
        val existing = px.doodleFrames
        if (existing.isNotEmpty()) {
            return existing to px.doodleFrameIdx.coerceIn(0, existing.lastIndex)
        }
        val initial = px.doodle64Bitmap ?: blankDoodle64()
        return listOf(initial) to 0
    }

    fun selectDoodleFrame(idx: Int) {
        val (frames, _) = ensuredDoodleFrames()
        val safeIdx = idx.coerceIn(0, frames.lastIndex)
        pixelState.value = pixelState.value.copy(
            doodleFrames = frames,
            doodleFrameIdx = safeIdx,
            doodle64Bitmap = frames[safeIdx]
        )
    }

    fun addDoodleFrame(duplicateCurrent: Boolean = false) {
        val (frames, idx) = ensuredDoodleFrames()
        if (frames.size >= 16) {
            lastActionStatus.value = "Max 16 doodle frames reached"
            return
        }
        val newFrame = if (duplicateCurrent) {
            frames[idx].copy(Bitmap.Config.ARGB_8888, true)
        } else {
            blankDoodle64()
        }
        val next = frames.toMutableList().apply { add(idx + 1, newFrame) }
        val newIdx = idx + 1
        pixelState.value = pixelState.value.copy(
            doodleFrames = next,
            doodleFrameIdx = newIdx,
            doodle64Bitmap = newFrame
        )
    }

    fun deleteDoodleFrame() {
        val (frames, idx) = ensuredDoodleFrames()
        if (frames.size <= 1) {
            clearDoodle()
            return
        }
        val next = frames.toMutableList().apply { removeAt(idx) }
        val newIdx = idx.coerceIn(0, next.lastIndex)
        pixelState.value = pixelState.value.copy(
            doodleFrames = next,
            doodleFrameIdx = newIdx,
            doodle64Bitmap = next[newIdx]
        )
    }

    fun setDoodleDelayMs(delayMs: Int) {
        pixelState.value = pixelState.value.copy(doodleDelayMs = delayMs.coerceIn(50, 1000))
    }

    fun toggleDoodleOnionSkin() {
        pixelState.value = pixelState.value.copy(doodleOnionSkin = !pixelState.value.doodleOnionSkin)
    }

    fun paintDoodlePixel(gx: Int, gy: Int, argb: Int, brush2x2: Boolean) {
        val (frames, idx) = ensuredDoodleFrames()
        val cur = frames[idx]
        val next = cur.copy(Bitmap.Config.ARGB_8888, true)
        val span = if (brush2x2) 2 else 1
        for (dy in 0 until span) for (dx in 0 until span) {
            val px = (gx + dx).coerceIn(0, 63)
            val py = (gy + dy).coerceIn(0, 63)
            next.setPixel(px, py, argb)
        }
        val updated = frames.toMutableList().apply { set(idx, next) }
        pixelState.value = pixelState.value.copy(
            doodleFrames = updated,
            doodleFrameIdx = idx,
            doodle64Bitmap = next
        )
    }

    fun clearDoodle() {
        val (frames, idx) = ensuredDoodleFrames()
        val blank = blankDoodle64()
        val updated = frames.toMutableList().apply { set(idx, blank) }
        pixelState.value = pixelState.value.copy(
            doodleFrames = updated,
            doodleFrameIdx = idx,
            doodle64Bitmap = blank
        )
    }

    fun sendDoodleLive() {
        val ip = app.prefs.wifiIp.value.trim()
        val (frames, idx) = ensuredDoodleFrames()
        val bmp = frames[idx]
        if (ip.isBlank()) {
            lastActionStatus.value = "Set Wi-Fi IP first to push doodle"
            return
        }
        viewModelScope.launch {
            pixelState.value = pixelState.value.copy(busy = true)
            val bytes = ImagePixelizer.bitmapToRgb565LeBytes(bmp)
            app.wifi.pushStillFrame64(ip, bytes)
                .onSuccess { lastActionStatus.value = "Doodle frame ${idx + 1} sent live to DigiFrame" }
                .onFailure { e -> lastActionStatus.value = "Doodle send error: ${e.message}" }
            pixelState.value = pixelState.value.copy(busy = false)
        }
    }

    fun saveDoodleAsGif(filename: String) {
        val ip = app.prefs.wifiIp.value.trim()
        val (frames, _) = ensuredDoodleFrames()
        if (ip.isBlank()) {
            lastActionStatus.value = "Set Wi-Fi IP first to upload doodle GIF"
            return
        }
        val clean = filename.trim().replace(Regex("[^a-zA-Z0-9_.-]"), "").ifBlank { "doodle" }
        val target = if (clean.endsWith(".gif", true)) clean else "$clean.gif"
        val delayMs = pixelState.value.doodleDelayMs
        viewModelScope.launch {
            pixelState.value = pixelState.value.copy(busy = true)
            val gifBytes = ImagePixelizer.encodeBitmapsAsGif89a(frames, delayMs)
            app.wifi.uploadGif(ip, target, gifBytes, false).onSuccess {
                app.wifi.postForm(ip, "play", mapOf("g" to target))
                refreshGifs()
                lastActionStatus.value = "Saved ${frames.size}-frame $target & playing!"
            }.onFailure { e ->
                lastActionStatus.value = "Doodle save error: ${e.message}"
            }
            pixelState.value = pixelState.value.copy(busy = false)
        }
    }

    fun importAnyGifTo64(uri: Uri, filename: String, pack: Boolean) {
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isBlank()) {
            lastActionStatus.value = "Set Wi-Fi IP first to upload GIFs"
            return
        }
        val clean = filename.trim().replace(Regex("[^a-zA-Z0-9_.-]"), "").ifBlank { "anim64" }
        val target = if (clean.endsWith(".gif", true)) clean else "$clean.gif"
        viewModelScope.launch {
            pixelState.value = pixelState.value.copy(busy = true)
            val converted = ImagePixelizer.convertAnimatedGifTo64(
                app, uri, pixelState.value.cropCenter, pixelState.value.contrastBoost
            )
            val bytes = converted?.first ?: run {
                val bmp = ImagePixelizer.decodeSourceBitmap(app, uri) ?: return@run null
                val px = ImagePixelizer.convertToPixelArt(bmp, 64, pixelState.value.cropCenter, true, pixelState.value.contrastBoost)
                ImagePixelizer.encodeRgb332Gif89a(px.primaryBitmap)
            }
            if (bytes == null) {
                lastActionStatus.value = "Could not decode GIF/image"
                pixelState.value = pixelState.value.copy(busy = false)
                return@launch
            }
            app.wifi.uploadGif(ip, target, bytes, pack).onSuccess {
                val playPath = if (pack && !target.startsWith("c_")) "c_$target" else target
                app.wifi.postForm(ip, "play", mapOf("g" to playPath))
                refreshGifs()
                val fTxt = converted?.second?.let { " ($it frames, " } ?: " ("
                lastActionStatus.value = "Uploaded $playPath$fTxt${bytes.size / 1024} KB)"
            }.onFailure { e ->
                lastActionStatus.value = "Upload failed: ${e.message}"
            }
            pixelState.value = pixelState.value.copy(busy = false)
        }
    }

    fun applyBadgeTemplate(template: String) {
        val b = Bitmap.createBitmap(24, 24, Bitmap.Config.ARGB_8888)
        b.eraseColor(Color.BLACK)
        fun dot(x: Int, y: Int, col: Int) {
            if (x in 0..23 && y in 0..23) b.setPixel(x, y, col)
        }
        fun symDot(x: Int, y: Int, col: Int) {
            dot(x, y, col); dot(23 - x, y, col)
        }
        when (template) {
            "heart" -> {
                val c = Color.rgb(255, 65, 110)
                val rows = listOf(
                    4 to (5..9), 5 to (4..10), 6 to (3..11), 7 to (3..11), 8 to (3..11),
                    9 to (4..11), 10 to (5..11), 11 to (6..11), 12 to (7..11), 13 to (8..11),
                    14 to (9..11), 15 to (10..11), 16 to (11..11)
                )
                rows.forEach { (y, xs) -> xs.forEach { x -> symDot(x, y, c) } }
            }
            "star" -> {
                val c = Color.rgb(255, 215, 50)
                for (y in 2..21) for (x in 2..21) {
                    val dx = kotlin.math.abs(x - 11.5f); val dy = kotlin.math.abs(y - 11.5f)
                    if ((dx < 2.2f && dy < 9.5f) || (dy < 2.2f && dx < 9.5f) || (dx + dy < 7.2f)) dot(x, y, c)
                }
            }
            "smile" -> {
                val ylw = Color.rgb(255, 210, 40)
                for (y in 0 until 24) for (x in 0 until 24) {
                    val d2 = (x - 11.5f) * (x - 11.5f) + (y - 11.5f) * (y - 11.5f)
                    if (d2 in 50f..98f) dot(x, y, ylw)
                }
                symDot(8, 8, ylw); symDot(8, 9, ylw); symDot(9, 8, ylw); symDot(9, 9, ylw)
                for (x in 7..16) {
                    val y = if (x in 9..14) 16 else 15
                    dot(x, y, ylw)
                }
            }
            "bolt" -> {
                val c = Color.rgb(70, 225, 255)
                val pts = listOf(12..15, 11..14, 10..13, 9..13, 8..15, 7..16, 10..16, 9..14, 8..13, 7..12, 7..10)
                pts.forEachIndexed { i, xs -> xs.forEach { x -> dot(x, 4 + i, c) } }
            }
            "twitch" -> {
                val pur = Color.rgb(145, 70, 255)
                val wht = Color.WHITE
                for (y in 4..18) for (x in 4..19) {
                    if (y == 4 || x == 4 || x == 19 || (y == 16 && x > 10) || (x == 9 && y >= 16)) dot(x, y, pur)
                    else if (y in 6..14 && x in 6..17) dot(x, y, pur)
                }
                for (y in 6..14) for (x in 6..17) dot(x, y, wht)
                for (y in 8..11) { dot(10, y, pur); dot(14, y, pur) }
            }
        }
        setCustomBadgeBitmap(b)
    }

    private fun setCustomBadgeBitmap(bmp24: Bitmap) {
        val bytes = ImagePixelizer.bitmapToRgb565LeBytes(bmp24)
        val mini8 = ImagePixelizer.subsample8x8(bmp24)
        pixelState.value = pixelState.value.copy(
            badge24Bitmap = bmp24,
            badge8Bitmap = mini8,
            badgeRgb565Bytes = bytes
        )
    }

    fun uploadBadgeToFrame(id: String, name: String, hexCol: String, createVipRule: Boolean) {
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isBlank()) {
            lastActionStatus.value = "Set Wi-Fi IP first to upload badges"
            return
        }
        val cleanId = id.trim().lowercase().replace(Regex("[^a-z0-9_-]"), "").take(18)
        if (cleanId.isBlank()) {
            lastActionStatus.value = "Enter a valid badge ID"
            return
        }
        val cleanName = name.trim().ifBlank { cleanId }
        viewModelScope.launch {
            pixelState.value = pixelState.value.copy(busy = true)
            val badgeBytes = pixelState.value.badgeRgb565Bytes ?: run {
                val src = pixelState.value.sourceBitmap
                if (src != null) ImagePixelizer.convertToPixelArt(
                    src, 24, pixelState.value.cropCenter,
                    pixelState.value.retro8Bit, pixelState.value.contrastBoost
                ).rgb565Bytes else null
            }
            app.wifi.uploadBadge(ip, cleanId, cleanName, hexCol, badgeBytes).onSuccess {
                if (createVipRule) app.prefs.upsertVipRule(cleanName, cleanId, true)
                refreshBadges()
                lastActionStatus.value = "Badge '$cleanName' ($cleanId) saved"
            }.onFailure { e ->
                lastActionStatus.value = "Badge upload failed: ${e.message}"
            }
            pixelState.value = pixelState.value.copy(busy = false)
        }
    }

    fun deleteBadge(id: String) {
        postWifiOnly("badgedel", mapOf("id" to id))
        viewModelScope.launch { delay(300); refreshBadges() }
    }

    fun push64PreviewToScreen() {
        val ip = app.prefs.wifiIp.value.trim()
        val src = pixelState.value.sourceBitmap
        if (ip.isBlank() || src == null) {
            lastActionStatus.value = "Need Wi-Fi IP and selected photo"
            return
        }
        viewModelScope.launch {
            pixelState.value = pixelState.value.copy(busy = true)
            val res = ImagePixelizer.convertToPixelArt(
                src, 64, pixelState.value.cropCenter,
                pixelState.value.retro8Bit, pixelState.value.contrastBoost
            )
            app.wifi.pushStillFrame64(ip, res.rgb565Bytes)
                .onSuccess { lastActionStatus.value = "64×64 pixel picture displayed on DigiFrame" }
                .onFailure { e -> lastActionStatus.value = "Push failed: ${e.message}" }
            pixelState.value = pixelState.value.copy(busy = false)
        }
    }

    fun save64AsGifOnFrame(filename: String, characterPack: Boolean, playNow: Boolean) {
        val ip = app.prefs.wifiIp.value.trim()
        val src = pixelState.value.sourceBitmap
        if (ip.isBlank() || src == null) {
            lastActionStatus.value = "Need Wi-Fi IP and selected photo"
            return
        }
        val cleanName = filename.trim().replace(Regex("[^a-zA-Z0-9_.-]"), "")
        if (cleanName.isBlank()) {
            lastActionStatus.value = "Enter a GIF filename"
            return
        }
        viewModelScope.launch {
            pixelState.value = pixelState.value.copy(busy = true)
            val px = ImagePixelizer.convertToPixelArt(
                src, 64, pixelState.value.cropCenter, true, pixelState.value.contrastBoost
            )
            val gifBytes = ImagePixelizer.encodeRgb332Gif89a(px.primaryBitmap)
            val targetName = if (cleanName.endsWith(".gif", true)) cleanName else "$cleanName.gif"
            app.wifi.uploadGif(ip, targetName, gifBytes, characterPack).onSuccess {
                if (playNow) {
                    val playPath = if (characterPack && !targetName.startsWith("c_")) "c_$targetName" else targetName
                    app.wifi.postForm(ip, "play", mapOf("g" to playPath))
                }
                refreshGifs()
                lastActionStatus.value = "Saved 8-bit GIF $targetName (${gifBytes.size / 1024} KB)"
            }.onFailure { e ->
                lastActionStatus.value = "GIF upload failed: ${e.message}"
            }
            pixelState.value = pixelState.value.copy(busy = false)
        }
    }

    fun playGif(name: String) = dispatchAction("GIF:$name", "play", mapOf("g" to name))
    fun deleteGif(name: String) {
        postWifiOnly("del", mapOf("g" to name))
        viewModelScope.launch { delay(300); refreshGifs() }
    }

    fun setCameoInterval(mins: Int) = postWifiOnly("interval", mapOf("m" to mins.coerceAtLeast(0).toString()))

    // ---- Now / Games / Social / Settings actions ----
    fun sendStop() = dispatchAction("STOP", "stop")
    fun sendCelebrate() = dispatchAction("CELEBRATE", "celebrate")

    fun sendMessage(text: String, pin: Boolean = false) {
        if (text.isBlank()) return
        dispatchAction("${if (pin) "PIN" else "MSG"}:$text", "msg", mapOf("t" to text))
    }

    fun setBrightness(value: Int) {
        val v = value.coerceIn(1, 255)
        dispatchAction("BRIGHT:$v", "brightness", mapOf("v" to v.toString()))
    }

    fun startAmbient(idx: Int, withClock: Boolean) =
        dispatchAction("AMB:$idx", "ambient", mapOf("s" to idx.toString(), "c" to if (withClock) "1" else "0"))

    fun startArcade(gameIdx: Int) =
        dispatchAction("ARC:$gameIdx", "arcade", mapOf("g" to gameIdx.toString()))

    fun sendPad(action: String) {
        if (app.ble.state.value.state == BleConnState.Connected) {
            app.ble.sendCommand("PAD:$action")
            return
        }
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isNotBlank()) {
            viewModelScope.launch { app.wifi.postForm(ip, "pad", mapOf("a" to action)) }
        }
    }

    fun sendCard(title: String, sub: String, icon: String, hexCol: String) =
        postWifiOnly("card", mapOf("t" to title, "s" to sub, "i" to icon, "c" to hexCol))

    fun saveFeeds(twitch: String, yt: String, rss: String) =
        postWifiOnly("feeds", mapOf("tw" to twitch.trim(), "yt" to yt.trim(), "rss" to rss.trim()))

    fun toggleClock24h(h24: Boolean) = postWifiOnly("clock", mapOf("v" to if (h24) "24" else "12"))
    fun toggleTempUnit(f: Boolean) = postWifiOnly("tempunit", mapOf("v" to if (f) "f" else "c"))
    fun rotateScreen(delta: Int) {
        val cur = wifiConfig.value?.orient ?: 0
        postWifiOnly("orient", mapOf("v" to ((cur + delta + 4) % 4).toString()))
    }

    fun saveNight(en: Boolean, startHr: Int, endHr: Int, bright: Int, red: Boolean) =
        postWifiOnly(
            "night",
            mapOf(
                "en" to if (en) "1" else "0",
                "s" to startHr.coerceIn(0, 23).toString(),
                "e" to endHr.coerceIn(0, 23).toString(),
                "b" to bright.coerceIn(1, 255).toString(),
                "red" to if (red) "1" else "0"
            )
        )

    fun saveLayout(
        style: Int, sec: Boolean, part: Boolean, spark: Boolean, aqi: Boolean,
        cTime: String, cDate: String, cTemp: String, cAcc: String, quiet: Boolean = false
    ) {
        if (app.ble.state.value.state == BleConnState.Connected) {
            val cmd = "LAYOUT:$style,${if (sec) 1 else 0},${if (part) 1 else 0},${if (spark) 1 else 0},${if (aqi) 1 else 0},$cTime,$cDate,$cTemp,$cAcc"
            app.ble.sendCommand(cmd)
        }
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isNotBlank()) {
            viewModelScope.launch {
                val res = app.wifi.postForm(
                    ip, "layout",
                    mapOf(
                        "st" to style.toString(),
                        "sec" to if (sec) "1" else "0",
                        "pt" to if (part) "1" else "0",
                        "sp" to if (spark) "1" else "0",
                        "aq" to if (aqi) "1" else "0",
                        "ct" to cTime, "cd" to cDate, "ctp" to cTemp, "ca" to cAcc
                    )
                )
                if (!quiet) {
                    res.onSuccess {
                        lastActionStatus.value = "Clock layout saved"
                        app.wifi.getConfig(ip).onSuccess { wifiConfig.value = it }
                    }.onFailure { e ->
                        lastActionStatus.value = "Layout error: ${e.message}"
                    }
                }
            }
        }
    }

    fun addEvent(date: String, type: String, msg: String) {
        postWifiOnly("events", mapOf("d" to date.trim(), "t" to type, "m" to msg.trim()))
        viewModelScope.launch { delay(300); refreshEvents() }
    }

    fun deleteEvent(date: String) {
        postWifiOnly("eventdel", mapOf("d" to date))
        viewModelScope.launch { delay(300); refreshEvents() }
    }

    fun saveWifi(ssid: String, pass: String) {
        if (ssid.isBlank()) return
        if (app.ble.state.value.state == BleConnState.Connected) app.ble.sendCommand("WIFI:$ssid|$pass")
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isNotBlank()) {
            postWifiOnly("wifi", mapOf("s" to ssid, "p" to pass))
            viewModelScope.launch { delay(1200); refreshWifiNets() }
        }
    }

    fun forgetWifi(ssid: String) {
        postWifiOnly("wifidel", mapOf("s" to ssid))
        viewModelScope.launch { delay(300); refreshWifiNets() }
    }

    fun syncPhoneTimeBle() {
        val epochSec = System.currentTimeMillis() / 1000L
        if (app.ble.state.value.state == BleConnState.Connected) {
            app.ble.sendCommand("TIME:$epochSec")
            lastActionStatus.value = "Sent TIME:$epochSec via BLE"
        } else {
            lastActionStatus.value = "Connect BLE first for phone epoch sync"
        }
    }

    fun autoLocWifi() {
        postWifiOnly("autoloc", emptyMap())
        viewModelScope.launch { delay(1800); verifyWifi() }
    }

    fun saveTelegram(tok: String, chat: String) =
        postWifiOnly("tgconfig", mapOf("t" to tok.trim(), "c" to chat.trim()))

    fun testTelegram() = postWifiOnly("tgtest", emptyMap())

    fun saveMqtt(en: Boolean, host: String, port: Int, user: String, pass: String) =
        postWifiOnly(
            "mqtt",
            mapOf("en" to if (en) "1" else "0", "h" to host.trim(), "p" to port.toString(), "u" to user.trim(), "w" to pass)
        )

    fun saveSchedule(
        dndEn: Boolean, dndSt: Int, dndEnd: Int,
        eveScene: Int, eveHr: Int,
        mornEn: Boolean, mornHr: Int,
        giftMsg: String
    ) {
        if (app.ble.state.value.state == BleConnState.Connected) {
            app.ble.sendCommand(
                "SCHED:${if (dndEn) 1 else 0},$dndSt,$dndEnd,$eveScene,$eveHr,${if (mornEn) 1 else 0},$mornHr"
            )
        }
        postWifiOnly(
            "schedule",
            mapOf(
                "dnd" to if (dndEn) "1" else "0",
                "ds" to dndSt.coerceIn(0, 23).toString(),
                "de" to dndEnd.coerceIn(0, 23).toString(),
                "es" to eveScene.coerceIn(-1, 10).toString(),
                "eh" to eveHr.coerceIn(0, 23).toString(),
                "mb" to if (mornEn) "1" else "0",
                "mh" to mornHr.coerceIn(0, 23).toString(),
                "gw" to giftMsg.trim(),
                "gr" to if (giftMsg.isNotBlank()) "1" else "0"
            )
        )
    }

    fun shareBackupJson() {
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isBlank()) {
            lastActionStatus.value = "Verify Wi-Fi first to export backup"
            return
        }
        viewModelScope.launch {
            app.wifi.getBackupJson(ip).onSuccess { json ->
                val share = Intent(Intent.ACTION_SEND).apply {
                    type = "application/json"
                    putExtra(Intent.EXTRA_SUBJECT, "DigiFrame Backup JSON")
                    putExtra(Intent.EXTRA_TEXT, json)
                    addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                }
                app.startActivity(Intent.createChooser(share, "Save / Share DigiFrame Backup").apply {
                    addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                })
                lastActionStatus.value = "Exported backup (${json.length} bytes)"
            }.onFailure { e ->
                lastActionStatus.value = "Backup export failed: ${e.message}"
            }
        }
    }

    fun restoreBackupFromUri(uri: Uri) {
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isBlank()) {
            lastActionStatus.value = "Verify Wi-Fi first to restore backup"
            return
        }
        viewModelScope.launch(Dispatchers.IO) {
            val txt = app.contentResolver.openInputStream(uri)?.bufferedReader()?.use { it.readText() }
            if (txt.isNullOrBlank()) {
                lastActionStatus.value = "Could not read backup file"
                return@launch
            }
            app.wifi.postRestoreJson(ip, txt).onSuccess {
                verifyWifi()
                lastActionStatus.value = "Backup restored!"
            }.onFailure { e ->
                lastActionStatus.value = "Restore failed: ${e.message}"
            }
        }
    }

    fun factoryResetFrame() {
        val bleOn = app.ble.state.value.state == BleConnState.Connected
        val ip = app.prefs.wifiIp.value.trim()
        if (!bleOn && ip.isBlank()) {
            lastActionStatus.value = "Connect BLE or Wi-Fi first"
            return
        }
        if (bleOn) app.ble.sendCommand("FACTORYRESET")
        if (ip.isNotBlank()) {
            viewModelScope.launch { app.wifi.postForm(ip, "factoryreset") }
        }
        wifiConfig.value = null
        activeNotifs.value = emptyList()
        app.prefs.setSyncedBadges(emptyList())
        lastActionStatus.value = "Factory reset triggered — look for QR setup on DigiFrame"
    }

    fun openExternalUrl(url: String) {
        app.startActivity(Intent(Intent.ACTION_VIEW, url.toUri()).apply {
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        })
    }

    fun sendTestNotif(id: String, sender: String, text: String, barOnly: Boolean) {
        val cleanId = id.trim().lowercase()
        val cleanSender = sender.trim().ifBlank { "Test" }
        val cleanText = text.trim()
        if (app.ble.state.value.state == BleConnState.Connected) {
            val cmd = if (barOnly) "MININOTIF:$cleanId||$cleanSender|$cleanText" else "NOTIF:$cleanId|$cleanSender|$cleanText"
            app.ble.sendCommand(cmd)
            lastActionStatus.value = "Sent $cmd via BLE"
            refreshNotifs()
            return
        }
        val params = buildMap {
            put("id", cleanId); put("s", cleanSender); put("t", cleanText)
            if (barOnly) put("bar", "1")
        }
        postWifiOnly("notif", params, alsoRefreshNotifs = true)
    }

    fun clearNotif(id: String) {
        if (app.ble.state.value.state == BleConnState.Connected) {
            app.ble.sendCommand(if (id.isBlank()) "NOTIFCLEAR" else "NOTIFCLEAR:$id")
        }
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isNotBlank()) {
            postWifiOnly("notifclear", if (id.isBlank()) emptyMap() else mapOf("id" to id), alsoRefreshNotifs = true)
        }
    }

    fun updateFrameNotifCfg(showText: Boolean, barPos: Int, castMode: Int) {
        if (app.ble.state.value.state == BleConnState.Connected) {
            app.ble.sendCommand("NOTIFCFG:${if (showText) 1 else 0},$barPos,$castMode")
        }
        postWifiOnly("notifcfg", mapOf("txt" to if (showText) "1" else "0", "bar" to barPos.toString(), "cast" to castMode.toString()))
    }

    fun addVipRule(matchText: String, badgeId: String) = app.prefs.upsertVipRule(matchText, badgeId, true)
    fun removeVipRule(matchText: String) = app.prefs.removeVipRule(matchText)
    fun setMirrorEnabled(enabled: Boolean) = app.prefs.setMirrorEnabled(enabled)
    fun setMirrorBarOnly(barOnly: Boolean) = app.prefs.setMirrorBarOnly(barOnly)
    fun setMirrorClearOnDismiss(clear: Boolean) = app.prefs.setMirrorClearOnDismiss(clear)
    fun toggleMutedPackage(pkg: String) = app.prefs.toggleMutedPackage(pkg)

    fun openUrl(path: String = "/", useHttps: Boolean = false) {
        val ip = app.prefs.wifiIp.value.trim().ifBlank { "digiframe.local" }
        val scheme = if (useHttps) "https" else "http"
        app.startActivity(Intent(Intent.ACTION_VIEW, "$scheme://$ip$path".toUri()).apply {
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        })
    }

    fun openCastWithStart() {
        val ip = app.prefs.wifiIp.value.trim().ifBlank { "digiframe.local" }
        viewModelScope.launch {
            app.wifi.postForm(ip, "caststart")
            openUrl("/cast", useHttps = true)
        }
    }

    private fun dispatchAction(bleCmd: String, httpEndpoint: String, params: Map<String, String> = emptyMap()) {
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isNotBlank() && (wifiConfig.value != null || app.ble.state.value.state != BleConnState.Connected)) {
            postWifiOnly(httpEndpoint, params)
            return
        }
        if (app.ble.state.value.state == BleConnState.Connected) {
            val ok = app.ble.sendCommand(bleCmd)
            lastActionStatus.value = if (ok) "BLE -> $bleCmd" else "BLE send failed"
        } else if (ip.isNotBlank()) {
            postWifiOnly(httpEndpoint, params)
        } else {
            lastActionStatus.value = "Connect BLE or set Wi-Fi IP first"
        }
    }

    private fun postWifiOnly(endpoint: String, params: Map<String, String>, alsoRefreshNotifs: Boolean = false) {
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isBlank()) {
            lastActionStatus.value = "Wi-Fi IP not set"
            return
        }
        viewModelScope.launch {
            app.wifi.postForm(ip, endpoint, params)
                .onSuccess { reply ->
                    lastActionStatus.value = "Wi-Fi /$endpoint -> $reply"
                    app.wifi.getConfig(ip).onSuccess { wifiConfig.value = it }
                    if (alsoRefreshNotifs) refreshNotifs()
                }
                .onFailure { e ->
                    lastActionStatus.value = "Wi-Fi /$endpoint error: ${e.message}"
                }
        }
    }

    private data class MiscMediaAux(val slideshow: SlideshowUiState, val screenCast: ScreenCastUiState, val bleAutoReconnect: Boolean)
    private data class MiscHeader(
        val ble: BleStatusSnapshot,
        val ip: String,
        val action: String,
        val eqErr: String,
        val aux: MiscMediaAux,
        val autoMediaArt: Boolean,
        val hasArt: Boolean,
        val cities: List<CityMatch>
    )
    private data class MiscNetState(val hosts: List<DiscoveredHost>, val scanning: Boolean, val cfg: FrameConfig?, val msg: String, val busy: Boolean)
    private data class MiscFrameData(val notifs: List<FrameNotifItem>, val gifs: List<GifItem>, val events: List<EventItem>, val wifiNets: List<WifiNetItem>, val logs: String)
    private data class MiscPermEq(val notif: Boolean, val ble: Boolean, val audio: Boolean, val eqRun: Boolean, val bands: List<Int>)
    private data class MiscMirrorFlags(val enabled: Boolean, val barOnly: Boolean, val clearDismiss: Boolean, val autoMedia: Boolean, val nowPlaying: NowPlayingTrack?)
    private data class MiscLists(val apps: List<SeenApp>, val events: List<MirroredEvent>, val badges: List<BadgeInfo>, val rules: List<VipRule>, val pixel: PixelStudioState)
}
