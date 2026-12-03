package com.digiframe.tvcast

import android.media.projection.MediaProjectionManager
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.focusable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.launch

class TvMainActivity : ComponentActivity() {
    private val castLauncher = registerForActivityResult(
        ActivityResultContracts.StartActivityForResult()
    ) { res ->
        val data = res.data
        if (res.resultCode == RESULT_OK && data != null) {
            TvCastService.start(this, res.resultCode, data)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            val colors = darkColorScheme(
                primary = Color(0xFFFF5078),
                background = Color(0xFF10101A),
                surface = Color(0xFF191928)
            )
            MaterialTheme(colorScheme = colors) {
                TvHomeScreen(
                    onStartCast = {
                        val mpm = getSystemService(MEDIA_PROJECTION_SERVICE) as MediaProjectionManager
                        castLauncher.launch(mpm.createScreenCaptureIntent())
                    },
                    onStopCast = { TvCastService.stop(this) }
                )
            }
        }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun TvHomeScreen(
    onStartCast: () -> Unit,
    onStopCast: () -> Unit
) {
    val ctx = androidx.compose.ui.platform.LocalContext.current
    val scope = rememberCoroutineScope()
    val casting by TvCastService.active.collectAsState()
    val fps by TvCastService.fps.collectAsState()
    val fitMode by TvCastService.fitMode.collectAsState()

    var host by remember { mutableStateOf(TvClient.savedHost(ctx)) }
    var status by remember { mutableStateOf(TvFrameStatus()) }
    var msg by remember { mutableStateOf("Press Discover or Mirror TV Screen with your remote") }

    suspend fun refresh(target: String) {
        val st = TvClient.getStatus(target)
        status = st
        if (st.online && st.ip.isNotBlank()) {
            host = st.ip
            TvClient.saveHost(ctx, st.ip)
            msg = "Connected to ${st.devName} (${st.ip}) · ${st.modeName}"
        }
    }

    LaunchedEffect(Unit) {
        val found = TvClient.discoverFrame(host)
        if (found != null) refresh(found) else msg = "Not found yet — check DigiFrame Wi-Fi or press Auto-Find"
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(Color(0xFF10101A))
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 42.dp, vertical = 26.dp)
    ) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically
        ) {
            Column {
                Text("DigiFrame TV Cast", fontSize = 28.sp, fontWeight = FontWeight.Bold, color = Color(0xFFFFB3DE))
                Text(msg, fontSize = 14.sp, color = if (status.online) Color(0xFF3CE66E) else Color(0xFFAAB0C4))
            }
            Text(
                text = if (casting) "CASTING LIVE • $fps FPS (UDP)" else if (status.online) "ONLINE" else "OFFLINE",
                fontSize = 14.sp,
                fontWeight = FontWeight.Bold,
                color = if (casting) Color(0xFF3CE66E) else if (status.online) Color(0xFF64DCFF) else Color(0xFFFFC145)
            )
        }

        Spacer(Modifier.height(18.dp))

        Row(horizontalArrangement = Arrangement.spacedBy(14.dp), modifier = Modifier.fillMaxWidth()) {
            TvActionTile(
                title = if (casting) "⏹ Stop TV Mirroring" else "▶ Mirror TV Screen to DigiFrame",
                subtitle = "Streams live 64×64 video over fast UDP (port 4211)",
                accent = if (casting) Color(0xFF9C1E35) else Color(0xFFFF5078),
                modifier = Modifier.weight(1.4f),
                onClick = { if (casting) onStopCast() else onStartCast() }
            )
            TvActionTile(
                title = "🔍 Auto-Find DigiFrame",
                subtitle = "Scan local Wi-Fi & digiframe.local",
                modifier = Modifier.weight(1f),
                onClick = {
                    scope.launch {
                        msg = "Scanning Wi-Fi for DigiFrame..."
                        val f = TvClient.discoverFrame(host)
                        if (f != null) refresh(f) else msg = "No DigiFrame responded on local Wi-Fi"
                    }
                }
            )
            TvActionTile(
                title = "🕒 Back to Clock",
                subtitle = "Return panel to main clock",
                modifier = Modifier.weight(0.9f),
                onClick = { scope.launch { TvClient.postForm(host, "stop"); refresh(host) } }
            )
        }

        Spacer(Modifier.height(14.dp))
        Text("Mirror Aspect Fit Mode", fontSize = 14.sp, color = Color(0xFFAAB0C4))
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            listOf("crop" to "Crop Center Square", "fit" to "Fit Full TV (Bars)", "stretch" to "Stretch 64×64").forEach { (m, l) ->
                TvActionTile(
                    title = l,
                    selected = fitMode == m,
                    onClick = { TvCastService.setFitMode(m) }
                )
            }
        }

        Spacer(Modifier.height(16.dp))
        Text("TV Remote Quick Scenes", fontSize = 14.sp, color = Color(0xFFAAB0C4))
        Spacer(Modifier.height(6.dp))
        FlowRow(horizontalArrangement = Arrangement.spacedBy(10.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
            listOf(
                "💿 Vinyl Spin" to { scope.launch { TvClient.postForm(host, "ambient", mapOf("s" to "7")) } },
                "📊 Neon EQ" to { scope.launch { TvClient.postForm(host, "ambient", mapOf("s" to "5")) } },
                "🎧 Radial Beat" to { scope.launch { TvClient.postForm(host, "ambient", mapOf("s" to "8")) } },
                "🌌 Aurora" to { scope.launch { TvClient.postForm(host, "ambient", mapOf("s" to "6")) } },
                "🔁 Playlist Loop" to { scope.launch { TvClient.postForm(host, "playlist", mapOf("on" to "1")) } },
                "📱 Web QR" to { scope.launch { TvClient.postForm(host, "qr", mapOf("web" to "1")) } },
                "☀ Bright 25%" to { scope.launch { TvClient.postForm(host, "brightness", mapOf("v" to "64")) } },
                "☀ Bright 70%" to { scope.launch { TvClient.postForm(host, "brightness", mapOf("v" to "178")) } }
            ).forEach { (lbl, act) ->
                TvActionTile(title = lbl, onClick = { act(); Unit })
            }
        }

        Spacer(Modifier.height(18.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(12.dp), verticalAlignment = Alignment.CenterVertically) {
            OutlinedTextField(
                value = host,
                onValueChange = { host = it; TvClient.saveHost(ctx, it) },
                label = { Text("DigiFrame IP or digiframe.local") },
                singleLine = true,
                modifier = Modifier.weight(1f)
            )
            TvActionTile(
                title = "Test Connection",
                onClick = { scope.launch { refresh(host) } }
            )
        }
    }
}

@Composable
private fun TvActionTile(
    title: String,
    subtitle: String = "",
    accent: Color = Color(0xFF232338),
    selected: Boolean = false,
    modifier: Modifier = Modifier,
    onClick: () -> Unit
) {
    var focused by remember { mutableStateOf(false) }
    val borderCol = when {
        focused -> Color(0xFF64DCFF)
        selected -> Color(0xFFFF5078)
        else -> Color(0xFF3A3A54)
    }
    Box(
        modifier = modifier
            .clip(RoundedCornerShape(12.dp))
            .background(if (focused) Color(0xFF2E2E4A) else accent)
            .border(if (focused) 3.dp else 1.5.dp, borderCol, RoundedCornerShape(12.dp))
            .onFocusChanged { focused = it.isFocused }
            .focusable()
            .clickable { onClick() }
            .padding(horizontal = 16.dp, vertical = 12.dp)
    ) {
        Column {
            Text(title, fontSize = 15.sp, fontWeight = FontWeight.SemiBold, color = Color.White)
            if (subtitle.isNotBlank()) {
                Spacer(Modifier.height(2.dp))
                Text(subtitle, fontSize = 12.sp, color = Color(0xFFD0D4E6))
            }
        }
    }
}
