package com.digiframe.tvcast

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

class TvCastService : Service() {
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
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val nm = getSystemService(NotificationManager::class.java)
            nm.createNotificationChannel(
                NotificationChannel(CHANNEL_ID, "DigiFrame TV Mirror", NotificationManager.IMPORTANCE_LOW)
            )
        }
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        if (intent?.action == ACTION_STOP) {
            stopCast()
            return START_NOT_STICKY
        }
        val code = intent?.getIntExtra(EXTRA_CODE, Activity.RESULT_CANCELED) ?: Activity.RESULT_CANCELED
        val data = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            intent?.getParcelableExtra(EXTRA_DATA, Intent::class.java)
        } else {
            @Suppress("DEPRECATION")
            intent?.getParcelableExtra(EXTRA_DATA)
        }
        if (code != Activity.RESULT_OK || data == null) {
            stopSelf()
            return START_NOT_STICKY
        }

        val stopPi = PendingIntent.getService(
            this, 1, Intent(this, TvCastService::class.java).apply { action = ACTION_STOP },
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        )
        val openPi = PendingIntent.getActivity(
            this, 0, Intent(this, TvMainActivity::class.java),
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        )
        val notif = NotificationCompat.Builder(this, CHANNEL_ID)
            .setSmallIcon(android.R.drawable.ic_media_play)
            .setContentTitle("DigiFrame TV Mirror")
            .setContentText("Mirroring TV screen 64×64 to DigiFrame (UDP)")
            .setOngoing(true)
            .setContentIntent(openPi)
            .addAction(0, "Stop", stopPi)
            .build()

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            startForeground(NOTIF_ID, notif, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PROJECTION)
        } else {
            startForeground(NOTIF_ID, notif)
        }
        startCapture(code, data)
        return START_NOT_STICKY
    }

    private fun startCapture(code: Int, data: Intent) {
        val mpm = getSystemService(Context.MEDIA_PROJECTION_SERVICE) as MediaProjectionManager
        val mp = mpm.getMediaProjection(code, data) ?: run { stopSelf(); return }
        projection = mp
        mp.registerCallback(object : MediaProjection.Callback() {
            override fun onStop() { stopCast() }
        }, null)

        val capW = 256
        val capH = 144
        val thread = HandlerThread("df_tv_cast").apply { start() }
        handlerThread = thread
        val handler = Handler(thread.looper)

        val reader = ImageReader.newInstance(capW, capH, PixelFormat.RGBA_8888, 2)
        imageReader = reader

        val targetHost = TvClient.savedHost(this)
        scope.launch { TvClient.postForm(targetHost, "caststart") }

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
                val rowPx = plane.rowStride / plane.pixelStride
                val bmp = Bitmap.createBitmap(rowPx, img.height, Bitmap.Config.ARGB_8888)
                plane.buffer.rewind()
                bmp.copyPixelsFromBuffer(plane.buffer)

                outCanvas.drawColor(Color.BLACK)
                val src = Rect(0, 0, capW, capH)
                when (_fitMode.value) {
                    "stretch" -> outCanvas.drawBitmap(bmp, src, Rect(0, 0, 64, 64), paint)
                    "fit" -> {
                        val sc = min(64f / capW, 64f / capH)
                        val dw = (capW * sc).roundToInt(); val dh = (capH * sc).roundToInt()
                        outCanvas.drawBitmap(bmp, src, Rect((64 - dw) / 2, (64 - dh) / 2, (64 + dw) / 2, (64 + dh) / 2), paint)
                    }
                    else -> {
                        val sc = max(64f / capW, 64f / capH)
                        val dw = (capW * sc).roundToInt(); val dh = (capH * sc).roundToInt()
                        outCanvas.drawBitmap(bmp, src, Rect((64 - dw) / 2, (64 - dh) / 2, (64 + dw) / 2, (64 + dh) / 2), paint)
                    }
                }
                bmp.recycle()

                rgbBuf.clear()
                for (y in 0 until 64) for (x in 0 until 64) {
                    val px = out64.getPixel(x, y)
                    val c565 = ((Color.red(px) and 0xF8) shl 8) or
                        ((Color.green(px) and 0xFC) shl 3) or
                        (Color.blue(px) ushr 3)
                    rgbBuf.putShort(c565.toShort())
                }
                val bytes = rgbBuf.array().copyOf()
                sending = true
                lastFrameAt = now
                val fid = frameSeq++
                val host = TvClient.savedHost(this@TvCastService)
                scope.launch {
                    val ok = TvClient.sendUdpFrame565(host, bytes, fid)
                    if (ok) {
                        fpsCount++
                        val t = System.currentTimeMillis()
                        if (t - fpsWindowAt >= 1000L) {
                            _fps.value = ((fpsCount * 1000f) / (t - fpsWindowAt)).roundToInt()
                            fpsCount = 0
                            fpsWindowAt = t
                        }
                    }
                    sending = false
                }
            } finally {
                img.close()
            }
        }, handler)

        virtualDisplay = mp.createVirtualDisplay(
            "DigiFrameTvMirror",
            capW, capH, resources.displayMetrics.densityDpi,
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
        val host = TvClient.savedHost(this)
        if (host.isNotBlank()) scope.launch { TvClient.postForm(host, "stop") }
        stopForeground(STOP_FOREGROUND_REMOVE)
        stopSelf()
    }

    override fun onDestroy() {
        scope.cancel()
        super.onDestroy()
    }

    companion object {
        private const val CHANNEL_ID = "digiframe_tv_cast"
        private const val NOTIF_ID = 4401
        private const val EXTRA_CODE = "code"
        private const val EXTRA_DATA = "data"
        const val ACTION_STOP = "com.digiframe.tvcast.STOP_CAST"

        private val _active = MutableStateFlow(false)
        val active: StateFlow<Boolean> = _active.asStateFlow()
        private val _fps = MutableStateFlow(0)
        val fps: StateFlow<Int> = _fps.asStateFlow()
        private val _fitMode = MutableStateFlow("crop")
        val fitMode: StateFlow<String> = _fitMode.asStateFlow()

        fun setFitMode(m: String) { _fitMode.value = m }
        fun start(ctx: Context, code: Int, data: Intent) {
            val i = Intent(ctx, TvCastService::class.java).putExtra(EXTRA_CODE, code).putExtra(EXTRA_DATA, data)
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) ctx.startForegroundService(i)
            else ctx.startService(i)
        }
        fun stop(ctx: Context) {
            ctx.startService(Intent(ctx, TvCastService::class.java).apply { action = ACTION_STOP })
        }
    }
}
