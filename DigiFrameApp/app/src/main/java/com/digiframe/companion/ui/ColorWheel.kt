package com.digiframe.companion.ui

import android.graphics.Color as AndroidColor
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.core.graphics.toColorInt
import kotlin.math.PI
import kotlin.math.atan2
import kotlin.math.cos
import kotlin.math.hypot
import kotlin.math.sin

private val QUICK_SWATCHES = listOf(
    "#ffffff", "#ffb3de", "#ff5078", "#ff9a3c",
    "#ffe000", "#3ce66e", "#00ffff", "#64dcff",
    "#7a88ff", "#c878ff", "#a8aaad", "#000000"
)

@Composable
internal fun ColorWheelPicker(
    hexColor: String,
    onColorChange: (String) -> Unit
) {
    val hsv = remember(hexColor) {
        val out = FloatArray(3)
        val c = runCatching { hexColor.toColorInt() }.getOrDefault(AndroidColor.WHITE)
        AndroidColor.colorToHSV(c, out)
        out
    }
    var hue by remember(hexColor) { mutableFloatStateOf(hsv[0]) }
    var sat by remember(hexColor) { mutableFloatStateOf(hsv[1]) }
    var valBri by remember(hexColor) { mutableFloatStateOf(hsv[2].coerceAtLeast(0.15f)) }

    fun emitColor(h: Float = hue, s: Float = sat, v: Float = valBri) {
        val argb = AndroidColor.HSVToColor(floatArrayOf(h, s, v))
        val r = AndroidColor.red(argb)
        val g = AndroidColor.green(argb)
        val b = AndroidColor.blue(argb)
        onColorChange("#%02x%02x%02x".format(r, g, b))
    }

    fun pickAt(pos: Offset, sizePx: Float) {
        val cx = sizePx / 2f
        val cy = sizePx / 2f
        val radius = sizePx / 2f
        val dx = pos.x - cx
        val dy = pos.y - cy
        val dist = hypot(dx, dy).coerceAtMost(radius)
        var angle = Math.toDegrees(atan2(dy.toDouble(), dx.toDouble())).toFloat()
        if (angle < 0f) angle += 360f
        hue = angle
        sat = (dist / radius).coerceIn(0f, 1f)
        emitColor(hue, sat, valBri)
    }

    val curColor = remember(hue, sat, valBri) {
        Color(AndroidColor.HSVToColor(floatArrayOf(hue, sat, valBri)))
    }

    Row(
        modifier = Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(14.dp)
    ) {
        val wheelColors = remember {
            listOf(
                Color.Red, Color.Yellow, Color.Green,
                Color.Cyan, Color.Blue, Color.Magenta, Color.Red
            )
        }
        Canvas(
            modifier = Modifier
                .size(144.dp)
                .clip(CircleShape)
                .pointerInput(Unit) {
                    detectTapGestures { pos -> pickAt(pos, size.width.toFloat()) }
                }
                .pointerInput(Unit) {
                    detectDragGestures { change, _ ->
                        change.consume()
                        pickAt(change.position, size.width.toFloat())
                    }
                }
        ) {
            val r = size.minDimension / 2f
            drawCircle(
                brush = Brush.sweepGradient(wheelColors),
                radius = r
            )
            drawCircle(
                brush = Brush.radialGradient(
                    colors = listOf(Color.White, Color.Transparent),
                    radius = r
                ),
                radius = r
            )
            val rad = hue * (PI / 180.0)
            val px = center.x + (cos(rad) * sat * r).toFloat()
            val py = center.y + (sin(rad) * sat * r).toFloat()
            drawCircle(color = Color.Black, radius = 7.dp.toPx(), center = Offset(px, py), style = Stroke(3.dp.toPx()))
            drawCircle(color = Color.White, radius = 6.dp.toPx(), center = Offset(px, py), style = Stroke(2.dp.toPx()))
        }

        Column(modifier = Modifier.weight(1f)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Box(
                    modifier = Modifier
                        .size(28.dp)
                        .clip(CircleShape)
                        .background(curColor)
                        .border(2.dp, Color.White, CircleShape)
                )
                Spacer(Modifier.width(8.dp))
                Text(hexColor.uppercase(), fontSize = 13.sp, color = TitlePink)
            }
            Spacer(Modifier.height(6.dp))
            Text("Brightness", fontSize = 11.sp, color = TextMuted)
            Slider(
                value = valBri,
                onValueChange = {
                    valBri = it
                    emitColor(hue, sat, it)
                },
                valueRange = 0.05f..1f,
                colors = SliderDefaults.colors(thumbColor = AccentPink, activeTrackColor = AccentPink)
            )
        }
    }

    Spacer(Modifier.height(6.dp))
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.spacedBy(6.dp)
    ) {
        QUICK_SWATCHES.take(8).forEach { sw ->
            Box(
                modifier = Modifier
                    .size(24.dp)
                    .clip(CircleShape)
                    .background(Color(sw.toColorInt()))
                    .border(
                        if (hexColor.equals(sw, ignoreCase = true)) 2.dp else 1.dp,
                        if (hexColor.equals(sw, ignoreCase = true)) Color.White else BorderDark,
                        CircleShape
                    )
                    .clickable { onColorChange(sw) }
            )
        }
    }
}
