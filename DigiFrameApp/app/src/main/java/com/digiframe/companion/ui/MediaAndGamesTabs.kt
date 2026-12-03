package com.digiframe.companion.ui

import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.detectTapGestures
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
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.FilterChip
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.core.graphics.toColorInt
import com.digiframe.companion.MainUiState
import com.digiframe.companion.MainViewModel

@OptIn(ExperimentalLayoutApi::class)
@Composable
internal fun MediaTab(
    state: MainUiState,
    vm: MainViewModel,
    onRequestAudioPermission: () -> Unit,
    onRequestScreenCast: () -> Unit
) {
    val px = state.pixel
    val imagePicker = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.GetContent()
    ) { uri -> if (uri != null) vm.onPickImage(uri) }
    val slidePicker = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.GetMultipleContents()
    ) { uris -> if (uris.isNotEmpty()) vm.onPickSlides(uris) }

    SectionCard("Spotify / Audio Live Equalizer (BLE)") {
        Text(
            "Captures phone audio output FFT and streams 16 spectrum bands over BLE into Ambient #5.",
            fontSize = 11.sp,
            color = TextMuted
        )
        Spacer(Modifier.height(8.dp))
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .height(48.dp)
                .clip(RoundedCornerShape(8.dp))
                .background(Color(0xFF0E0E18))
                .padding(horizontal = 8.dp, vertical = 6.dp),
            horizontalArrangement = Arrangement.spacedBy(4.dp),
            verticalAlignment = Alignment.Bottom
        ) {
            state.eq.bands.forEach { level ->
                val frac = (level / 64f).coerceIn(0.06f, 1f)
                Box(
                    modifier = Modifier
                        .weight(1f)
                        .height((36f * frac).dp)
                        .clip(RoundedCornerShape(2.dp))
                        .background(if (state.eq.running) AccentPink else Color(0xFF394058))
                )
            }
        }
        if (state.eq.error.isNotBlank()) {
            Text(state.eq.error, fontSize = 11.sp, color = WarnAmber, modifier = Modifier.padding(top = 4.dp))
        }
        Spacer(Modifier.height(8.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            if (!state.eq.hasAudioPerm) {
                Button(onClick = onRequestAudioPermission) { Text("Grant Audio Perm") }
            }
            Button(
                onClick = {
                    if (!state.eq.hasAudioPerm) onRequestAudioPermission() else vm.toggleEqVisualizer()
                },
                colors = ButtonDefaults.buttonColors(
                    containerColor = if (state.eq.running) Color(0xFF4A2634) else AccentPink
                )
            ) {
                Text(if (state.eq.running) "Stop EQ Stream" else "Start Live EQ (AMB #5)")
            }
        }
    }

    SectionCard("Now Playing (Spotify / YouTube Music)") {
        val np = state.nowPlaying
        if (np == null) {
            Text(
                "No active track detected yet (enable Notification Access in Social tab and play music).",
                fontSize = 12.sp,
                color = TextMuted
            )
        } else {
            Text(
                "${np.appName} · ${np.updatedAtLabel}",
                fontSize = 11.sp,
                color = GoodGreen
            )
            Text(np.title, fontSize = 14.sp, fontWeight = FontWeight.SemiBold)
            if (np.artist.isNotBlank()) {
                Text(np.artist, fontSize = 12.sp, color = TextMuted)
            }
            Spacer(Modifier.height(8.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                if (state.hasNowPlayingArt) {
                    Button(onClick = { vm.sendNowPlayingArtToFrame() }) {
                        Text("64×64 Album Art")
                    }
                }
                OutlinedButton(onClick = { vm.sendNowPlayingToFrame(asCard = true) }) {
                    Text("Card")
                }
                OutlinedButton(onClick = { vm.sendNowPlayingToFrame(asCard = false) }) {
                    Text("Scroll")
                }
            }
        }
        Spacer(Modifier.height(6.dp))
        MirrorToggleRow("Auto-push 64×64 album art + ticker", state.autoMediaArt) {
            vm.setAutoMediaArt(it)
        }
        MirrorToggleRow("Auto mini-alert when song changes", state.autoMediaBanner) {
            vm.setAutoMediaBanner(it)
        }
    }

    SectionCard("Phone Screen Cast & Photo Slideshow (64×64)") {
        val sc = state.screenCast
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
            Button(
                onClick = { if (sc.active) vm.stopScreenCast() else onRequestScreenCast() },
                colors = ButtonDefaults.buttonColors(containerColor = if (sc.active) Color(0xFF4A2634) else AccentPink)
            ) {
                Text(if (sc.active) "Stop Screen Cast (${sc.fps} FPS)" else "Cast Screen (UDP 25 FPS)")
            }
            OutlinedButton(onClick = { vm.openCastWithStart() }) { Text("Browser /cast") }
        }
        Spacer(Modifier.height(6.dp))
        FlowRow(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            listOf("fit" to "Fit", "crop" to "Crop", "stretch" to "Stretch").forEach { (m, l) ->
                FilterChip(selected = sc.fitMode == m, onClick = { vm.setScreenCastFit(m) }, label = { Text(l) })
            }
        }
        Spacer(Modifier.height(10.dp))
        Text(
            "Photo Slideshow (${state.slideshow.slideCount} slides loaded)",
            fontSize = 12.sp,
            color = TextMuted
        )
        Spacer(Modifier.height(6.dp))
        var slSec by remember { mutableStateOf(state.slideshow.intervalSec.toString()) }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
            OutlinedButton(onClick = { slidePicker.launch("image/*") }) { Text("Pick Photos") }
            OutlinedTextField(
                value = slSec,
                onValueChange = { slSec = it },
                label = { Text("Sec") },
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                singleLine = true,
                modifier = Modifier.width(72.dp)
            )
            Button(
                onClick = {
                    if (state.slideshow.playing) vm.stopSlideshow()
                    else vm.startSlideshow(slSec.toIntOrNull() ?: 5)
                }
            ) { Text(if (state.slideshow.playing) "Stop (${state.slideshow.currentIdx + 1})" else "Start Show") }
        }
    }

    SectionCard("8-bit / 64×64 Picture Converter & Preview") {
        Button(onClick = { imagePicker.launch("image/*") }) {
            Text(if (px.sourceBitmap == null) "Pick Photo" else "Change Photo")
        }
        Spacer(Modifier.height(6.dp))
        FlowRow(
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalArrangement = Arrangement.spacedBy(4.dp)
        ) {
            FilterChip(selected = px.targetDim == 24, onClick = { vm.updatePixelOptions(targetDim = 24) }, label = { Text("24×24 Badge") })
            FilterChip(selected = px.targetDim == 64, onClick = { vm.updatePixelOptions(targetDim = 64) }, label = { Text("64×64 Screen") })
            FilterChip(selected = px.retro8Bit, onClick = { vm.updatePixelOptions(retro8Bit = !px.retro8Bit) }, label = { Text(if (px.retro8Bit) "8-bit Retro" else "Full RGB565") })
            FilterChip(selected = px.cropCenter, onClick = { vm.updatePixelOptions(cropCenter = !px.cropCenter) }, label = { Text(if (px.cropCenter) "Crop Square" else "Fit Black") })
            FilterChip(selected = px.contrastBoost, onClick = { vm.updatePixelOptions(contrastBoost = !px.contrastBoost) }, label = { Text("Contrast") })
        }
        if (px.previewBitmap != null) {
            Spacer(Modifier.height(8.dp))
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceEvenly,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Text("${px.targetDim}×${px.targetDim} Preview", fontSize = 11.sp, color = TextMuted)
                    Spacer(Modifier.height(4.dp))
                    Image(
                        bitmap = px.previewBitmap.asImageBitmap(),
                        contentDescription = "Pixel art preview",
                        filterQuality = FilterQuality.None,
                        contentScale = ContentScale.FillBounds,
                        modifier = Modifier
                            .size(if (px.targetDim == 64) 172.dp else 124.dp)
                            .clip(RoundedCornerShape(8.dp))
                            .border(2.dp, BorderDark, RoundedCornerShape(8.dp))
                    )
                }
                if (px.targetDim == 24 && px.mini8Bitmap != null) {
                    Column(horizontalAlignment = Alignment.CenterHorizontally) {
                        Text("8×8 Bar", fontSize = 11.sp, color = TextMuted)
                        Spacer(Modifier.height(4.dp))
                        Image(
                            bitmap = px.mini8Bitmap.asImageBitmap(),
                            contentDescription = "8x8 icon",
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
            if (px.targetDim == 64) {
                var gifName by remember { mutableStateOf("pix_art") }
                var pack by remember { mutableStateOf(false) }
                Spacer(Modifier.height(8.dp))
                Button(onClick = { vm.push64PreviewToScreen() }, enabled = !px.busy, modifier = Modifier.fillMaxWidth()) {
                    Text("Push 64×64 Picture Live to Screen")
                }
                Spacer(Modifier.height(6.dp))
                OutlinedTextField(
                    value = gifName,
                    onValueChange = { gifName = it },
                    label = { Text("Save GIF name (e.g. tw_shroud)") },
                    singleLine = true,
                    modifier = Modifier.fillMaxWidth()
                )
                MirrorToggleRow("Character cameo pack (c_*)", pack) { pack = it }
                OutlinedButton(
                    onClick = { vm.save64AsGifOnFrame(gifName, pack, playNow = true) },
                    enabled = !px.busy,
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text("Save 8-bit GIF & Play")
                }
            } else {
                Text("Go to Social tab -> Contact Badges to save this 24×24 badge to a VIP contact.", fontSize = 11.sp, color = TextMuted, modifier = Modifier.padding(top = 6.dp))
            }
        }
    }

    SectionCard("GIFs on Frame (${state.gifs.size}) & Free 64×64 Databases") {
        val gifImporter = rememberLauncherForActivityResult(
            contract = ActivityResultContracts.GetContent()
        ) { uri ->
            if (uri != null) vm.importAnyGifTo64(uri, "imported_${System.currentTimeMillis() % 10000}", false)
        }
        var importName by remember { mutableStateOf("custom_anim") }
        var importPack by remember { mutableStateOf(false) }
        val customNamedPicker = rememberLauncherForActivityResult(
            contract = ActivityResultContracts.GetContent()
        ) { uri ->
            if (uri != null) vm.importAnyGifTo64(uri, importName, importPack)
        }

        Text("Find free 64×64 pixel GIFs:", fontSize = 11.sp, color = TextMuted)
        Spacer(Modifier.height(4.dp))
        FlowRow(horizontalArrangement = Arrangement.spacedBy(6.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
            listOf(
                "Pixilart" to "https://www.pixilart.com/gallery",
                "Lospec" to "https://lospec.com/gallery",
                "OpenGameArt" to "https://opengameart.org",
                "GIPHY Pixel" to "https://giphy.com/explore/pixel-art",
                "GitHub Pack" to "https://github.com/hackwithdev/pixelartgifs"
            ).forEach { (label, url) ->
                OutlinedButton(onClick = { vm.openExternalUrl(url) }) { Text(label, fontSize = 11.sp) }
            }
        }
        Spacer(Modifier.height(8.dp))
        OutlinedTextField(
            value = importName,
            onValueChange = { importName = it },
            label = { Text("Name for imported GIF (e.g. tw_shroud)") },
            singleLine = true,
            modifier = Modifier.fillMaxWidth()
        )
        MirrorToggleRow("Character cameo pack (c_*)", importPack) { importPack = it }
        Button(
            onClick = { customNamedPicker.launch("image/gif") },
            enabled = !px.busy,
            modifier = Modifier.fillMaxWidth()
        ) {
            Text("Pick & Auto-Resize Any GIF to 64×64")
        }
        Spacer(Modifier.height(10.dp))

        var ivText by remember { mutableStateOf("15") }
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(
                value = ivText,
                onValueChange = { ivText = it },
                label = { Text("Cameo min (0=off)") },
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                singleLine = true,
                modifier = Modifier.weight(1f)
            )
            Button(onClick = { vm.setCameoInterval(ivText.toIntOrNull() ?: 15) }) { Text("Set") }
            OutlinedButton(onClick = { vm.refreshGifs() }) { Text("Refresh") }
        }
        state.gifs.forEach { g ->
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
                val kb = if (g.sizeBytes > 0) " (${(g.sizeBytes / 1024).coerceAtLeast(1)} KB)" else ""
                Text("${g.name}$kb", fontSize = 12.sp, modifier = Modifier.weight(1f))
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    OutlinedButton(onClick = { vm.playGif(g.name) }) { Text("Play") }
                    OutlinedButton(onClick = { vm.deleteGif(g.name) }) { Text("Del") }
                }
            }
        }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
internal fun GamesTab(state: MainUiState, vm: MainViewModel) {
    SectionCard("Arcade Games (8 Built-in)") {
        FlowRow(
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            ARCADE_GAMES.forEachIndexed { idx, name ->
                OutlinedButton(onClick = { vm.startArcade(idx) }) {
                    Text(name)
                }
            }
        }
    }

    SectionCard("Touch Gamepad (BLE / Wi-Fi)") {
        Column(
            modifier = Modifier.fillMaxWidth(),
            horizontalAlignment = Alignment.CenterHorizontally
        ) {
            PadButton("▲", onHold = { vm.sendPad("up") }, onRelease = { vm.sendPad("stop") })
            Spacer(Modifier.height(6.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                PadButton("◀", onHold = { vm.sendPad("left") }, onRelease = { vm.sendPad("stop") })
                Box(
                    contentAlignment = Alignment.Center,
                    modifier = Modifier
                        .size(56.dp, 48.dp)
                        .clip(RoundedCornerShape(8.dp))
                        .background(Color(0xFF26263A))
                        .border(1.dp, BorderDark, RoundedCornerShape(8.dp))
                        .clickable { vm.sendPad("reset") }
                ) {
                    Text("RST", fontSize = 11.sp, fontWeight = FontWeight.Bold)
                }
                PadButton("▶", onHold = { vm.sendPad("right") }, onRelease = { vm.sendPad("stop") })
            }
            Spacer(Modifier.height(6.dp))
            PadButton("▼", onHold = { vm.sendPad("down") }, onRelease = { vm.sendPad("stop") })
            Spacer(Modifier.height(10.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                Button(onClick = { vm.sendPad("a") }) { Text("A / Jump / Rot") }
                OutlinedButton(onClick = { vm.sendPad("b") }) { Text("B") }
                OutlinedButton(onClick = { vm.sendStop() }) { Text("Exit") }
            }
        }
    }

    SectionCard("Ambient Visualizers (11 Built-in)") {
        var showClk by remember { mutableStateOf(true) }
        MirrorToggleRow("Show clock overlay", showClk) { showClk = it }
        Spacer(Modifier.height(6.dp))
        FlowRow(
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            AMBIENT_SCENES.forEachIndexed { idx, label ->
                OutlinedButton(onClick = { vm.startAmbient(idx, showClk) }) { Text(label) }
            }
            OutlinedButton(onClick = { vm.sendStop() }) { Text("Clock") }
        }
    }

    SectionCard("Playlist Carousel & QR Code Cards") {
        val cfg = state.wifiConfig
        var plSpec by remember(cfg?.plSpec) { mutableStateOf(cfg?.plSpec ?: "clk:45,amb7:20,wx:15,gif:20") }
        Text(
            if (cfg?.plOn == true) "Playlist active • auto-rotating scenes" else "Tokens: clk:45, amb0..amb10:20, wx:15, gif:20, sticky:15, launch:15",
            fontSize = 11.sp,
            color = if (cfg?.plOn == true) GoodGreen else TextMuted
        )
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
            OutlinedTextField(value = plSpec, onValueChange = { plSpec = it }, label = { Text("Playlist Spec") }, singleLine = true, modifier = Modifier.weight(1f))
            Button(onClick = { vm.startPlaylist(cfg?.plOn != true, plSpec) }) {
                Text(if (cfg?.plOn == true) "Stop" else "▶ Start")
            }
        }
        Spacer(Modifier.height(8.dp))
        var qrTxt by remember { mutableStateOf("") }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedButton(onClick = { vm.showQrCard("web") }, modifier = Modifier.weight(1f)) { Text("Web Remote QR") }
            OutlinedButton(onClick = { vm.showQrCard("wifi") }, modifier = Modifier.weight(1f)) { Text("Wi-Fi Guest QR") }
        }
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
            OutlinedTextField(value = qrTxt, onValueChange = { qrTxt = it }, label = { Text("Custom URL / Text QR") }, singleLine = true, modifier = Modifier.weight(1f))
            Button(onClick = { vm.showQrCard("custom", qrTxt) }) { Text("Show QR") }
        }
    }

    SectionCard("Desk Sticky Note & Daily Streak") {
        val cfg = state.wifiConfig
        var stNote by remember(cfg?.sticky) { mutableStateOf(cfg?.sticky ?: "") }
        var stDays by remember(cfg?.streak) { mutableStateOf((cfg?.streak ?: 0).toString()) }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = stNote, onValueChange = { stNote = it }, label = { Text("Pinned note / habit") }, singleLine = true, modifier = Modifier.weight(0.7f))
            OutlinedTextField(value = stDays, onValueChange = { stDays = it }, label = { Text("Days") }, keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true, modifier = Modifier.weight(0.3f))
        }
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = { vm.saveStickyNote(stNote, stDays.toIntOrNull() ?: 0, bump = false, clr = false) }) { Text("Pin Note") }
            OutlinedButton(onClick = { vm.saveStickyNote(stNote, stDays.toIntOrNull() ?: 0, bump = true, clr = false) }) { Text("+1d Streak") }
            OutlinedButton(onClick = { vm.saveStickyNote("", 0, bump = false, clr = true); stNote = ""; stDays = "0" }) { Text("Clear") }
        }
    }

    SectionCard("Status Card") {
        var ct by remember { mutableStateOf("") }
        var cs by remember { mutableStateOf("") }
        var icon by remember { mutableStateOf("star") }
        var hexCol by remember { mutableStateOf("#64dcff") }

        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = ct, onValueChange = { ct = it }, label = { Text("Title") }, singleLine = true, modifier = Modifier.weight(1f))
            OutlinedTextField(value = cs, onValueChange = { cs = it }, label = { Text("Subtitle") }, singleLine = true, modifier = Modifier.weight(1f))
        }
        Spacer(Modifier.height(6.dp))
        FlowRow(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            listOf("star", "heart", "bolt", "sun", "moon", "check").forEach { ic ->
                FilterChip(selected = icon == ic, onClick = { icon = ic }, label = { Text(ic) })
            }
        }
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(10.dp), verticalAlignment = Alignment.CenterVertically) {
            BADGE_COLORS.forEach { h ->
                Box(
                    modifier = Modifier
                        .size(26.dp)
                        .clip(CircleShape)
                        .background(Color(h.toColorInt()))
                        .border(if (hexCol == h) 3.dp else 1.dp, if (hexCol == h) Color.White else BorderDark, CircleShape)
                        .clickable { hexCol = h }
                )
            }
            Spacer(Modifier.weight(1f))
            Button(onClick = { vm.sendCard(ct, cs, icon, hexCol) }) { Text("Show Card") }
        }
    }
}

@Composable
private fun PadButton(label: String, onHold: () -> Unit, onRelease: () -> Unit) {
    Box(
        contentAlignment = Alignment.Center,
        modifier = Modifier
            .size(56.dp, 48.dp)
            .clip(RoundedCornerShape(8.dp))
            .background(Color(0xFF26263A))
            .border(1.dp, Color(0xFF44445A), RoundedCornerShape(8.dp))
            .pointerInput(label) {
                detectTapGestures(
                    onPress = {
                        onHold()
                        tryAwaitRelease()
                        onRelease()
                    }
                )
            }
    ) {
        Text(label, fontSize = 18.sp)
    }
}
