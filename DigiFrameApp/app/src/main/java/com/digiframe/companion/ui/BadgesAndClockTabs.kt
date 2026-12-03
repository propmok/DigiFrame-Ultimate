package com.digiframe.companion.ui

import android.graphics.Bitmap
import android.graphics.Color as AndroidColor
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Button
import androidx.compose.material3.FilterChip
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.core.graphics.toColorInt
import com.digiframe.companion.MainUiState
import com.digiframe.companion.MainViewModel
import com.digiframe.companion.util.ImagePixelizer
import kotlinx.coroutines.delay

@OptIn(ExperimentalLayoutApi::class)
@Composable
internal fun BadgesTab(state: MainUiState, vm: MainViewModel) {
    val px = state.pixel
    val imagePicker = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.GetContent()
    ) { uri -> if (uri != null) vm.onPickBadgeImage(uri) }

    var brushHex by remember { mutableStateOf("#ff5078") }
    var mirrorX by remember { mutableStateOf(false) }
    var eraser by remember { mutableStateOf(false) }
    var showPaintGrid by remember { mutableStateOf(false) }
    var doodleMode by remember { mutableStateOf(false) }
    var brush2x2 by remember { mutableStateOf(true) }
    var doodleGifName by remember { mutableStateOf("doodle") }

    SectionCard("Studio Mode") {
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            FilterChip(selected = !doodleMode, onClick = { doodleMode = false }, label = { Text("24×24 Badges") })
            FilterChip(selected = doodleMode, onClick = { doodleMode = true }, label = { Text("64×64 Pixel Doodle") })
        }
    }

    if (doodleMode) {
        val frames = px.doodleFrames.ifEmpty { listOfNotNull(px.doodle64Bitmap) }
        val activeIdx = px.doodleFrameIdx.coerceIn(0, (frames.size - 1).coerceAtLeast(0))
        var previewPlaying by remember { mutableStateOf(false) }
        var previewIdx by remember { mutableIntStateOf(0) }

        LaunchedEffect(previewPlaying, frames.size, px.doodleDelayMs) {
            if (previewPlaying && frames.size > 1) {
                while (true) {
                    previewIdx = (previewIdx + 1) % frames.size
                    delay(px.doodleDelayMs.toLong())
                }
            }
        }

        SectionCard("64×64 Multi-Frame Pixel Doodle Pad") {
            Text(
                "Draw 1 frame to push live, or add up to 16 frames to export an animated GIF directly to DigiFrame.",
                fontSize = 12.sp,
                color = TextMuted
            )
            Spacer(Modifier.height(6.dp))
            FlowRow(
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                verticalArrangement = Arrangement.spacedBy(6.dp)
            ) {
                FilterChip(selected = !eraser, onClick = { eraser = false }, label = { Text("Draw") })
                FilterChip(selected = eraser, onClick = { eraser = true }, label = { Text("Eraser") })
                FilterChip(selected = brush2x2, onClick = { brush2x2 = !brush2x2 }, label = { Text(if (brush2x2) "2×2 Pen" else "1×1 Fine") })
                FilterChip(selected = px.doodleOnionSkin, onClick = { vm.toggleDoodleOnionSkin() }, label = { Text("Onion Skin") })
                OutlinedButton(onClick = { vm.clearDoodle() }) { Text("Clear Frame") }
            }
            if (!eraser) {
                Spacer(Modifier.height(6.dp))
                ColorWheelPicker(hexColor = brushHex, onColorChange = { brushHex = it })
            }
            Spacer(Modifier.height(8.dp))
            val displayIdx = if (previewPlaying && frames.isNotEmpty()) previewIdx.coerceIn(0, frames.lastIndex) else activeIdx
            val curDoodle = frames.getOrNull(displayIdx) ?: px.doodle64Bitmap
            val onionBmp = if (!previewPlaying && px.doodleOnionSkin && activeIdx > 0) frames.getOrNull(activeIdx - 1) else null
            val paintArgb = if (eraser) AndroidColor.BLACK else runCatching { brushHex.toColorInt() }.getOrDefault(AndroidColor.WHITE)
            fun drawAt(pos: Offset, sizePx: Float) {
                if (previewPlaying) return
                val gx = ((pos.x / sizePx) * 64f).toInt().coerceIn(0, 63)
                val gy = ((pos.y / sizePx) * 64f).toInt().coerceIn(0, 63)
                vm.paintDoodlePixel(gx, gy, paintArgb, brush2x2)
            }
            Box(modifier = Modifier.fillMaxWidth(), contentAlignment = Alignment.Center) {
                Canvas(
                    modifier = Modifier
                        .size(264.dp)
                        .clip(RoundedCornerShape(8.dp))
                        .background(Color.Black)
                        .border(1.dp, BorderDark, RoundedCornerShape(8.dp))
                        .pointerInput(paintArgb, brush2x2, curDoodle, previewPlaying, activeIdx) {
                            detectTapGestures { pos -> drawAt(pos, size.width.toFloat()) }
                        }
                        .pointerInput(paintArgb, brush2x2, curDoodle, previewPlaying, activeIdx) {
                            detectDragGestures { change, _ ->
                                change.consume()
                                drawAt(change.position, size.width.toFloat())
                            }
                        }
                ) {
                    val cell = size.width / 64f
                    if (onionBmp != null) {
                        for (y in 0 until 64) for (x in 0 until 64) {
                            val oc = onionBmp.getPixel(x, y)
                            if (oc != AndroidColor.BLACK) {
                                drawRect(Color(oc).copy(alpha = 0.22f), Offset(x * cell, y * cell), Size(cell + 0.5f, cell + 0.5f))
                            }
                        }
                    }
                    if (curDoodle != null) {
                        for (y in 0 until 64) for (x in 0 until 64) {
                            val c = curDoodle.getPixel(x, y)
                            if (c != AndroidColor.BLACK) {
                                drawRect(Color(c), Offset(x * cell, y * cell), Size(cell + 0.5f, cell + 0.5f))
                            }
                        }
                    }
                }
            }
            Spacer(Modifier.height(8.dp))
            Text("Animation Frames (${frames.size.coerceAtLeast(1)}/16)", fontSize = 12.sp, fontWeight = FontWeight.Medium)
            Row(
                modifier = Modifier.fillMaxWidth().horizontalScroll(rememberScrollState()),
                horizontalArrangement = Arrangement.spacedBy(6.dp)
            ) {
                val count = frames.size.coerceAtLeast(1)
                for (i in 0 until count) {
                    FilterChip(
                        selected = displayIdx == i,
                        onClick = {
                            previewPlaying = false
                            vm.selectDoodleFrame(i)
                        },
                        label = { Text("F${i + 1}") }
                    )
                }
            }
            FlowRow(
                horizontalArrangement = Arrangement.spacedBy(6.dp),
                verticalArrangement = Arrangement.spacedBy(6.dp)
            ) {
                OutlinedButton(onClick = { previewPlaying = false; vm.addDoodleFrame(false) }, enabled = frames.size < 16) { Text("+ Blank") }
                OutlinedButton(onClick = { previewPlaying = false; vm.addDoodleFrame(true) }, enabled = frames.size < 16) { Text("Dup Frame") }
                OutlinedButton(onClick = { previewPlaying = false; vm.deleteDoodleFrame() }) { Text("Del Frame") }
                if (frames.size > 1) {
                    FilterChip(
                        selected = previewPlaying,
                        onClick = { previewPlaying = !previewPlaying },
                        label = { Text(if (previewPlaying) "⏹ Stop" else "▶ Preview") }
                    )
                }
            }
            if (frames.size > 1) {
                Spacer(Modifier.height(4.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp), verticalAlignment = Alignment.CenterVertically) {
                    Text("Speed:", fontSize = 12.sp, color = TextMuted)
                    listOf(400 to "2.5 FPS", 200 to "5 FPS", 100 to "10 FPS").forEach { (ms, lbl) ->
                        FilterChip(selected = px.doodleDelayMs == ms, onClick = { vm.setDoodleDelayMs(ms) }, label = { Text(lbl) })
                    }
                }
            }
            Spacer(Modifier.height(8.dp))
            Button(onClick = { vm.sendDoodleLive() }, enabled = !px.busy, modifier = Modifier.fillMaxWidth()) {
                Text("Show Frame ${activeIdx + 1} Live on DigiFrame")
            }
            Spacer(Modifier.height(6.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                OutlinedTextField(value = doodleGifName, onValueChange = { doodleGifName = it }, label = { Text("GIF name") }, singleLine = true, modifier = Modifier.weight(1f))
                OutlinedButton(onClick = { vm.saveDoodleAsGif(doodleGifName) }, enabled = !px.busy) {
                    Text(if (frames.size > 1) "Export & Play" else "Save GIF")
                }
            }
        }
        return
    }

    SectionCard("Badge Creator (24×24 Photo or Pixel Paint)") {
        FlowRow(
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalArrangement = Arrangement.spacedBy(6.dp)
        ) {
            Button(onClick = { imagePicker.launch("image/*") }) { Text("Pick Photo") }
            OutlinedButton(onClick = { showPaintGrid = !showPaintGrid }) {
                Text(if (showPaintGrid) "Hide Pixel Editor" else "Draw Pixels")
            }
            OutlinedButton(onClick = { vm.applyBadgeTemplate("heart") }) { Text("Heart") }
            OutlinedButton(onClick = { vm.applyBadgeTemplate("star") }) { Text("Star") }
            OutlinedButton(onClick = { vm.applyBadgeTemplate("smile") }) { Text("Smiley") }
            OutlinedButton(onClick = { vm.applyBadgeTemplate("bolt") }) { Text("Bolt") }
            OutlinedButton(onClick = { vm.applyBadgeTemplate("twitch") }) { Text("Twitch") }
            OutlinedButton(onClick = { vm.applyBadgeTemplate("clear") }) { Text("Blank") }
        }

        if (px.sourceBitmap != null) {
            Spacer(Modifier.height(6.dp))
            FlowRow(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                FilterChip(selected = px.retro8Bit, onClick = { vm.updatePixelOptions(targetDim = 24, retro8Bit = !px.retro8Bit) }, label = { Text("8-bit") })
                FilterChip(selected = px.cropCenter, onClick = { vm.updatePixelOptions(targetDim = 24, cropCenter = !px.cropCenter) }, label = { Text(if (px.cropCenter) "Crop" else "Fit") })
                FilterChip(selected = px.contrastBoost, onClick = { vm.updatePixelOptions(targetDim = 24, contrastBoost = !px.contrastBoost) }, label = { Text("Contrast") })
            }
        }

        val badge24 = px.badge24Bitmap ?: px.previewBitmap?.takeIf { it.width == 24 }
        val mini8 = px.badge8Bitmap ?: px.mini8Bitmap

        if (badge24 != null) {
            Spacer(Modifier.height(10.dp))
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Text("24×24 Card", fontSize = 11.sp, color = TextMuted)
                    Spacer(Modifier.height(4.dp))
                    Image(
                        bitmap = badge24.asImageBitmap(),
                        contentDescription = "24x24 Badge",
                        filterQuality = FilterQuality.None,
                        contentScale = ContentScale.FillBounds,
                        modifier = Modifier
                            .size(116.dp)
                            .clip(RoundedCornerShape(8.dp))
                            .border(2.dp, BorderDark, RoundedCornerShape(8.dp))
                    )
                }
                if (mini8 != null) {
                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                        Text("8×8 Bar Icon", fontSize = 11.sp, color = TextMuted)
                        Spacer(Modifier.height(4.dp))
                        Image(
                            bitmap = mini8.asImageBitmap(),
                            contentDescription = "8x8 Bar Icon",
                            filterQuality = FilterQuality.None,
                            contentScale = ContentScale.FillBounds,
                            modifier = Modifier
                                .size(64.dp)
                                .clip(RoundedCornerShape(6.dp))
                                .border(2.dp, BorderDark, RoundedCornerShape(6.dp))
                        )
                    }
                }
            }
        }

        if (showPaintGrid) {
            Spacer(Modifier.height(10.dp))
            Text("Tap or drag to paint 24×24 pixels", fontSize = 12.sp, color = TextMuted)
            Spacer(Modifier.height(6.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                FilterChip(selected = !eraser, onClick = { eraser = false }, label = { Text("Brush") })
                FilterChip(selected = eraser, onClick = { eraser = true }, label = { Text("Eraser") })
                FilterChip(selected = mirrorX, onClick = { mirrorX = !mirrorX }, label = { Text("Symmetry X") })
            }
            if (!eraser) {
                Spacer(Modifier.height(6.dp))
                ColorWheelPicker(hexColor = brushHex, onColorChange = { brushHex = it })
            }
            Spacer(Modifier.height(8.dp))
            val curBmp = badge24 ?: remember { Bitmap.createBitmap(24, 24, Bitmap.Config.ARGB_8888) }
            val paintArgb = if (eraser) AndroidColor.BLACK else runCatching { brushHex.toColorInt() }.getOrDefault(AndroidColor.WHITE)
            fun paintAt(pos: Offset, sizePx: Float) {
                val gx = ((pos.x / sizePx) * 24f).toInt().coerceIn(0, 23)
                val gy = ((pos.y / sizePx) * 24f).toInt().coerceIn(0, 23)
                vm.paintBadgePixel(curBmp, gx, gy, paintArgb, mirrorX)
            }
            Box(modifier = Modifier.fillMaxWidth(), contentAlignment = Alignment.Center) {
                Canvas(
                    modifier = Modifier
                        .size(264.dp)
                        .clip(RoundedCornerShape(8.dp))
                        .background(Color.Black)
                        .border(1.dp, BorderDark, RoundedCornerShape(8.dp))
                        .pointerInput(paintArgb, mirrorX, curBmp) {
                            detectTapGestures { pos -> paintAt(pos, size.width.toFloat()) }
                        }
                        .pointerInput(paintArgb, mirrorX, curBmp) {
                            detectDragGestures { change, _ ->
                                change.consume()
                                paintAt(change.position, size.width.toFloat())
                            }
                        }
                ) {
                    val cell = size.width / 24f
                    for (y in 0 until 24) {
                        for (x in 0 until 24) {
                            val c = curBmp.getPixel(x, y)
                            if (c != AndroidColor.BLACK) {
                                drawRect(
                                    color = Color(c),
                                    topLeft = Offset(x * cell, y * cell),
                                    size = Size(cell, cell)
                                )
                            }
                            drawRect(
                                color = Color(0x22FFFFFF),
                                topLeft = Offset(x * cell, y * cell),
                                size = Size(cell, cell),
                                style = Stroke(0.5f)
                            )
                        }
                    }
                }
            }
        }
    }

    SectionCard("Save & Link Badge") {
        var badgeId by remember { mutableStateOf("") }
        var badgeName by remember { mutableStateOf("") }
        var badgeCol by remember { mutableStateOf("#ff5078") }
        var autoVip by remember { mutableStateOf(true) }

        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = badgeId, onValueChange = { badgeId = it }, label = { Text("Badge ID (e.g. alex)") }, singleLine = true, modifier = Modifier.weight(0.42f))
            OutlinedTextField(value = badgeName, onValueChange = { badgeName = it }, label = { Text("Display / Contact") }, singleLine = true, modifier = Modifier.weight(0.58f))
        }
        Spacer(Modifier.height(8.dp))
        Text("Border / Accent Color", fontSize = 12.sp, color = TextMuted)
        Spacer(Modifier.height(4.dp))
        ColorWheelPicker(hexColor = badgeCol, onColorChange = { badgeCol = it })
        MirrorToggleRow("Auto-VIP phone alert banner", autoVip) { autoVip = it }
        Spacer(Modifier.height(6.dp))
        Button(
            onClick = { vm.uploadBadgeToFrame(badgeId, badgeName, badgeCol, autoVip) },
            enabled = !px.busy,
            modifier = Modifier.fillMaxWidth()
        ) { Text("Save Badge to DigiFrame") }
    }

    SectionCard("Saved Contact Badges (${state.syncedBadges.size})") {
        Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
            Text("Up to 12 badges stored in flash", fontSize = 11.sp, color = TextMuted)
            OutlinedButton(onClick = { vm.refreshBadges() }) { Text("Refresh") }
        }
        if (state.syncedBadges.isEmpty()) {
            Text("No badges loaded yet.", fontSize = 12.sp, color = TextMuted, modifier = Modifier.padding(top = 6.dp))
        } else {
            state.syncedBadges.forEach { b ->
                Spacer(Modifier.height(6.dp))
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .clip(RoundedCornerShape(8.dp))
                        .background(SurfaceSub)
                        .padding(horizontal = 10.dp, vertical = 8.dp),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.weight(1f)) {
                        Box(modifier = Modifier.size(12.dp).clip(CircleShape).background(runCatching { Color(b.hex.toColorInt()) }.getOrDefault(AccentPink)))
                        Spacer(Modifier.width(8.dp))
                        Text("${b.name} (${b.id})${if (b.hasImg) " · Photo" else ""}", fontSize = 12.sp)
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        OutlinedButton(onClick = { vm.sendTestNotif(b.id, b.name, "VIP badge test", false) }) { Text("Test") }
                        OutlinedButton(onClick = { vm.deleteBadge(b.id) }) { Text("Del") }
                    }
                }
            }
        }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
internal fun ClockTab(state: MainUiState, vm: MainViewModel) {
    val cfg = state.wifiConfig
    var style by remember(cfg?.clkStyle) { mutableIntStateOf(cfg?.clkStyle ?: 0) }
    var sec by remember(cfg?.showSec) { mutableStateOf(cfg?.showSec ?: true) }
    var part by remember(cfg?.showPart) { mutableStateOf(cfg?.showPart ?: true) }
    var spark by remember(cfg?.showSpk) { mutableStateOf(cfg?.showSpk ?: true) }
    var aqi by remember(cfg?.showAqi) { mutableStateOf(cfg?.showAqi ?: true) }
    var cTime by remember(cfg?.cTime) { mutableStateOf(cfg?.cTime ?: "#ffffff") }
    var cDate by remember(cfg?.cDate) { mutableStateOf(cfg?.cDate ?: "#a8aaad") }
    var cTemp by remember(cfg?.cTemp) { mutableStateOf(cfg?.cTemp ?: "#ffe000") }
    var cAcc by remember(cfg?.cAcc) { mutableStateOf(cfg?.cAcc ?: "#00ffff") }

    var activeSlot by remember { mutableIntStateOf(0) } // 0=Time, 1=Date, 2=Temp, 3=Acc
    var liveOnFly by remember { mutableStateOf(true) }
    var userEdited by remember { mutableStateOf(false) }

    // Debounced live push on every change when "Apply Live" is enabled
    LaunchedEffect(style, sec, part, spark, aqi, cTime, cDate, cTemp, cAcc, liveOnFly) {
        if (!liveOnFly || !userEdited) return@LaunchedEffect
        delay(140L)
        vm.saveLayout(style, sec, part, spark, aqi, cTime, cDate, cTemp, cAcc, quiet = true)
    }

    SectionCard("Live Clock Preview & On-the-Fly Designer") {
        MirrorToggleRow("Apply changes live on DigiFrame", liveOnFly) { liveOnFly = it }
        Spacer(Modifier.height(6.dp))

        Box(modifier = Modifier.fillMaxWidth(), contentAlignment = Alignment.Center) {
            ClockLedPreviewCanvas(
                style = style,
                sec = sec,
                part = part,
                spark = spark,
                aqi = aqi,
                cTime = cTime,
                cDate = cDate,
                cTemp = cTemp,
                cAcc = cAcc,
                h24 = cfg?.h24 ?: true
            )
        }

        Spacer(Modifier.height(10.dp))
        Text("Clock Style", fontSize = 12.sp, color = TextMuted)
        FlowRow(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            listOf(0 to "Classic", 1 to "Minimal", 2 to "Detailed", 3 to "Analog").forEach { (i, l) ->
                FilterChip(
                    selected = style == i,
                    onClick = { style = i; userEdited = true },
                    label = { Text(l) }
                )
            }
        }

        Spacer(Modifier.height(6.dp))
        Text("Widgets", fontSize = 12.sp, color = TextMuted)
        FlowRow(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            FilterChip(selected = sec, onClick = { sec = !sec; userEdited = true }, label = { Text("Sec bar") })
            FilterChip(selected = part, onClick = { part = !part; userEdited = true }, label = { Text("Particles") })
            FilterChip(selected = spark, onClick = { spark = !spark; userEdited = true }, label = { Text("Sparkline") })
            FilterChip(selected = aqi, onClick = { aqi = !aqi; userEdited = true }, label = { Text("AQI / Gust") })
        }

        Spacer(Modifier.height(8.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedButton(onClick = { vm.toggleClock24h(!(cfg?.h24 ?: true)) }) {
                Text(if (cfg?.h24 ?: true) "Clock: 24h" else "Clock: 12h")
            }
            OutlinedButton(onClick = { vm.toggleTempUnit(!(cfg?.tempF ?: false)) }) {
                Text(if (cfg?.tempF == true) "Unit: °F" else "Unit: °C")
            }
            OutlinedButton(onClick = { vm.rotateScreen(1) }) {
                Text("Rot ${(cfg?.orient ?: 0) * 90}°")
            }
        }
    }

    SectionCard("Interactive Color Wheel") {
        val slots = listOf("Time" to cTime, "Date" to cDate, "Temp" to cTemp, "Accent" to cAcc)
        FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            slots.forEachIndexed { idx, (name, hex) ->
                val col = runCatching { Color(hex.toColorInt()) }.getOrDefault(Color.White)
                FilterChip(
                    selected = activeSlot == idx,
                    onClick = { activeSlot = idx },
                    leadingIcon = {
                        Box(modifier = Modifier.size(12.dp).clip(CircleShape).background(col).border(1.dp, Color.White, CircleShape))
                    },
                    label = { Text(name) }
                )
            }
        }
        Spacer(Modifier.height(8.dp))
        val curHex = slots[activeSlot].second
        ColorWheelPicker(
            hexColor = curHex,
            onColorChange = { next ->
                userEdited = true
                when (activeSlot) {
                    0 -> cTime = next
                    1 -> cDate = next
                    2 -> cTemp = next
                    else -> cAcc = next
                }
            }
        )
        Spacer(Modifier.height(8.dp))
        Button(
            onClick = {
                userEdited = false
                vm.saveLayout(style, sec, part, spark, aqi, cTime, cDate, cTemp, cAcc, quiet = false)
            },
            modifier = Modifier.fillMaxWidth()
        ) { Text("Save Layout to DigiFrame") }
    }
}

@Composable
private fun ClockLedPreviewCanvas(
    style: Int,
    sec: Boolean,
    part: Boolean,
    spark: Boolean,
    aqi: Boolean,
    cTime: String,
    cDate: String,
    cTemp: String,
    cAcc: String,
    h24: Boolean
) {
    val colTime = runCatching { Color(cTime.toColorInt()) }.getOrDefault(Color.White)
    val colDate = runCatching { Color(cDate.toColorInt()) }.getOrDefault(Color(0xFFA8AAAD))
    val colTemp = runCatching { Color(cTemp.toColorInt()) }.getOrDefault(Color(0xFFFFE000))
    val colAcc = runCatching { Color(cAcc.toColorInt()) }.getOrDefault(Color.Cyan)

    Box(
        contentAlignment = Alignment.Center,
        modifier = Modifier
            .size(164.dp)
            .clip(RoundedCornerShape(10.dp))
            .background(Color.Black)
            .border(2.dp, BorderDark, RoundedCornerShape(10.dp))
            .padding(10.dp)
    ) {
        Canvas(modifier = Modifier.size(144.dp)) {
            val u = size.width / 64f
            if (part) {
                listOf(8f to 6f, 22f to 4f, 47f to 8f, 56f to 5f, 14f to 14f, 50f to 16f).forEach { (px, py) ->
                    drawRect(Color(0x66A0B0D0), Offset(px * u, py * u), Size(1.5f * u, 1.5f * u))
                }
            }
            when (style) {
                3 -> {
                    val cx = 32f * u; val cy = 32f * u; val r = 24f * u
                    drawCircle(colAcc.copy(alpha = 0.7f), r, Offset(cx, cy), style = Stroke(1.5f * u))
                    drawLine(colTime, Offset(cx, cy), Offset(cx + 10f * u, cy - 8f * u), strokeWidth = 2f * u)
                    drawLine(colAcc, Offset(cx, cy), Offset(cx + 4f * u, cy - 17f * u), strokeWidth = 1.6f * u)
                    if (sec) drawLine(Color(0xFFFF5050), Offset(cx, cy), Offset(cx - 14f * u, cy + 12f * u), strokeWidth = 1.1f * u)
                    drawRect(colTemp, Offset(2f * u, 2f * u), Size(12f * u, 5f * u))
                }
                else -> {
                    // Simulated big digits + sec bar + date + bottom weather/AQI row
                    drawRect(colTime, Offset(9f * u, 9f * u), Size(46f * u, 14f * u), alpha = 0.9f)
                    if (!h24) drawRect(colDate, Offset(57f * u, 16f * u), Size(4f * u, 5f * u))
                    if (sec) {
                        drawRect(Color(0xFF222536), Offset(2f * u, 26f * u), Size(60f * u, 2f * u))
                        drawRect(colAcc, Offset(2f * u, 26f * u), Size(38f * u, 2f * u))
                    }
                    if (style != 1) {
                        drawRect(colDate, Offset(12f * u, 33f * u), Size(40f * u, 6f * u))
                        drawRect(Color(0xFF282D3D), Offset(4f * u, 42f * u), Size(56f * u, 1f * u))
                    }
                    drawRect(Color(0xFFFFD65A), Offset(5f * u, 46f * u), Size(8f * u, 8f * u))
                    drawRect(colTemp, Offset(20f * u, 47f * u), Size(24f * u, 6f * u))
                    if (aqi) drawRect(GoodGreen, Offset(58f * u, 48f * u), Size(4f * u, 4f * u))
                    if (spark && style != 1) {
                        for (i in 0 until 11) {
                            val y1 = 61f - ((i % 4) * 1.1f)
                            val y2 = 61f - (((i + 1) % 4) * 1.1f)
                            drawLine(Color(0xFF46A0FF), Offset((4 + i * 5) * u, y1 * u), Offset((9 + i * 5) * u, y2 * u), strokeWidth = 1.3f * u)
                        }
                    }
                }
            }
        }
        Text(
            text = when (style) {
                1 -> "Minimal"
                2 -> "Detailed"
                3 -> "Analog"
                else -> "Classic"
            },
            color = colAcc.copy(alpha = 0.75f),
            fontSize = 10.sp,
            fontWeight = FontWeight.Medium,
            modifier = Modifier.align(Alignment.TopEnd)
        )
    }
}
