package com.digiframe.companion.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.SpanStyle
import androidx.compose.ui.text.buildAnnotatedString
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.withStyle
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.digiframe.companion.MainUiState
import com.digiframe.companion.ble.BleConnState

internal val BgDark = Color(0xFF141420)
internal val CardDark = Color(0xFF171725)
internal val SurfaceSub = Color(0xFF12121E)
internal val BorderDark = Color(0xFF333348)
internal val TabIdleBg = Color(0xFF1C1C2B)
internal val AccentPink = Color(0xFFFF5078)
internal val TitlePink = Color(0xFFFFB3DE)
internal val TextMuted = Color(0xFFAAB0C4)
internal val GoodGreen = Color(0xFF3CE66E)
internal val WarnAmber = Color(0xFFFFC145)

internal val MODE_NAMES = listOf(
    "setup", "clock", "message", "GIF", "celebration",
    "test", "wiring test", "cast", "card", "arcade", "ambient", "QR code"
)

internal val AMBIENT_SCENES = listOf(
    "Matrix", "Starfield", "Plasma", "Fire", "Lava Lamp", "Equalizer", "Aurora",
    "Vinyl Spin", "Radial Beat", "Bass Matrix", "Waveform"
)

internal val ARCADE_GAMES = listOf(
    "Snake", "Pong", "Breakout", "Tetris", "Flappy", "Invaders", "Dino Run", "Game of Life"
)

internal val BADGE_COLORS = listOf(
    "#ff5078", "#64dcff", "#3ce66e", "#ffc145", "#a870ff", "#ff8c42"
)

private val DigiColors = darkColorScheme(
    primary = AccentPink,
    onPrimary = Color.White,
    background = BgDark,
    surface = CardDark,
    onBackground = Color(0xFFEEEEEE),
    onSurface = Color(0xFFEEEEEE),
    surfaceVariant = Color(0xFF222236),
    outline = BorderDark
)

@Composable
fun DigiFrameTheme(content: @Composable () -> Unit) {
    MaterialTheme(colorScheme = DigiColors, content = content)
}

@Composable
internal fun WebStatusStrip(state: MainUiState) {
    val cfg = state.wifiConfig
    val bleUp = state.ble.state == BleConnState.Connected
    val modeStr = cfg?.let { frameCfg ->
        MODE_NAMES.getOrElse(frameCfg.mode) { "mode ${frameCfg.mode}" }
    } ?: if (bleUp) "BLE ready" else "offline"
    val wifiStr = when {
        cfg != null -> "IP ${cfg.ip.ifBlank { state.wifiIp }} · ${cfg.heapKb}KB"
        state.wifiIp.isNotBlank() -> "IP ${state.wifiIp} (tap Settings -> Verify)"
        else -> "Wi-Fi unset"
    }
    val bleColor = when (state.ble.state) {
        BleConnState.Connected -> GoodGreen
        BleConnState.Connecting -> WarnAmber
        BleConnState.Disconnected -> Color(0xFF666A80)
    }
    val wifiColor = if (cfg != null) GoodGreen else Color(0xFF666A80)

    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(8.dp))
            .border(1.dp, Color(0xFF2A2A3D), RoundedCornerShape(8.dp))
            .background(Color(0xFF141420))
            .padding(horizontal = 10.dp, vertical = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Text(
            text = buildAnnotatedString {
                withStyle(SpanStyle(color = Color(0xFFEEEEEE), fontWeight = FontWeight.SemiBold)) {
                    append(modeStr)
                }
                append(" · ")
                append(wifiStr)
            },
            color = TextMuted,
            fontSize = 12.sp,
            modifier = Modifier.weight(1f)
        )
        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            MiniDot("BLE", bleColor)
            MiniDot("Wi-Fi", wifiColor)
        }
    }
}

@Composable
private fun MiniDot(label: String, color: Color) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        Box(
            modifier = Modifier
                .size(7.dp)
                .clip(CircleShape)
                .background(color)
        )
        Text(" $label", fontSize = 11.sp, color = TextMuted)
    }
}

@Composable
internal fun WebTabBar(
    tabs: List<String>,
    selectedIdx: Int,
    onSelect: (Int) -> Unit
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .background(BgDark)
            .padding(vertical = 8.dp)
            .horizontalScroll(rememberScrollState()),
        horizontalArrangement = Arrangement.spacedBy(6.dp)
    ) {
        tabs.forEachIndexed { idx, title ->
            val selected = idx == selectedIdx
            Box(
                contentAlignment = Alignment.Center,
                modifier = Modifier
                    .clip(RoundedCornerShape(8.dp))
                    .background(if (selected) AccentPink else TabIdleBg)
                    .clickable { onSelect(idx) }
                    .padding(horizontal = 14.dp, vertical = 9.dp)
            ) {
                Text(
                    text = title,
                    fontSize = 13.sp,
                    fontWeight = if (selected) FontWeight.SemiBold else FontWeight.Medium,
                    color = if (selected) Color.White else Color(0xFFE0E2F0)
                )
            }
        }
    }
}

@Composable
internal fun SectionCard(
    title: String,
    content: @Composable ColumnScope.() -> Unit
) {
    Card(
        colors = CardDefaults.cardColors(containerColor = CardDark),
        shape = RoundedCornerShape(10.dp),
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 6.dp)
            .border(1.dp, BorderDark, RoundedCornerShape(10.dp))
    ) {
        Column(modifier = Modifier.padding(12.dp)) {
            Text(title, color = TextMuted, fontWeight = FontWeight.Medium, fontSize = 13.sp)
            Spacer(Modifier.height(8.dp))
            content()
        }
    }
}

@Composable
internal fun MirrorToggleRow(
    label: String,
    checked: Boolean,
    onCheckedChange: (Boolean) -> Unit
) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Text(label, fontSize = 13.sp, modifier = Modifier.weight(1f))
        Switch(checked = checked, onCheckedChange = onCheckedChange)
    }
}
