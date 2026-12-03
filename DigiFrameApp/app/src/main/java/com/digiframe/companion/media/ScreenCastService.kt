package com.digiframe.companion.media

import android.app.Activity
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.content.Context
import android.content.Intent
import android.content.pm.ServiceInfo
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.PixelFormat
import android.graphics.Rect
import android.hardware.display.DisplayManager
import android.hardware.display.VirtualDisplay
import android.media.ImageReader
import android.media.projection.MediaProjection
import android.media.projection.MediaProjectionManager
import android.os.Build
import android.os.Handler
import android.os.HandlerThread
import android.os.IBinder
import androidx.core.app.NotificationCompat
import com.digiframe.companion.DigiFrameApp
import com.digiframe.companion.MainActivity
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import java.nio.ByteBuffer
import java.nio.ByteOrder
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt

class ScreenCastService : Service() {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.IO)
    private var projection: MediaProjection? = null
    private var virtualDisplay: VirtualDisplay? = null
    private var imageReader: ImageReader? = null
    private var handlerThread: HandlerThread? = null

    @Volatile
    private var sending = false
    private var lastFrameAt = 0L
    private var fpsCount = 0
    private var frameSeq = 0
    private var fpsWindowAt = System.currentTimeMillis()

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onCreate() {
        super.onCreate()
        ensureChannel()
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        if (intent?.action == ACTION_STOP) {
            stopCast()
            return START_NOT_STICKY
        }

        val resultCode = intent?.getIntExtra(EXTRA_CODE, Activity.RESULT_CANCELED) ?: Activity.RESULT_CANCELED
        val data = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            intent?.getParcelableExtra(EXTRA_DATA, Intent::class.java)
        } else {
            @Suppress("DEPRECATION")
            intent?.getParcelableExtra(EXTRA_DATA)
        }
        if (resultCode != Activity.RESULT_OK || data == null) {
            stopSelf()
            return START_NOT_STICKY
        }

        val stopIntent = Intent(this, ScreenCastService::class.java).apply { action = ACTION_STOP }
        val stopPi = PendingIntent.getService(
            this, 1, stopIntent,
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        )
        val openPi = PendingIntent.getActivity(
            this, 0, Intent(this, MainActivity::class.java),
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        )
        val notif = NotificationCompat.Builder(this, CHANNEL_ID)
            .setSmallIcon(android.R.drawable.ic_menu_camera)
            .setContentTitle("DigiFrame Screen Cast")
            .setContentText("Streaming phone screen 64×64 to DigiFrame")
            .setOngoing(true)
            .setContentIntent(openPi)
            .addAction(0, "Stop", stopPi)
            .build()

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            startForeground(NOTIF_ID, notif, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PROJECTION)
        } else {
            startForeground(NOTIF_ID, notif)
        }

        startCapture(resultCode, data)
        return START_NOT_STICKY
    }

    private fun startCapture(resultCode: Int, data: Intent) {
        val mpm = getSystemService(Context.MEDIA_PROJECTION_SERVICE) as MediaProjectionManager
        val mp = mpm.getMediaProjection(resultCode, data) ?: run {
            stopSelf(); return
        }
        projection = mp
        mp.registerCallback(object : MediaProjection.Callback() {
            override fun onStop() {
                stopCast()
            }
        }, null)

        val dm = resources.displayMetrics
        val aspect = dm.widthPixels.toFloat() / max(1, dm.heightPixels)
        val capH = 192
        val capW = (capH * aspect).roundToInt().coerceIn(64, 320)

        val thread = HandlerThread("df_screencast").apply { start() }
        handlerThread = thread
        val handler = Handler(thread.looper)

        val reader = ImageReader.newInstance(capW, capH, PixelFormat.RGBA_8888, 2)
        imageReader = reader

        val app = application as DigiFrameApp
        val ip = app.prefs.wifiIp.value.trim()
        scope.launch {
            app.wifi.postForm(ip, "caststart")
        }

        val out64 = Bitmap.createBitmap(64, 64, Bitmap.Config.ARGB_8888)
        val outCanvas = Canvas(out64)
        val paint = Paint(Paint.FILTER_BITMAP_FLAG)
        val rgbBuf = ByteBuffer.allocate(64 * 64 * 2).order(ByteOrder.LITTLE_ENDIAN)

        reader.setOnImageAvailableListener({ r ->
            val img = try { r.acquireLatestImage() } catch (_: Exception) { null } ?: return@setOnImageAvailableListener
            try {
                val now = System.currentTimeMillis()
                if (sending || now - lastFrameAt < 32L) return@setOnImageAvailableListener
                val plane = img.planes.firstOrNull() ?: return@setOnImageAvailableListener
                val rowBytes = plane.rowStride
                val pixelStride = plane.pixelStride
                val rowPx = rowBytes / pixelStride
                val bmp = Bitmap.createBitmap(rowPx, img.height, Bitmap.Config.ARGB_8888)
                plane.buffer.rewind()
                bmp.copyPixelsFromBuffer(plane.buffer)

                outCanvas.drawColor(Color.BLACK)
                val srcRect = Rect(0, 0, capW, capH)
                val fitMode = _fitMode.value
                when (fitMode) {
                    "stretch" -> outCanvas.drawBitmap(bmp, srcRect, Rect(0, 0, 64, 64), paint)
                    "crop" -> {
                        val sc = max(64f / capW, 64f / capH)
                        val dw = (capW * sc).roundToInt()
                        val dh = (capH * sc).roundToInt()
                        val ox = (64 - dw) / 2
                        val oy = (64 - dh) / 2
                        outCanvas.drawBitmap(bmp, srcRect, Rect(ox, oy, ox + dw, oy + dh), paint)
                    }
                    else -> {
                        val sc = min(64f / capW, 64f / capH)
                        val dw = (capW * sc).roundToInt()
                        val dh = (capH * sc).roundToInt()
                        val ox = (64 - dw) / 2
                        val oy = (64 - dh) / 2
                        outCanvas.drawBitmap(bmp, srcRect, Rect(ox, oy, ox + dw, oy + dh), paint)
                    }
                }
                bmp.recycle()

                rgbBuf.clear()
                for (y in 0 until 64) {
                    for (x in 0 until 64) {
                        val px = out64.getPixel(x, y)
                        val c565 = ((Color.red(px) and 0xF8) shl 8) or
                            ((Color.green(px) and 0xFC) shl 3) or
                            (Color.blue(px) ushr 3)
                        rgbBuf.putShort(c565.toShort())
                    }
                }
                val bytes = rgbBuf.array().copyOf()
                sending = true
                lastFrameAt = now
                val fid = frameSeq++
                scope.launch {
                    val host = app.prefs.wifiIp.value.trim()
                    if (host.isNotBlank()) {
                        val ok = app.wifi.sendUdpCastFrame(host, bytes, fid)
                        if (ok) {
                            fpsCount++
                            val t = System.currentTimeMillis()
                            if (t - fpsWindowAt >= 1000L) {
                                _fps.value = ((fpsCount * 1000f) / (t - fpsWindowAt)).roundToInt()
                                fpsCount = 0
                                fpsWindowAt = t
                            }
                        }
                    }
                    sending = false
                }
            } finally {
                img.close()
            }
        }, handler)

        virtualDisplay = mp.createVirtualDisplay(
            "DigiFrameCast",
            capW, capH, dm.densityDpi,
            DisplayManager.VIRTUAL_DISPLAY_FLAG_AUTO_MIRROR,
            reader.surface, null, handler
        )
        _active.value = true
        _fps.value = 0
    }

    private fun stopCast() {
        _active.value = false
        _fps.value = 0
        try { virtualDisplay?.release() } catch (_: Exception) {}
        virtualDisplay = null
        try { imageReader?.close() } catch (_: Exception) {}
        imageReader = null
        try { projection?.stop() } catch (_: Exception) {}
        projection = null
        try { handlerThread?.quitSafely() } catch (_: Exception) {}
        handlerThread = null
        val app = application as DigiFrameApp
        val ip = app.prefs.wifiIp.value.trim()
        if (ip.isNotBlank()) {
            scope.launch { app.wifi.postForm(ip, "stop") }
        }
        stopSelf()
    }

    override fun onDestroy() {
        _active.value = false
        try { virtualDisplay?.release() } catch (_: Exception) {}
        try { imageReader?.close() } catch (_: Exception) {}
        try { projection?.stop() } catch (_: Exception) {}
        try { handlerThread?.quitSafely() } catch (_: Exception) {}
        scope.cancel()
        super.onDestroy()
    }

    private fun ensureChannel() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val nm = getSystemService(NotificationManager::class.java)
            nm?.createNotificationChannel(
                NotificationChannel(CHANNEL_ID, "DigiFrame Screen Cast", NotificationManager.IMPORTANCE_LOW)
            )
        }
    }

    companion object {
        private const val CHANNEL_ID = "digiframe_screen_cast"
        private const val NOTIF_ID = 4102
        const val ACTION_STOP = "com.digiframe.companion.STOP_CAST"
        const val EXTRA_CODE = "result_code"
        const val EXTRA_DATA = "result_data"

        private val _active = MutableStateFlow(false)
        val active: StateFlow<Boolean> = _active.asStateFlow()

        private val _fps = MutableStateFlow(0)
        val fps: StateFlow<Int> = _fps.asStateFlow()

        private val _fitMode = MutableStateFlow("fit")
        val fitMode: StateFlow<String> = _fitMode.asStateFlow()

        fun setFitMode(mode: String) {
            _fitMode.value = mode
        }

        fun start(context: Context, resultCode: Int, data: Intent) {
            val i = Intent(context, ScreenCastService::class.java).apply {
                putExtra(EXTRA_CODE, resultCode)
                putExtra(EXTRA_DATA, data)
            }
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) context.startForegroundService(i)
            else context.startService(i)
        }

        fun stop(context: Context) {
            context.startService(Intent(context, ScreenCastService::class.java).apply { action = ACTION_STOP })
        }
    }
}
