package com.digiframe.companion.net

import android.content.Context
import android.net.nsd.NsdManager
import android.net.nsd.NsdServiceInfo
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import okhttp3.FormBody
import okhttp3.HttpUrl.Companion.toHttpUrl
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.MultipartBody
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import org.json.JSONArray
import org.json.JSONObject
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.security.SecureRandom
import java.security.cert.X509Certificate
import java.util.concurrent.TimeUnit
import javax.net.ssl.SSLContext
import javax.net.ssl.TrustManager
import javax.net.ssl.X509TrustManager

data class FrameConfig(
    val fw: String = "",
    val devName: String = "DigiFrame",
    val mode: Int = 1,
    val tmrRem: Int = 0,
    val bright: Int = 100,
    val orient: Int = 0,
    val tempF: Boolean = false,
    val h24: Boolean = true,
    val ssid: String = "",
    val wifiSt: String = "",
    val ip: String = "",
    val heapKb: Int = 0,
    val notifTxt: Boolean = true,
    val notifBar: Int = 1,
    val castNotif: Int = 1,
    val notifCnt: Int = 0,
    val nightRed: Boolean = false,
    val nightDim: Boolean = false,
    val nightStart: Int = 0,
    val nightEnd: Int = 7,
    val nightBright: Int = 3,
    val clkStyle: Int = 0,
    val showSec: Boolean = true,
    val showPart: Boolean = true,
    val showSpk: Boolean = true,
    val showAqi: Boolean = true,
    val cTime: String = "#ffffff",
    val cDate: String = "#a8aaad",
    val cTemp: String = "#ffe000",
    val cAcc: String = "#00ffff",
    val twitch: String = "",
    val yt: String = "",
    val rss: String = "",
    val lat: String = "",
    val lon: String = "",
    val city: String = "",
    val autoLoc: Boolean = true,
    val tzRule: String = "",
    val mqttEn: Boolean = false,
    val mqttHost: String = "",
    val mqttPort: Int = 1883,
    val mqttUser: String = "",
    val dndEn: Boolean = false,
    val dndSt: Int = 23,
    val dndEnd: Int = 7,
    val eveScene: Int = -1,
    val eveHr: Int = 20,
    val mornEn: Boolean = false,
    val mornHr: Int = 8,
    val giftMsg: String = "",
    val pomLoop: Boolean = false,
    val pomBrk: Boolean = false,
    val sticky: String = "",
    val streak: Int = 0,
    val rocket: Boolean = true,
    val flight: Boolean = false,
    val launch: String = "",
    val plOn: Boolean = false,
    val plSpec: String = "clk:45,amb7:20,wx:15,gif:20"
)

data class CityMatch(
    val label: String,
    val lat: String,
    val lon: String,
    val utcOffSec: Int? = null
)

data class FrameNotifItem(
    val id: String,
    val sender: String,
    val cnt: Int,
    val text: String
)

data class BadgeInfo(
    val id: String,
    val name: String,
    val hex: String,
    val hasImg: Boolean
)

data class GifItem(
    val name: String,
    val sizeBytes: Long
)

data class EventItem(
    val date: String,
    val type: String,
    val message: String
)

data class WifiNetItem(
    val ssid: String,
    val current: Boolean
)

data class DiscoveredHost(
    val serviceName: String,
    val hostIp: String,
    val port: Int
)

class WifiApi(context: Context) {
    private val client = OkHttpClient.Builder()
        .connectTimeout(3, TimeUnit.SECONDS)
        .readTimeout(6, TimeUnit.SECONDS)
        .writeTimeout(6, TimeUnit.SECONDS)
        .build()

    private val localHttpsClient: OkHttpClient by lazy {
        val tm = object : X509TrustManager {
            override fun checkClientTrusted(chain: Array<out X509Certificate>?, authType: String?) {}
            override fun checkServerTrusted(chain: Array<out X509Certificate>?, authType: String?) {}
            override fun getAcceptedIssuers(): Array<X509Certificate> = emptyArray()
        }
        val ssl = SSLContext.getInstance("TLS").apply {
            init(null, arrayOf<TrustManager>(tm), SecureRandom())
        }
        OkHttpClient.Builder()
            .sslSocketFactory(ssl.socketFactory, tm)
            .hostnameVerifier { _, _ -> true }
            .connectTimeout(4, TimeUnit.SECONDS)
            .readTimeout(5, TimeUnit.SECONDS)
            .writeTimeout(5, TimeUnit.SECONDS)
            .build()
    }

    private val nsdManager = context.getSystemService(Context.NSD_SERVICE) as? NsdManager
    private var discoveryListener: NsdManager.DiscoveryListener? = null

    fun startMdnsDiscovery(
        onFound: (DiscoveredHost) -> Unit,
        onError: (String) -> Unit
    ) {
        stopMdnsDiscovery()
        val mgr = nsdManager ?: run {
            onError("NSD service unavailable")
            return
        }
        val listener = object : NsdManager.DiscoveryListener {
            override fun onDiscoveryStarted(regType: String) {}
            override fun onServiceFound(service: NsdServiceInfo) {
                val name = service.serviceName ?: ""
                if (name.contains("digiframe", ignoreCase = true) ||
                    service.serviceType.contains("_http")
                ) {
                    @Suppress("DEPRECATION")
                    mgr.resolveService(service, object : NsdManager.ResolveListener {
                        override fun onResolveFailed(serviceInfo: NsdServiceInfo, errorCode: Int) {}
                        override fun onServiceResolved(info: NsdServiceInfo) {
                            @Suppress("DEPRECATION")
                            val ip = info.host?.hostAddress ?: return
                            if (name.contains("digiframe", ignoreCase = true) || info.port == 80) {
                                onFound(DiscoveredHost(name, ip, info.port))
                            }
                        }
                    })
                }
            }

            override fun onServiceLost(service: NsdServiceInfo) {}
            override fun onDiscoveryStopped(serviceType: String) {}
            override fun onStartDiscoveryFailed(serviceType: String, errorCode: Int) {
                onError("mDNS start failed: $errorCode")
                stopMdnsDiscovery()
            }

            override fun onStopDiscoveryFailed(serviceType: String, errorCode: Int) {
                stopMdnsDiscovery()
            }
        }
        discoveryListener = listener
        try {
            mgr.discoverServices("_http._tcp.", NsdManager.PROTOCOL_DNS_SD, listener)
        } catch (e: Exception) {
            onError("mDNS error: ${e.message}")
        }
    }

    fun stopMdnsDiscovery() {
        val listener = discoveryListener ?: return
        discoveryListener = null
        try {
            nsdManager?.stopServiceDiscovery(listener)
        } catch (_: Exception) {
        }
    }

    private fun cleanHost(hostOrIp: String): String =
        hostOrIp.trim().removePrefix("http://").removePrefix("https://").trimEnd('/')

    private fun baseUrl(hostOrIp: String): String = "http://${cleanHost(hostOrIp)}"

    suspend fun getConfig(hostOrIp: String): Result<FrameConfig> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("${baseUrl(hostOrIp)}/api/config").get().build()
            client.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                val j = JSONObject(resp.body.string())
                FrameConfig(
                    fw = j.optString("fw"),
                    devName = j.optString("devName", "DigiFrame"),
                    mode = j.optInt("mode", 1),
                    tmrRem = j.optInt("tmrRem", 0),
                    bright = j.optInt("bright", 100),
                    orient = j.optInt("orient", 0),
                    tempF = j.optBoolean("tempF", false),
                    h24 = j.optBoolean("h24", true),
                    ssid = j.optString("ssid"),
                    wifiSt = j.optString("wifiSt"),
                    ip = j.optString("ip"),
                    heapKb = j.optInt("heap"),
                    notifTxt = j.optBoolean("notifTxt", true),
                    notifBar = j.optInt("notifBar", 1),
                    castNotif = j.optInt("castNotif", 1),
                    notifCnt = j.optInt("notifCnt", 0),
                    nightRed = j.optBoolean("nightRed", false),
                    nightDim = j.optBoolean("nightDim", false),
                    nightStart = j.optInt("nightStart", 0),
                    nightEnd = j.optInt("nightEnd", 7),
                    nightBright = j.optInt("nightBright", 3),
                    clkStyle = j.optInt("clkStyle", 0),
                    showSec = j.optBoolean("showSec", true),
                    showPart = j.optBoolean("showPart", true),
                    showSpk = j.optBoolean("showSpk", true),
                    showAqi = j.optBoolean("showAqi", true),
                    cTime = j.optString("cTime", "#ffffff"),
                    cDate = j.optString("cDate", "#a8aaad"),
                    cTemp = j.optString("cTemp", "#ffe000"),
                    cAcc = j.optString("cAcc", "#00ffff"),
                    twitch = j.optString("twitch"),
                    yt = j.optString("yt"),
                    rss = j.optString("rss"),
                    lat = j.optString("lat"),
                    lon = j.optString("lon"),
                    city = j.optString("city"),
                    autoLoc = j.optBoolean("autoLoc", true),
                    tzRule = j.optString("tzRule"),
                    mqttEn = j.optBoolean("mqttEn", false),
                    mqttHost = j.optString("mqttHost"),
                    mqttPort = j.optInt("mqttPort", 1883),
                    mqttUser = j.optString("mqttUser"),
                    dndEn = j.optBoolean("dndEn", false),
                    dndSt = j.optInt("dndSt", 23),
                    dndEnd = j.optInt("dndEnd", 7),
                    eveScene = j.optInt("eveScene", -1),
                    eveHr = j.optInt("eveHr", 20),
                    mornEn = j.optBoolean("mornEn", false),
                    mornHr = j.optInt("mornHr", 8),
                    giftMsg = j.optString("giftMsg", ""),
                    pomLoop = j.optBoolean("pomLoop", false),
                    pomBrk = j.optBoolean("pomBrk", false),
                    sticky = j.optString("sticky", ""),
                    streak = j.optInt("streak", 0),
                    rocket = j.optBoolean("rocket", true),
                    flight = j.optBoolean("flight", false),
                    launch = j.optString("launch", ""),
                    plOn = j.optBoolean("plOn", false),
                    plSpec = j.optString("plSpec", "clk:45,amb7:20,wx:15,gif:20")
                )
            }
        }
    }

    suspend fun getNotifs(hostOrIp: String): Result<List<FrameNotifItem>> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("${baseUrl(hostOrIp)}/api/notifs").get().build()
            client.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                val arr = JSONArray(resp.body.string())
                buildList {
                    for (i in 0 until arr.length()) {
                        val o = arr.getJSONObject(i)
                        add(
                            FrameNotifItem(
                                id = o.optString("id"),
                                sender = o.optString("sender"),
                                cnt = o.optInt("cnt", 1),
                                text = o.optString("text")
                            )
                        )
                    }
                }
            }
        }
    }

    suspend fun getBadges(hostOrIp: String): Result<List<BadgeInfo>> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("${baseUrl(hostOrIp)}/api/badges").get().build()
            client.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                val arr = JSONArray(resp.body.string())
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
            }
        }
    }

    suspend fun getGifs(hostOrIp: String): Result<List<GifItem>> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("${baseUrl(hostOrIp)}/api/list").get().build()
            client.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                val arr = JSONArray(resp.body.string())
                buildList {
                    for (i in 0 until arr.length()) {
                        val item = arr.get(i)
                        if (item is JSONObject) {
                            add(GifItem(item.optString("name"), item.optLong("size", 0L)))
                        } else {
                            add(GifItem(item.toString(), 0L))
                        }
                    }
                }
            }
        }
    }

    suspend fun getEvents(hostOrIp: String): Result<List<EventItem>> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("${baseUrl(hostOrIp)}/api/events").get().build()
            client.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                val arr = JSONArray(resp.body.string())
                buildList {
                    for (i in 0 until arr.length()) {
                        val o = arr.getJSONObject(i)
                        add(EventItem(o.optString("date"), o.optString("type"), o.optString("message")))
                    }
                }
            }
        }
    }

    suspend fun getWifiNets(hostOrIp: String): Result<List<WifiNetItem>> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("${baseUrl(hostOrIp)}/api/wifinets").get().build()
            client.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                val arr = JSONArray(resp.body.string())
                buildList {
                    for (i in 0 until arr.length()) {
                        val o = arr.getJSONObject(i)
                        add(WifiNetItem(o.optString("ssid"), o.optBoolean("cur", false)))
                    }
                }
            }
        }
    }

    suspend fun getLogs(hostOrIp: String): Result<String> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("${baseUrl(hostOrIp)}/api/logs").get().build()
            client.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                resp.body.string()
            }
        }
    }

    suspend fun getBackupJson(hostOrIp: String): Result<String> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder().url("${baseUrl(hostOrIp)}/api/backup").get().build()
            client.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                resp.body.string()
            }
        }
    }

    suspend fun postRestoreJson(hostOrIp: String, jsonBody: String): Result<String> =
        withContext(Dispatchers.IO) {
            runCatching {
                val req = Request.Builder()
                    .url("${baseUrl(hostOrIp)}/api/restore")
                    .post(jsonBody.toRequestBody("application/json".toMediaType()))
                    .build()
                client.newCall(req).execute().use { resp ->
                    val text = resp.body.string()
                    if (!resp.isSuccessful) error("HTTP ${resp.code}: $text")
                    text
                }
            }
        }

    suspend fun uploadBadge(
        hostOrIp: String,
        id: String,
        name: String,
        hexCol: String,
        rgb565Bytes: ByteArray?
    ): Result<String> = withContext(Dispatchers.IO) {
        runCatching {
            val url = "${baseUrl(hostOrIp)}/api/badge".toHttpUrl().newBuilder()
                .addQueryParameter("id", id)
                .addQueryParameter("name", name)
                .addQueryParameter("col", hexCol)
                .build()
            val bodyBytes = rgb565Bytes ?: ByteArray(0)
            val body = bodyBytes.toRequestBody("application/octet-stream".toMediaType())
            val req = Request.Builder().url(url).post(body).build()
            client.newCall(req).execute().use { resp ->
                val text = resp.body.string()
                if (!resp.isSuccessful) error("HTTP ${resp.code}: $text")
                text
            }
        }
    }

    suspend fun uploadGif(
        hostOrIp: String,
        filename: String,
        gifBytes: ByteArray,
        pack: Boolean = false
    ): Result<String> = withContext(Dispatchers.IO) {
        runCatching {
            val cleanName = if (filename.endsWith(".gif", ignoreCase = true)) filename else "$filename.gif"
            val url = "${baseUrl(hostOrIp)}/api/upload".toHttpUrl().newBuilder().apply {
                if (pack) addQueryParameter("pack", "1")
            }.build()
            val mp = MultipartBody.Builder()
                .setType(MultipartBody.FORM)
                .addFormDataPart(
                    "file",
                    cleanName,
                    gifBytes.toRequestBody("image/gif".toMediaType())
                )
                .build()
            val req = Request.Builder().url(url).post(mp).build()
            client.newCall(req).execute().use { resp ->
                val text = resp.body.string()
                if (!resp.isSuccessful) error("HTTP ${resp.code}: $text")
                text
            }
        }
    }

    private var udpCastSocket: DatagramSocket? = null
    private var cachedUdpHost: String = ""
    private var cachedUdpAddr: InetAddress? = null

    fun sendUdpCastFrame(hostOrIp: String, rgb565Bytes8192: ByteArray, frameId: Int): Boolean {
        if (rgb565Bytes8192.size < 8192) return false
        return try {
            val host = cleanHost(hostOrIp)
            val addr = if (host == cachedUdpHost && cachedUdpAddr != null) {
                cachedUdpAddr!!
            } else {
                InetAddress.getByName(host).also {
                    cachedUdpHost = host
                    cachedUdpAddr = it
                }
            }
            val sock = udpCastSocket ?: DatagramSocket().also { udpCastSocket = it }
            val pktBuf = ByteArray(1028)
            pktBuf[0] = 'D'.code.toByte()
            pktBuf[1] = 'F'.code.toByte()
            pktBuf[2] = (frameId and 0xFF).toByte()
            for (strip in 0 until 8) {
                pktBuf[3] = strip.toByte()
                System.arraycopy(rgb565Bytes8192, strip * 1024, pktBuf, 4, 1024)
                sock.send(DatagramPacket(pktBuf, 1028, addr, 4211))
                if (strip == 3) Thread.sleep(1)
            }
            true
        } catch (_: Exception) {
            false
        }
    }

    suspend fun searchCities(query: String): Result<List<CityMatch>> = withContext(Dispatchers.IO) {
        runCatching {
            val q = query.trim()
            if (q.isBlank()) return@runCatching emptyList()
            val url = "https://geocoding-api.open-meteo.com/v1/search".toHttpUrl().newBuilder()
                .addQueryParameter("name", q)
                .addQueryParameter("count", "6")
                .addQueryParameter("language", "en")
                .addQueryParameter("format", "json")
                .build()
            val req = Request.Builder().url(url).get().build()
            client.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                val root = JSONObject(resp.body.string())
                val arr = root.optJSONArray("results") ?: return@runCatching emptyList()
                buildList {
                    for (i in 0 until arr.length()) {
                        val o = arr.getJSONObject(i)
                        val nm = o.optString("name")
                        val admin = o.optString("admin1")
                        val cc = o.optString("country_code")
                        val label = buildString {
                            append(nm)
                            if (admin.isNotBlank()) append(", ").append(admin)
                            if (cc.isNotBlank()) append(" (").append(cc).append(")")
                        }
                        add(
                            CityMatch(
                                label = label,
                                lat = String.format(java.util.Locale.US, "%.4f", o.optDouble("latitude")),
                                lon = String.format(java.util.Locale.US, "%.4f", o.optDouble("longitude"))
                            )
                        )
                    }
                }
            }
        }
    }

    suspend fun pushStillFrame64(
        hostOrIp: String,
        rgb565Bytes8192: ByteArray,
        ticker: String? = null
    ): Result<String> =
        withContext(Dispatchers.IO) {
            runCatching {
                val host = cleanHost(hostOrIp)
                val startReq = Request.Builder()
                    .url("http://$host/api/caststart")
                    .post(ByteArray(0).toRequestBody())
                    .build()
                client.newCall(startReq).execute().use { resp ->
                    if (!resp.isSuccessful) error("caststart HTTP ${resp.code}")
                }
                postCastFrameOnly(host, rgb565Bytes8192).getOrThrow().also {
                    if (!ticker.isNullOrBlank()) {
                        postForm(host, "media", mapOf("t" to ticker))
                    }
                }
            }
        }

    suspend fun postCastFrameOnly(
        hostOrIp: String,
        rgb565Bytes8192: ByteArray,
        ticker: String? = null
    ): Result<String> =
        withContext(Dispatchers.IO) {
            runCatching {
                val host = cleanHost(hostOrIp)
                val b = "https://$host/api/cast".toHttpUrl().newBuilder().apply {
                    if (!ticker.isNullOrBlank()) addQueryParameter("t", ticker)
                }.build()
                val castReq = Request.Builder()
                    .url(b)
                    .post(rgb565Bytes8192.toRequestBody("application/octet-stream".toMediaType()))
                    .build()
                localHttpsClient.newCall(castReq).execute().use { resp ->
                    val text = resp.body.string()
                    if (!resp.isSuccessful) error("HTTPS cast ${resp.code}: $text")
                    text
                }
            }
        }

    suspend fun postForm(
        hostOrIp: String,
        endpoint: String,
        params: Map<String, String> = emptyMap()
    ): Result<String> = withContext(Dispatchers.IO) {
        runCatching {
            val form = FormBody.Builder().apply {
                params.forEach { (k, v) -> add(k, v) }
            }.build()
            val req = Request.Builder()
                .url("${baseUrl(hostOrIp)}/api/$endpoint")
                .post(form)
                .build()
            client.newCall(req).execute().use { resp ->
                val text = resp.body.string()
                if (!resp.isSuccessful) error("HTTP ${resp.code}: $text")
                text
            }
        }
    }
}
