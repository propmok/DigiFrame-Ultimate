package com.digiframe.companion.media

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.media.audiofx.Visualizer
import androidx.core.content.ContextCompat
import com.digiframe.companion.ble.BleManager
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlin.math.hypot
import kotlin.math.ln
import kotlin.math.roundToInt

class EqVisualizerManager(
    private val context: Context,
    private val ble: BleManager
) {
    private var visualizer: Visualizer? = null
    private var lastSentMs = 0L
    private val smoothBands = FloatArray(16)

    private val _running = MutableStateFlow(false)
    val running: StateFlow<Boolean> = _running.asStateFlow()

    private val _bands = MutableStateFlow(List(16) { 0 })
    val bands: StateFlow<List<Int>> = _bands.asStateFlow()

    private val _error = MutableStateFlow("")
    val error: StateFlow<String> = _error.asStateFlow()

    fun hasAudioPermission(): Boolean =
        ContextCompat.checkSelfPermission(
            context,
            Manifest.permission.RECORD_AUDIO
        ) == PackageManager.PERMISSION_GRANTED

    fun start(gain: Float = 1.6f): Boolean {
        stop()
        if (!hasAudioPermission()) {
            _error.value = "Microphone permission needed to capture system audio mix"
            return false
        }
        return try {
            val v = Visualizer(0)
            v.captureSize = Visualizer.getCaptureSizeRange()[1].coerceAtMost(512)
            v.setDataCaptureListener(
                object : Visualizer.OnDataCaptureListener {
                    override fun onWaveFormDataCapture(
                        vis: Visualizer?,
                        waveform: ByteArray?,
                        samplingRate: Int
                    ) {}

                    override fun onFftDataCapture(
                        vis: Visualizer?,
                        fft: ByteArray?,
                        samplingRate: Int
                    ) {
                        if (fft == null || fft.size < 34) return
                        val now = System.currentTimeMillis()
                        if (now - lastSentMs < 38L) return
                        lastSentMs = now
                        processFft(fft, gain)
                    }
                },
                (Visualizer.getMaxCaptureRate() / 2).coerceAtLeast(10000),
                false,
                true
            )
            v.enabled = true
            visualizer = v
            _error.value = ""
            _running.value = true
            true
        } catch (e: Exception) {
            _error.value = "Visualizer error: ${e.message}"
            _running.value = false
            false
        }
    }

    fun stop() {
        try {
            visualizer?.enabled = false
            visualizer?.release()
        } catch (_: Exception) {
        }
        visualizer = null
        _running.value = false
        _bands.value = List(16) { 0 }
    }

    private fun processFft(fft: ByteArray, gain: Float) {
        val bins = IntArray(16)
        val nFreqs = fft.size / 2
        // Group FFT bins exponentially across 16 visual bands
        for (band in 0 until 16) {
            val startIdx = (1 + (band * band * (nFreqs - 2)) / (16 * 16)).coerceIn(1, nFreqs - 1)
            val endIdx = (1 + ((band + 1) * (band + 1) * (nFreqs - 2)) / (16 * 16))
                .coerceIn(startIdx + 1, nFreqs)
            var peak = 0f
            for (k in startIdx until endIdx) {
                val re = fft[2 * k].toFloat()
                val im = if (2 * k + 1 < fft.size) fft[2 * k + 1].toFloat() else 0f
                val mag = hypot(re, im)
                if (mag > peak) peak = mag
            }
            val scaled = (ln(1.0 + peak.toDouble()).toFloat() * 11.5f * gain).coerceIn(0f, 64f)
            val smoothed = if (scaled >= smoothBands[band]) {
                scaled
            } else {
                (smoothBands[band] * 0.72f).coerceAtLeast(scaled)
            }
            smoothBands[band] = smoothed
            bins[band] = smoothed.roundToInt().coerceIn(0, 64)
        }
        _bands.value = bins.toList()
        ble.sendEqFrame(bins)
    }
}
