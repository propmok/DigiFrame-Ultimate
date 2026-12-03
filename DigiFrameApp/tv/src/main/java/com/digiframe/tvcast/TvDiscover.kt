package com.digiframe.tvcast

import android.content.Context
import androidx.core.content.edit
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.async
import kotlinx.coroutines.awaitAll
import kotlinx.coroutines.coroutineScope
import kotlinx.coroutines.withContext
import okhttp3.FormBody
import okhttp3.OkHttpClient
import okhttp3.Request
import org.json.JSONObject
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.Inet4Address
import java.net.InetAddress
import java.net.NetworkInterface
import java.util.concurrent.TimeUnit

data class TvFrameStatus(
    val online: Boolean = false,
    val ip: String = "",
    val devName: String = "DigiFrame",
    val modeName: String = "clock",
    val bright: Int = 100
)

object TvClient {
    private const val PREFS = "digiframe_tv_prefs"
    private const val KEY_HOST = "host"
    private val MODES = listOf(
        "setup", "clock", "message", "GIF", "celebration",
        "test", "wiring test", "cast", "card", "arcade", "ambient", "QR code"
    )

    private val http = OkHttpClient.Builder()
        .connectTimeout(2, TimeUnit.SECONDS)
        .readTimeout(3, TimeUnit.SECONDS)
        .writeTimeout(3, TimeUnit.SECONDS)
        .build()

    private val probeHttp = OkHttpClient.Builder()
        .connectTimeout(450, TimeUnit.MILLISECONDS)
        .readTimeout(600, TimeUnit.MILLISECONDS)
        .build()

    private var udpSock: DatagramSocket? = null
    private var cachedHost: String = ""
    private var cachedAddr: InetAddress? = null

    fun savedHost(ctx: Context): String =
        ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .getString(KEY_HOST, "digiframe.local") ?: "digiframe.local"

    fun saveHost(ctx: Context, host: String) {
        val clean = host.trim().removePrefix("http://").removePrefix("https://").trimEnd('/')
        if (clean.isNotBlank()) {
            ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit { putString(KEY_HOST, clean) }
        }
    }

    suspend fun getStatus(host: String): TvFrameStatus = withContext(Dispatchers.IO) {
        val clean = host.trim().removePrefix("http://").removePrefix("https://").trimEnd('/')
        if (clean.isBlank()) return@withContext TvFrameStatus()
        runCatching {
            val req = Request.Builder().url("http://$clean/api/config").get().build()
            http.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) error("HTTP ${resp.code}")
                val j = JSONObject(resp.body.string())
                val modeIdx = j.optInt("mode", 1)
                TvFrameStatus(
                    online = true,
                    ip = j.optString("ip", clean).ifBlank { clean },
                    devName = j.optString("devName", "DigiFrame"),
                    modeName = MODES.getOrElse(modeIdx) { "mode $modeIdx" },
                    bright = j.optInt("bright", 100)
                )
            }
        }.getOrElse { TvFrameStatus(online = false, ip = clean) }
    }

    suspend fun postForm(host: String, endpoint: String, params: Map<String, String> = emptyMap()): Boolean =
        withContext(Dispatchers.IO) {
            runCatching {
                val clean = host.trim().removePrefix("http://").removePrefix("https://").trimEnd('/')
                val form = FormBody.Builder().apply { params.forEach { (k, v) -> add(k, v) } }.build()
                val req = Request.Builder().url("http://$clean/api/$endpoint").post(form).build()
                http.newCall(req).execute().use { it.isSuccessful }
            }.getOrDefault(false)
        }

    fun sendUdpFrame565(host: String, frame8192: ByteArray, frameId: Int): Boolean {
        if (frame8192.size < 8192) return false
        return try {
            val clean = host.trim().removePrefix("http://").removePrefix("https://").trimEnd('/')
            val addr = if (clean == cachedHost && cachedAddr != null) {
                cachedAddr!!
            } else {
                InetAddress.getByName(clean).also {
                    cachedHost = clean
                    cachedAddr = it
                }
            }
            val sock = udpSock ?: DatagramSocket().also { udpSock = it }
            val pkt = ByteArray(1028)
            pkt[0] = 'D'.code.toByte()
            pkt[1] = 'F'.code.toByte()
            pkt[2] = (frameId and 0xFF).toByte()
            for (strip in 0 until 8) {
                pkt[3] = strip.toByte()
                System.arraycopy(frame8192, strip * 1024, pkt, 4, 1024)
                sock.send(DatagramPacket(pkt, 1028, addr, 4211))
                if (strip == 3) Thread.sleep(1)
            }
            true
        } catch (_: Exception) {
            false
        }
    }

    suspend fun discoverFrame(saved: String): String? = withContext(Dispatchers.IO) {
        for (candidate in listOf("digiframe.local", saved).distinct().filter { it.isNotBlank() }) {
            val st = getStatus(candidate)
            if (st.online) return@withContext st.ip.ifBlank { candidate }
        }
        val prefixes = localSubnetPrefixes()
        for (prefix in prefixes) {
            val found = coroutineScope {
                (1..254).map { hostByte ->
                    async {
                        val ip = "$prefix.$hostByte"
                        runCatching {
                            val req = Request.Builder().url("http://$ip/api/config").get().build()
                            probeHttp.newCall(req).execute().use { r ->
                                if (r.isSuccessful && r.body.string().contains("\"clkStyle\"")) ip else null
                            }
                        }.getOrNull()
                    }
                }.awaitAll().firstOrNull { it != null }
            }
            if (found != null) return@withContext found
        }
        null
    }

    private fun localSubnetPrefixes(): List<String> = buildList {
        runCatching {
            val ifaces = NetworkInterface.getNetworkInterfaces() ?: return@runCatching
            while (ifaces.hasMoreElements()) {
                val nif = ifaces.nextElement()
                if (!nif.isUp || nif.isLoopback) continue
                val addrs = nif.inetAddresses
                while (addrs.hasMoreElements()) {
                    val a = addrs.nextElement()
                    if (a is Inet4Address && !a.isLoopbackAddress && a.isSiteLocalAddress) {
                        val parts = a.hostAddress?.split(".") ?: continue
                        if (parts.size == 4) add("${parts[0]}.${parts[1]}.${parts[2]}")
                    }
                }
            }
        }
    }.distinct().take(2)
}
