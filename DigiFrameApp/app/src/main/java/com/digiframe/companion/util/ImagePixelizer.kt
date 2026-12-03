package com.digiframe.companion.util

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.ImageDecoder
import android.graphics.Movie
import android.graphics.Paint
import android.graphics.Rect
import android.net.Uri
import android.os.Build
import java.io.ByteArrayOutputStream
import java.nio.ByteBuffer
import java.nio.ByteOrder
import kotlin.math.min
import kotlin.math.roundToInt

data class PixelPreviewResult(
    val primaryBitmap: Bitmap,
    val mini8Bitmap: Bitmap?,
    val rgb565Bytes: ByteArray
)

object ImagePixelizer {

    fun decodeSourceBitmap(context: Context, uri: Uri): Bitmap? {
        return try {
            val raw = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
                val src = ImageDecoder.createSource(context.contentResolver, uri)
                ImageDecoder.decodeBitmap(src) { decoder, info, _ ->
                    decoder.allocator = ImageDecoder.ALLOCATOR_SOFTWARE
                    val maxDim = maxOf(info.size.width, info.size.height)
                    if (maxDim > 512) {
                        val scale = 512f / maxDim
                        decoder.setTargetSize(
                            (info.size.width * scale).roundToInt().coerceAtLeast(1),
                            (info.size.height * scale).roundToInt().coerceAtLeast(1)
                        )
                    }
                }
            } else {
                context.contentResolver.openInputStream(uri)?.use { stream ->
                    BitmapFactory.decodeStream(stream)
                }
            } ?: return null

            if (raw.config == Bitmap.Config.ARGB_8888) raw
            else raw.copy(Bitmap.Config.ARGB_8888, false)
        } catch (_: Exception) {
            null
        }
    }

    fun convertToPixelArt(
        source: Bitmap,
        dim: Int,
        cropCenter: Boolean,
        retro8Bit: Boolean,
        contrastBoost: Boolean
    ): PixelPreviewResult {
        val scaled = scaleToSquare(source, dim, cropCenter)
        val out = Bitmap.createBitmap(dim, dim, Bitmap.Config.ARGB_8888)
        val buf = ByteBuffer.allocate(dim * dim * 2).order(ByteOrder.LITTLE_ENDIAN)

        for (y in 0 until dim) {
            for (x in 0 until dim) {
                val px = scaled.getPixel(x, y)
                var r = Color.red(px)
                var g = Color.green(px)
                var b = Color.blue(px)

                if (contrastBoost) {
                    r = boostChannel(r)
                    g = boostChannel(g)
                    b = boostChannel(b)
                }

                if (retro8Bit) {
                    // 8-bit RGB332 palette quantization + clean black crush for LED background
                    if (r < 20 && g < 20 && b < 20) {
                        r = 0; g = 0; b = 0
                    } else {
                        r = ((r * 7 + 127) / 255) * 255 / 7
                        g = ((g * 7 + 127) / 255) * 255 / 7
                        b = ((b * 3 + 127) / 255) * 255 / 3
                    }
                }

                // Quantize preview to exact LED RGB565 so preview matches hardware
                val r5 = (r and 0xF8)
                val g6 = (g and 0xFC)
                val b5 = (b and 0xF8)
                val c565 = (r5 shl 8) or (g6 shl 3) or (b5 ushr 3)
                buf.putShort(c565.toShort())

                val dispR = r5 or (r5 ushr 5)
                val dispG = g6 or (g6 ushr 6)
                val dispB = b5 or (b5 ushr 5)
                out.setPixel(x, y, Color.argb(255, dispR, dispG, dispB))
            }
        }
        if (scaled !== source) scaled.recycle()

        val mini8 = if (dim == 24) subsample8x8(out) else null
        return PixelPreviewResult(out, mini8, buf.array())
    }

    fun bitmapToRgb565LeBytes(bmp: Bitmap): ByteArray {
        val w = bmp.width
        val h = bmp.height
        val buf = ByteBuffer.allocate(w * h * 2).order(ByteOrder.LITTLE_ENDIAN)
        for (y in 0 until h) {
            for (x in 0 until w) {
                val px = bmp.getPixel(x, y)
                val c565 = ((Color.red(px) and 0xF8) shl 8) or
                    ((Color.green(px) and 0xFC) shl 3) or
                    (Color.blue(px) ushr 3)
                buf.putShort(c565.toShort())
            }
        }
        return buf.array()
    }

    /** Matches firmware buildMiniBadge() in notif.h: sy = y*3+1, sx = x*3+1 */
    fun subsample8x8(bmp24: Bitmap): Bitmap {
        val mini = Bitmap.createBitmap(8, 8, Bitmap.Config.ARGB_8888)
        for (y in 0 until 8) {
            val sy = (y * 3 + 1).coerceAtMost(bmp24.height - 1)
            for (x in 0 until 8) {
                val sx = (x * 3 + 1).coerceAtMost(bmp24.width - 1)
                mini.setPixel(x, y, bmp24.getPixel(sx, sy))
            }
        }
        return mini
    }

    private fun scaleToSquare(src: Bitmap, dim: Int, cropCenter: Boolean): Bitmap {
        val out = Bitmap.createBitmap(dim, dim, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(out)
        canvas.drawColor(Color.BLACK)
        val paint = Paint(Paint.FILTER_BITMAP_FLAG)

        val sw = src.width
        val sh = src.height
        if (cropCenter) {
            val side = min(sw, sh)
            val left = (sw - side) / 2
            val top = (sh - side) / 2
            canvas.drawBitmap(
                src,
                Rect(left, top, left + side, top + side),
                Rect(0, 0, dim, dim),
                paint
            )
        } else {
            val scale = min(dim.toFloat() / sw, dim.toFloat() / sh)
            val dw = (sw * scale).roundToInt().coerceAtLeast(1)
            val dh = (sh * scale).roundToInt().coerceAtLeast(1)
            val ox = (dim - dw) / 2
            val oy = (dim - dh) / 2
            canvas.drawBitmap(src, null, Rect(ox, oy, ox + dw, oy + dh), paint)
        }
        return out
    }

    private fun boostChannel(v: Int): Int {
        val centered = (v - 128) * 1.18f + 128f
        return centered.roundToInt().coerceIn(0, 255)
    }

    private fun writeRgb332GifHeader(out: ByteArrayOutputStream, w: Int, h: Int, loopForever: Boolean) {
        out.write("GIF89a".toByteArray(Charsets.US_ASCII))
        writeShortLE(out, w)
        writeShortLE(out, h)
        out.write(0xF7) // Global Color Table = 1, Color Res = 7 (8-bit), Sort = 0, Size = 7 (256)
        out.write(0x00)
        out.write(0x00)
        for (idx in 0 until 256) {
            val r3 = (idx shr 5) and 0x07
            val g3 = (idx shr 2) and 0x07
            val b2 = idx and 0x03
            out.write((r3 * 255) / 7)
            out.write((g3 * 255) / 7)
            out.write((b2 * 255) / 3)
        }
        if (loopForever) {
            out.write(0x21); out.write(0xFF); out.write(0x0B)
            out.write("NETSCAPE2.0".toByteArray(Charsets.US_ASCII))
            out.write(0x03); out.write(0x01); writeShortLE(out, 0); out.write(0x00)
        }
    }

    private fun writeRgb332GifFrame(
        out: ByteArrayOutputStream,
        bmp: Bitmap,
        delayCs: Int?,
        contrastBoost: Boolean,
        pixelsBuf: IntArray
    ) {
        val w = bmp.width
        val h = bmp.height
        if (delayCs != null) {
            out.write(0x21); out.write(0xF9); out.write(0x04)
            out.write(0x04) // disposal = 1
            writeShortLE(out, delayCs)
            out.write(0x00); out.write(0x00)
        }
        out.write(0x2C)
        writeShortLE(out, 0); writeShortLE(out, 0)
        writeShortLE(out, w); writeShortLE(out, h)
        out.write(0x00)
        out.write(8)
        for (y in 0 until h) {
            for (x in 0 until w) {
                val px = bmp.getPixel(x, y)
                var r = Color.red(px)
                var g = Color.green(px)
                var b = Color.blue(px)
                if (contrastBoost) {
                    r = boostChannel(r); g = boostChannel(g); b = boostChannel(b)
                }
                val r3 = (r * 7 + 127) / 255
                val g3 = (g * 7 + 127) / 255
                val b2 = (b * 3 + 127) / 255
                pixelsBuf[y * w + x] = (r3 shl 5) or (g3 shl 2) or b2
            }
        }
        writeLzwUncompressedStream(out, pixelsBuf)
    }

    /**
     * Encodes an ARGB bitmap into a standard 8-bit 256-color RGB332 GIF89a image
     * compatible with AnimatedGIF on DigiFrame (/api/upload).
     */
    fun encodeRgb332Gif89a(bmp: Bitmap): ByteArray {
        val out = ByteArrayOutputStream(bmp.width * bmp.height + 1024)
        writeRgb332GifHeader(out, bmp.width, bmp.height, loopForever = false)
        writeRgb332GifFrame(out, bmp, delayCs = null, contrastBoost = false, pixelsBuf = IntArray(bmp.width * bmp.height))
        out.write(0x3B) // GIF Trailer
        return out.toByteArray()
    }

    /**
     * Encodes 1..16 custom frames into an infinitely looping RGB332 GIF89a animation.
     */
    fun encodeBitmapsAsGif89a(frames: List<Bitmap>, delayMs: Int = 200): ByteArray {
        if (frames.size <= 1) return encodeRgb332Gif89a(frames.first())
        val w = frames.first().width
        val h = frames.first().height
        val delayCs = (delayMs / 10).coerceIn(4, 200)
        val out = ByteArrayOutputStream(frames.size * w * h + 1024)
        writeRgb332GifHeader(out, w, h, loopForever = true)
        val pixels = IntArray(w * h)
        for (bmp in frames) {
            writeRgb332GifFrame(out, bmp, delayCs = delayCs, contrastBoost = false, pixelsBuf = pixels)
        }
        out.write(0x3B)
        return out.toByteArray()
    }

    /**
     * Converts any animated GIF URI into a compact 64x64 8-bit looping GIF89a (<= 36 frames).
     * Returns null if the URI is not an animated multi-frame GIF.
     */
    fun convertAnimatedGifTo64(
        context: Context,
        uri: Uri,
        cropCenter: Boolean = true,
        contrastBoost: Boolean = true
    ): Pair<ByteArray, Int>? {
        val rawBytes = try {
            context.contentResolver.openInputStream(uri)?.use { it.readBytes() }
        } catch (_: Exception) {
            null
        } ?: return null

        @Suppress("DEPRECATION")
        val movie = Movie.decodeByteArray(rawBytes, 0, rawBytes.size) ?: return null
        val totalMs = movie.duration()
        if (totalMs <= 0 || movie.width() <= 0 || movie.height() <= 0) return null

        val maxFrames = 36
        val stepMs = maxOf(80, (totalMs + maxFrames - 1) / maxFrames)
        val frameCount = ((totalMs + stepMs - 1) / stepMs).coerceIn(1, maxFrames)
        val delayCs = (stepMs / 10).coerceIn(4, 100)

        val mw = movie.width()
        val mh = movie.height()
        val movieBmp = Bitmap.createBitmap(mw, mh, Bitmap.Config.ARGB_8888)
        val movieCanvas = Canvas(movieBmp)

        val out = ByteArrayOutputStream(frameCount * 4200 + 1024)
        writeRgb332GifHeader(out, 64, 64, loopForever = true)

        val pixels = IntArray(64 * 64)
        for (f in 0 until frameCount) {
            movieBmp.eraseColor(Color.BLACK)
            movie.setTime((f * stepMs).coerceAtMost(totalMs - 1))
            movie.draw(movieCanvas, 0f, 0f)
            val frame64 = scaleToSquare(movieBmp, 64, cropCenter)
            writeRgb332GifFrame(out, frame64, delayCs = delayCs, contrastBoost = contrastBoost, pixelsBuf = pixels)
            frame64.recycle()
        }
        movieBmp.recycle()
        out.write(0x3B)
        return out.toByteArray() to frameCount
    }

    private fun writeShortLE(out: ByteArrayOutputStream, v: Int) {
        out.write(v and 0xFF)
        out.write((v shr 8) and 0xFF)
    }

    private fun writeLzwUncompressedStream(out: ByteArrayOutputStream, pixels: IntArray) {
        val clearCode = 256
        val eoiCode = 257
        val subBlock = ByteArray(255)
        var subLen = 0
        var bitBuf = 0
        var bitCount = 0

        fun flushBits(forceByte: Boolean) {
            while (bitCount >= 8 || (forceByte && bitCount > 0)) {
                subBlock[subLen++] = (bitBuf and 0xFF).toByte()
                bitBuf = bitBuf ushr 8
                bitCount -= 8
                if (bitCount < 0) bitCount = 0
                if (subLen == 255) {
                    out.write(255)
                    out.write(subBlock, 0, 255)
                    subLen = 0
                }
            }
        }

        fun emit9(code: Int) {
            bitBuf = bitBuf or ((code and 0x1FF) shl bitCount)
            bitCount += 9
            flushBits(false)
        }

        emit9(clearCode)
        var sinceClear = 0
        for (p in pixels) {
            emit9(p and 0xFF)
            sinceClear++
            // Reset table before 9-bit code space fills (max 250 codes after 258)
            if (sinceClear >= 240) {
                emit9(clearCode)
                sinceClear = 0
            }
        }
        emit9(eoiCode)
        flushBits(true)
        if (subLen > 0) {
            out.write(subLen)
            out.write(subBlock, 0, subLen)
        }
        out.write(0x00) // Block Terminator
    }
}
