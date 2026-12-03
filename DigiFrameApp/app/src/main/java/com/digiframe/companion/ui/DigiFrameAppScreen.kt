package com.digiframe.companion.ui

import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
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
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.FilterChip
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.digiframe.companion.MainUiState
import com.digiframe.companion.MainViewModel
import com.digiframe.companion.ble.BleConnState
import kotlin.math.roundToInt

private val TABS = listOf("Now", "Media", "Games", "Badges", "Clock", "Social", "Settings")

@Composable
fun DigiFrameAppScreen(
    state: MainUiState,
    vm: MainViewModel,
    onRequestBlePermissions: () -> Unit,
    onRequestAudioPermission: () -> Unit,
    onRequestScreenCast: () -> Unit,
    onOpenNotificationAccessSettings: () -> Unit,
    onRequestLocationPermission: () -> Unit = {}
) {
    var selectedTab by remember { mutableIntStateOf(0) }

    Scaffold(containerColor = BgDark) { innerPadding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(innerPadding)
                .padding(horizontal = 14.dp)
        ) {
            Spacer(Modifier.height(8.dp))
            Text(
                text = "⏰ ${state.wifiConfig?.devName ?: "DigiFrame"}",
                color = TitlePink,
                fontSize = 22.sp,
                fontWeight = FontWeight.Bold
            )
            Spacer(Modifier.height(6.dp))
            WebStatusStrip(state)
            WebTabBar(TABS, selectedTab) { selectedTab = it }
            if (state.lastActionStatus.isNotBlank()) {
                Text(
                    text = state.lastActionStatus,
                    color = TitlePink,
                    fontSize = 11.sp,
                    modifier = Modifier.padding(bottom = 4.dp)
                )
            }

            Column(
                modifier = Modifier
                    .weight(1f)
                    .verticalScroll(rememberScrollState())
            ) {
                when (selectedTab) {
                    0 -> NowTab(state, vm, onJumpToSettings = { selectedTab = 6 })
                    1 -> MediaTab(state, vm, onRequestAudioPermission, onRequestScreenCast)
                    2 -> GamesTab(state, vm)
                    3 -> BadgesTab(state, vm)
                    4 -> ClockTab(state, vm)
                    5 -> SocialTab(state, vm, onOpenNotificationAccessSettings)
                    else -> SettingsTab(state, vm, onRequestBlePermissions, onRequestLocationPermission)
                }
                Spacer(Modifier.height(18.dp))
            }
        }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun NowTab(
    state: MainUiState,
    vm: MainViewModel,
    onJumpToSettings: () -> Unit
) {
    if (state.ble.state != BleConnState.Connected && state.wifiConfig == null) {
        SectionCard("Connect DigiFrame") {
            Text(
                "Tap Settings to pair Bluetooth LE or verify your Wi-Fi IP (${state.wifiIp}).",
                fontSize = 12.sp,
                color = TextMuted
            )
            Spacer(Modifier.height(6.dp))
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Button(onClick = { vm.verifyWifi() }) { Text("Check Wi-Fi Now") }
                OutlinedButton(onClick = onJumpToSettings) { Text("Open Settings") }
            }
        }
    }

    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 4.dp),
        horizontalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        Button(onClick = { vm.sendStop() }, modifier = Modifier.weight(1f)) {
            Text("⏹ Back to clock")
        }
        Button(
            onClick = { vm.sendCelebrate() },
            colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF28283E)),
            modifier = Modifier.weight(1f)
        ) {
            Text("🎉 Celebration")
        }
    }

    SectionCard("Focus & Pomodoro Timer") {
        val cfg = state.wifiConfig
        val tmrRem = cfg?.tmrRem ?: 0
        if (tmrRem > 0) {
            val phaseLbl = when {
                cfg?.pomLoop == true && cfg.pomBrk -> "BREAK TIME"
                cfg?.pomLoop == true -> "FOCUS LOOP"
                else -> "COUNTDOWN"
            }
            Text(
                "$phaseLbl: ${tmrRem / 60}m ${tmrRem % 60}s remaining",
                fontSize = 12.sp,
                color = if (cfg?.pomBrk == true) Color(0xFFFFB74D) else GoodGreen,
                modifier = Modifier.padding(bottom = 6.dp)
            )
        }
        FlowRow(
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalArrangement = Arrangement.spacedBy(6.dp)
        ) {
            OutlinedButton(onClick = { vm.startPomodoroLoop(1500, 300) }) { Text("Pomodoro 25/5 Loop") }
            listOf(60 to "1m", 300 to "5m Break", 900 to "15m", 1500 to "25m Focus", 2700 to "45m").forEach { (sec, lbl) ->
                OutlinedButton(onClick = { vm.startTimerSec(sec) }) { Text(lbl) }
            }
            if (tmrRem > 0) {
                OutlinedButton(onClick = { vm.stopTimer() }) { Text("Cancel") }
            }
        }
        Spacer(Modifier.height(6.dp))
        var customMin by remember { mutableStateOf("") }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
            OutlinedTextField(
                value = customMin,
                onValueChange = { customMin = it },
                label = { Text("Custom minutes") },
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                singleLine = true,
                modifier = Modifier.weight(1f)
            )
            Button(onClick = {
                val mins = customMin.toIntOrNull() ?: 0
                if (mins > 0) vm.startTimerSec(mins * 60)
            }) { Text("Start") }
        }
    }

    SectionCard("Send a message") {
        var msg by remember { mutableStateOf("") }
        OutlinedTextField(
            value = msg,
            onValueChange = { msg = it },
            placeholder = { Text("Hello!") },
            singleLine = true,
            modifier = Modifier.fillMaxWidth()
        )
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = { vm.sendMessage(msg, pin = false) }) { Text("Send") }
            OutlinedButton(onClick = { vm.sendMessage(msg, pin = true) }) { Text("Pin") }
        }
    }

    SectionCard("Brightness") {
        val reported = state.wifiConfig?.bright ?: state.ble.reportedBrightness ?: 110
        var sliderVal by remember(reported) { mutableFloatStateOf(reported.toFloat()) }
        val pct = (sliderVal * 100f / 255f).roundToInt()
        Text("Brightness: $pct% (${sliderVal.roundToInt()}/255)", fontSize = 13.sp)
        Slider(
            value = sliderVal,
            onValueChange = { sliderVal = it },
            valueRange = 1f..255f,
            onValueChangeFinished = { vm.setBrightness(sliderVal.roundToInt()) },
            colors = SliderDefaults.colors(thumbColor = AccentPink, activeTrackColor = AccentPink)
        )
    }

    SectionCard("Notifications (${state.activeNotifs.size} active)") {
        if (state.activeNotifs.isNotEmpty()) {
            state.activeNotifs.forEach { n ->
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(vertical = 3.dp)
                        .clip(RoundedCornerShape(8.dp))
                        .background(SurfaceSub)
                        .padding(horizontal = 10.dp, vertical = 8.dp),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Column(modifier = Modifier.weight(1f)) {
                        Text("${n.sender} (${n.id})${if (n.cnt > 1) " x${n.cnt}" else ""}", fontSize = 13.sp, fontWeight = FontWeight.Medium)
                        if (n.text.isNotBlank()) Text(n.text, fontSize = 12.sp, color = TextMuted)
                    }
                    OutlinedButton(onClick = { vm.clearNotif(n.id) }) { Text("✕") }
                }
            }
            Spacer(Modifier.height(6.dp))
        }
        var nid by remember { mutableStateOf("") }
        var ntxm by remember { mutableStateOf("") }
        var barOnly by remember { mutableStateOf(false) }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = nid, onValueChange = { nid = it }, label = { Text("contact id") }, singleLine = true, modifier = Modifier.weight(0.42f))
            OutlinedTextField(value = ntxm, onValueChange = { ntxm = it }, label = { Text("message") }, singleLine = true, modifier = Modifier.weight(0.58f))
        }
        MirrorToggleRow("Mini bar only", barOnly) { barOnly = it }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = { vm.sendTestNotif(nid, nid, ntxm, barOnly); ntxm = "" }) { Text("Send Alert") }
            OutlinedButton(onClick = { vm.clearNotif("") }) { Text("Clear All") }
            OutlinedButton(onClick = { vm.refreshNotifs() }) { Text("↻") }
        }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun SocialTab(
    state: MainUiState,
    vm: MainViewModel,
    onOpenNotificationAccessSettings: () -> Unit
) {
    val cfg = state.wifiConfig
    SectionCard("Feeds (Twitch / YouTube / RSS)") {
        var tw by remember(cfg?.twitch) { mutableStateOf(cfg?.twitch ?: "") }
        var yt by remember(cfg?.yt) { mutableStateOf(cfg?.yt ?: "") }
        var rss by remember(cfg?.rss) { mutableStateOf(cfg?.rss ?: "") }

        OutlinedTextField(value = tw, onValueChange = { tw = it }, label = { Text("Twitch: user or user:gifname.gif (comma-sep)") }, singleLine = true, modifier = Modifier.fillMaxWidth())
        Spacer(Modifier.height(6.dp))
        OutlinedTextField(value = yt, onValueChange = { yt = it }, label = { Text("YouTube Channel ID (UC...)") }, singleLine = true, modifier = Modifier.fillMaxWidth())
        Spacer(Modifier.height(6.dp))
        OutlinedTextField(value = rss, onValueChange = { rss = it }, label = { Text("RSS Feed URL") }, singleLine = true, modifier = Modifier.fillMaxWidth())
        Spacer(Modifier.height(8.dp))
        Button(onClick = { vm.saveFeeds(tw, yt, rss) }) { Text("Save Feeds") }
        Text("Upload custom tw_<user>.gif in Media or manage badges in the Badges tab.", fontSize = 11.sp, color = TextMuted, modifier = Modifier.padding(top = 4.dp))
    }

    SectionCard("VIP Contacts & Streamer Rules (${state.vipRules.size})") {
        var matchTxt by remember { mutableStateOf("") }
        var targetBadge by remember { mutableStateOf("") }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = matchTxt, onValueChange = { matchTxt = it }, label = { Text("Name / Streamer") }, singleLine = true, modifier = Modifier.weight(0.55f))
            OutlinedTextField(value = targetBadge, onValueChange = { targetBadge = it }, label = { Text("Badge ID") }, singleLine = true, modifier = Modifier.weight(0.45f))
        }
        Spacer(Modifier.height(6.dp))
        Button(onClick = {
            if (matchTxt.isNotBlank() && targetBadge.isNotBlank()) {
                vm.addVipRule(matchTxt, targetBadge)
                matchTxt = ""
                targetBadge = ""
            }
        }) { Text("Add VIP Rule") }
        state.vipRules.forEach { r ->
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
                Text("\"${r.matchText}\" -> ${r.badgeId}", fontSize = 12.sp)
                OutlinedButton(onClick = { vm.removeVipRule(r.matchText) }) { Text("Del") }
            }
        }
    }

    SectionCard("Phone Notification Sync & Frame Bar") {
        Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
            Column(modifier = Modifier.weight(1f)) {
                Text("Notification Access", fontSize = 13.sp)
                Text(if (state.notifAccessGranted) "Enabled" else "Needed to mirror alerts", fontSize = 11.sp, color = if (state.notifAccessGranted) GoodGreen else WarnAmber)
            }
            OutlinedButton(onClick = onOpenNotificationAccessSettings) { Text(if (state.notifAccessGranted) "Settings" else "Enable") }
        }
        MirrorToggleRow("Forward phone notifications", state.mirrorEnabled) { vm.setMirrorEnabled(it) }
        MirrorToggleRow("Non-VIP apps use Mini Bar + count", state.mirrorBarOnly) { vm.setMirrorBarOnly(it) }
        MirrorToggleRow("Update count / clear on dismiss", state.mirrorClearOnDismiss) { vm.setMirrorClearOnDismiss(it) }

        Spacer(Modifier.height(6.dp))
        var showText by remember(cfg?.notifTxt) { mutableStateOf(cfg?.notifTxt ?: true) }
        var barPos by remember(cfg?.notifBar) { mutableIntStateOf(cfg?.notifBar ?: 1) }
        var castMode by remember(cfg?.castNotif) { mutableIntStateOf(cfg?.castNotif ?: 1) }
        MirrorToggleRow("Frame: Show message text", showText) { showText = it }
        FlowRow(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            listOf(0 to "Bar: Off", 1 to "Bar: Top", 2 to "Bar: Bottom").forEach { (v, l) ->
                FilterChip(selected = barPos == v, onClick = { barPos = v }, label = { Text(l) })
            }
            listOf(1 to "Cast: Mini", 2 to "Cast: Card", 0 to "Cast: Off").forEach { (v, l) ->
                FilterChip(selected = castMode == v, onClick = { castMode = v }, label = { Text(l) })
            }
        }
        Button(onClick = { vm.updateFrameNotifCfg(showText, barPos, castMode) }) { Text("Save Frame Notif Config") }

        if (state.seenApps.isNotEmpty()) {
            Spacer(Modifier.height(8.dp))
            Text("Seen Apps (tap to mute/unmute)", fontSize = 11.sp, color = TextMuted)
            state.seenApps.forEach { a ->
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(top = 4.dp)
                        .clip(RoundedCornerShape(8.dp))
                        .background(SurfaceSub)
                        .clickable { vm.toggleMutedPackage(a.pkg) }
                        .padding(horizontal = 10.dp, vertical = 7.dp),
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Text(a.appName, fontSize = 12.sp)
                    Text(if (a.muted) "Muted" else "Forwarding", fontSize = 12.sp, color = if (a.muted) TextMuted else GoodGreen)
                }
            }
        }
        if (state.mirrorEvents.isNotEmpty()) {
            Spacer(Modifier.height(8.dp))
            Text("Recent Mirrored Alerts", fontSize = 11.sp, color = TextMuted)
            state.mirrorEvents.take(6).forEach { ev ->
                Text(
                    "${ev.timeLabel} [${ev.transport}] ${if (ev.isVip) "VIP " else ""}${ev.notifId} x${ev.count}: ${ev.sender} - ${ev.text}",
                    fontSize = 11.sp,
                    color = if (ev.isVip) TitlePink else Color(0xFFCFD3E6)
                )
            }
        }
    }
}

@OptIn(ExperimentalLayoutApi::class)
@Composable
private fun SettingsTab(
    state: MainUiState,
    vm: MainViewModel,
    onRequestBlePermissions: () -> Unit,
    onRequestLocationPermission: () -> Unit
) {
    val cfg = state.wifiConfig
    var confirmFactory by remember { mutableStateOf(false) }
    val restorePicker = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.GetContent()
    ) { uri -> if (uri != null) vm.restoreBackupFromUri(uri) }

    if (confirmFactory) {
        AlertDialog(
            onDismissRequest = { confirmFactory = false },
            title = { Text("Factory Reset DigiFrame?") },
            text = {
                Text("This erases saved Wi-Fi networks, GIFs, badges, special days, and all settings, restoring a fresh flash state with the QR setup screen.")
            },
            confirmButton = {
                Button(
                    onClick = { confirmFactory = false; vm.factoryResetFrame() },
                    colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF9C1E35))
                ) { Text("Reset Everything") }
            },
            dismissButton = {
                TextButton(onClick = { confirmFactory = false }) { Text("Cancel") }
            }
        )
    }

    SectionCard("Bluetooth LE & Auto-Reconnect") {
        Text(
            text = when (state.ble.state) {
                BleConnState.Connected -> "BLE Connected: ${state.ble.connectedName}"
                BleConnState.Connecting -> "BLE Connecting..."
                BleConnState.Disconnected -> "BLE Disconnected"
            },
            fontSize = 12.sp,
            color = if (state.ble.state == BleConnState.Connected) GoodGreen else TextMuted
        )
        if (state.ble.lastReply.isNotBlank()) Text("BLE: ${state.ble.lastReply}", fontSize = 11.sp, color = TitlePink)
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = {
                if (!state.blePermGranted) onRequestBlePermissions()
                else if (state.ble.scanning) vm.stopBleScan() else vm.startBleScan()
            }) { Text(if (state.ble.scanning) "Stop BLE" else "Scan BLE") }
            if (state.ble.state == BleConnState.Connected) {
                OutlinedButton(onClick = { vm.pingBle() }) { Text("Ping") }
                OutlinedButton(onClick = { vm.syncPhoneTimeBle() }) { Text("Sync Time") }
                OutlinedButton(onClick = { vm.disconnectBle() }) { Text("Disc.") }
            }
        }
        MirrorToggleRow("Auto-reconnect BLE in background", state.bleAutoReconnect) {
            vm.setBleAutoReconnect(it)
        }
        Text(
            "Also available: Add the DigiFrame Home Screen Widget or Quick Settings Tile from Android.",
            fontSize = 11.sp,
            color = TextMuted
        )
        state.ble.devices.forEach { d ->
            Spacer(Modifier.height(6.dp))
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .clip(RoundedCornerShape(8.dp))
                    .background(SurfaceSub)
                    .clickable { vm.connectBle(d.address) }
                    .padding(10.dp),
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text("${d.name} (${d.rssi} dBm)", fontSize = 12.sp)
                Text("Connect", color = AccentPink, fontSize = 12.sp, fontWeight = FontWeight.SemiBold)
            }
        }
    }

    SectionCard("Wi-Fi HTTP & mDNS") {
        var ipText by remember(state.wifiIp) { mutableStateOf(state.wifiIp) }
        OutlinedTextField(
            value = ipText,
            onValueChange = { ipText = it; vm.updateWifiIp(it) },
            label = { Text("DigiFrame IP or host") },
            singleLine = true,
            modifier = Modifier.fillMaxWidth()
        )
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = { vm.updateWifiIp(ipText); vm.verifyWifi() }, enabled = !state.wifiBusy) {
                Text(if (state.wifiBusy) "Checking..." else "Verify Wi-Fi")
            }
            OutlinedButton(onClick = { if (state.mdnsScanning) vm.stopMdnsScan() else vm.startMdnsScan() }) {
                Text(if (state.mdnsScanning) "Stop mDNS" else "Scan mDNS")
            }
            OutlinedButton(onClick = { vm.openUrl("/") }) { Text("Web UI") }
        }
        Text(state.wifiStatusMsg, fontSize = 11.sp, color = if (cfg != null) GoodGreen else TextMuted, modifier = Modifier.padding(top = 4.dp))
        state.mdnsHosts.forEach { h ->
            Spacer(Modifier.height(4.dp))
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .clip(RoundedCornerShape(8.dp))
                    .background(SurfaceSub)
                    .clickable { ipText = h.hostIp; vm.updateWifiIp(h.hostIp); vm.verifyWifi() }
                    .padding(8.dp),
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text("${h.serviceName} (${h.hostIp})", fontSize = 12.sp)
                Text("Use", color = AccentPink, fontSize = 12.sp)
            }
        }
    }

    SectionCard("Wi-Fi Networks & Location") {
        state.wifiNets.forEach { n ->
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(vertical = 2.dp)
                    .clip(RoundedCornerShape(8.dp))
                    .background(SurfaceSub)
                    .padding(horizontal = 10.dp, vertical = 7.dp),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text("${n.ssid}${if (n.current) " ● connected" else ""}", fontSize = 12.sp)
                OutlinedButton(onClick = { vm.forgetWifi(n.ssid) }) { Text("✕") }
            }
        }
        var ssid by remember { mutableStateOf("") }
        var pass by remember { mutableStateOf("") }
        OutlinedTextField(value = ssid, onValueChange = { ssid = it }, label = { Text("Wi-Fi SSID") }, singleLine = true, modifier = Modifier.fillMaxWidth())
        Spacer(Modifier.height(4.dp))
        OutlinedTextField(value = pass, onValueChange = { pass = it }, label = { Text("Password") }, visualTransformation = PasswordVisualTransformation(), singleLine = true, modifier = Modifier.fillMaxWidth())
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = { vm.saveWifi(ssid, pass) }) { Text("Save Wi-Fi") }
        }
    }

    SectionCard("Weather Location (City Search & GPS)") {
        if (cfg != null) {
            val savedLabel = buildString {
                if (cfg.city.isNotBlank()) append(cfg.city).append(" · ")
                append("${cfg.lat}, ${cfg.lon}")
            }
            Text("Saved: $savedLabel", fontSize = 11.sp, color = GoodGreen, modifier = Modifier.padding(bottom = 6.dp))
        }
        var cityQuery by remember { mutableStateOf("") }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
            OutlinedTextField(
                value = cityQuery,
                onValueChange = { cityQuery = it },
                label = { Text("City name (e.g. Thunder Bay, Austin)") },
                singleLine = true,
                modifier = Modifier.weight(1f)
            )
            Button(onClick = { vm.searchCities(cityQuery) }) { Text("Search") }
        }
        state.cityResults.forEach { city ->
            Spacer(Modifier.height(4.dp))
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .clip(RoundedCornerShape(8.dp))
                    .background(SurfaceSub)
                    .clickable { vm.selectCity(city); cityQuery = "" }
                    .padding(horizontal = 10.dp, vertical = 8.dp),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(city.label, fontSize = 12.sp, modifier = Modifier.weight(1f))
                Text("Select", color = AccentPink, fontSize = 12.sp, fontWeight = FontWeight.SemiBold)
            }
        }
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedButton(onClick = { vm.usePhoneGps(onRequestLocationPermission) }, modifier = Modifier.weight(1f)) {
                Text("Use Phone GPS")
            }
            OutlinedButton(onClick = { vm.autoLocWifi() }, modifier = Modifier.weight(1f)) {
                Text("Auto Wi-Fi IP")
            }
        }
    }

    SectionCard("Night Auto-Dim") {
        var nDim by remember(cfg?.nightDim) { mutableStateOf(cfg?.nightDim ?: false) }
        var nRed by remember(cfg?.nightRed) { mutableStateOf(cfg?.nightRed ?: false) }
        var nStart by remember(cfg?.nightStart) { mutableStateOf((cfg?.nightStart ?: 0).toString()) }
        var nEnd by remember(cfg?.nightEnd) { mutableStateOf((cfg?.nightEnd ?: 7).toString()) }
        var nBri by remember(cfg?.nightBright) { mutableStateOf((cfg?.nightBright ?: 3).toString()) }

        MirrorToggleRow("Auto-dim at night", nDim) { nDim = it }
        MirrorToggleRow("Red sleep clock", nRed) { nRed = it }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = nStart, onValueChange = { nStart = it }, label = { Text("From h") }, keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true, modifier = Modifier.weight(1f))
            OutlinedTextField(value = nEnd, onValueChange = { nEnd = it }, label = { Text("To h") }, keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true, modifier = Modifier.weight(1f))
            OutlinedTextField(value = nBri, onValueChange = { nBri = it }, label = { Text("Dim") }, keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true, modifier = Modifier.weight(1f))
        }
        Spacer(Modifier.height(6.dp))
        Button(onClick = { vm.saveNight(nDim, nStart.toIntOrNull() ?: 0, nEnd.toIntOrNull() ?: 7, nBri.toIntOrNull() ?: 3, nRed) }) {
            Text("Save Night Settings")
        }
    }

    SectionCard("Automations & Gift Greeting") {
        var dndEn by remember(cfg?.dndEn) { mutableStateOf(cfg?.dndEn ?: false) }
        var dndSt by remember(cfg?.dndSt) { mutableStateOf((cfg?.dndSt ?: 23).toString()) }
        var dndEnd by remember(cfg?.dndEnd) { mutableStateOf((cfg?.dndEnd ?: 7).toString()) }
        var eveScene by remember(cfg?.eveScene) { mutableIntStateOf(cfg?.eveScene ?: -1) }
        var eveHr by remember(cfg?.eveHr) { mutableStateOf((cfg?.eveHr ?: 20).toString()) }
        var mornEn by remember(cfg?.mornEn) { mutableStateOf(cfg?.mornEn ?: false) }
        var mornHr by remember(cfg?.mornHr) { mutableStateOf((cfg?.mornHr ?: 8).toString()) }
        var giftMsg by remember(cfg?.giftMsg) { mutableStateOf(cfg?.giftMsg ?: "") }
        var rckOn by remember(cfg?.rocket) { mutableStateOf(cfg?.rocket ?: true) }
        var fltOn by remember(cfg?.flight) { mutableStateOf(cfg?.flight ?: false) }

        MirrorToggleRow("Do Not Disturb (quiet notif cards)", dndEn) { dndEn = it }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = dndSt, onValueChange = { dndSt = it }, label = { Text("DND From h") }, keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true, modifier = Modifier.weight(1f))
            OutlinedTextField(value = dndEnd, onValueChange = { dndEnd = it }, label = { Text("DND To h") }, keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true, modifier = Modifier.weight(1f))
        }
        Spacer(Modifier.height(6.dp))
        Text("Evening Calm Scene (auto-starts at hour)", fontSize = 11.sp, color = TextMuted)
        FlowRow(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            FilterChip(selected = eveScene == -1, onClick = { eveScene = -1 }, label = { Text("Off") })
            AMBIENT_SCENES.forEachIndexed { idx, lbl ->
                FilterChip(selected = eveScene == idx, onClick = { eveScene = idx }, label = { Text(lbl) })
            }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
            OutlinedTextField(value = eveHr, onValueChange = { eveHr = it }, label = { Text("Eve h") }, keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true, modifier = Modifier.weight(0.45f))
            OutlinedTextField(value = mornHr, onValueChange = { mornHr = it }, label = { Text("Morning h") }, keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true, modifier = Modifier.weight(0.55f))
        }
        MirrorToggleRow("Daily morning weather brief card", mornEn) { mornEn = it }
        OutlinedTextField(value = giftMsg, onValueChange = { giftMsg = it }, label = { Text("Gift welcome message (shows once)") }, singleLine = true, modifier = Modifier.fillMaxWidth())
        Spacer(Modifier.height(6.dp))
        Button(onClick = {
            vm.saveSchedule(
                dndEn, dndSt.toIntOrNull() ?: 23, dndEnd.toIntOrNull() ?: 7,
                eveScene, eveHr.toIntOrNull() ?: 20,
                mornEn, mornHr.toIntOrNull() ?: 8,
                giftMsg
            )
            vm.saveSpaceTrackers(rckOn, fltOn)
        }) { Text("Save Automations") }
        Spacer(Modifier.height(6.dp))
        MirrorToggleRow("Rocket Launch countdown alerts", rckOn) { rckOn = it; vm.saveSpaceTrackers(it, fltOn) }
        MirrorToggleRow("Flight Overhead alerts (5nm radius)", fltOn) { fltOn = it; vm.saveSpaceTrackers(rckOn, it) }
        if (!cfg?.launch.isNullOrBlank()) {
            Text("Next launch: ${cfg!!.launch}", fontSize = 11.sp, color = TitlePink, modifier = Modifier.padding(top = 4.dp))
        }
    }

    SectionCard("Backup, Restore & Factory Reset") {
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedButton(onClick = { vm.shareBackupJson() }, modifier = Modifier.weight(1f)) { Text("Export Backup") }
            OutlinedButton(onClick = { restorePicker.launch("application/json") }, modifier = Modifier.weight(1f)) { Text("Restore JSON") }
        }
        Spacer(Modifier.height(8.dp))
        Button(
            onClick = { confirmFactory = true },
            colors = ButtonDefaults.buttonColors(containerColor = Color(0xFF9C1E35)),
            modifier = Modifier.fillMaxWidth()
        ) { Text("Factory Reset Frame") }
        Text("Wipes Wi-Fi, GIFs, badges, events & settings back to fresh QR setup.", fontSize = 11.sp, color = TextMuted, modifier = Modifier.padding(top = 4.dp))
    }

    SectionCard("Special Days (${state.events.size})") {
        var ed by remember { mutableStateOf("") }
        var et by remember { mutableStateOf("custom") }
        var em by remember { mutableStateOf("") }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = ed, onValueChange = { ed = it }, label = { Text("MM-DD") }, singleLine = true, modifier = Modifier.weight(0.35f))
            OutlinedTextField(value = em, onValueChange = { em = it }, label = { Text("Message") }, singleLine = true, modifier = Modifier.weight(0.65f))
        }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
            FilterChip(selected = et == "custom", onClick = { et = "custom" }, label = { Text("Custom") })
            FilterChip(selected = et == "birthday", onClick = { et = "birthday" }, label = { Text("Birthday") })
            Spacer(Modifier.weight(1f))
            Button(onClick = { vm.addEvent(ed, et, em); ed = ""; em = "" }) { Text("Add") }
        }
        state.events.forEach { ev ->
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(top = 4.dp)
                    .clip(RoundedCornerShape(8.dp))
                    .background(SurfaceSub)
                    .padding(horizontal = 10.dp, vertical = 7.dp),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text("${ev.date} (${ev.type}): ${ev.message}", fontSize = 12.sp, modifier = Modifier.weight(1f))
                OutlinedButton(onClick = { vm.deleteEvent(ev.date) }) { Text("✕") }
            }
        }
    }

    SectionCard("Telegram & Home Assistant (MQTT)") {
        var tok by remember { mutableStateOf("") }
        var chat by remember { mutableStateOf("") }
        OutlinedTextField(value = tok, onValueChange = { tok = it }, label = { Text("Bot token (leave blank to keep)") }, singleLine = true, modifier = Modifier.fillMaxWidth())
        Spacer(Modifier.height(4.dp))
        OutlinedTextField(value = chat, onValueChange = { chat = it }, label = { Text("Allowed Chat ID") }, singleLine = true, modifier = Modifier.fillMaxWidth())
        Spacer(Modifier.height(6.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = { vm.saveTelegram(tok, chat) }) { Text("Save TG") }
            OutlinedButton(onClick = { vm.testTelegram() }) { Text("Test TG") }
        }
        Spacer(Modifier.height(10.dp))
        var mqEn by remember(cfg?.mqttEn) { mutableStateOf(cfg?.mqttEn ?: false) }
        var mqHost by remember(cfg?.mqttHost) { mutableStateOf(cfg?.mqttHost ?: "") }
        var mqPort by remember(cfg?.mqttPort) { mutableStateOf((cfg?.mqttPort ?: 1883).toString()) }
        var mqUser by remember(cfg?.mqttUser) { mutableStateOf(cfg?.mqttUser ?: "") }
        var mqPass by remember { mutableStateOf("") }
        MirrorToggleRow("Enable MQTT", mqEn) { mqEn = it }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = mqHost, onValueChange = { mqHost = it }, label = { Text("Broker IP") }, singleLine = true, modifier = Modifier.weight(0.68f))
            OutlinedTextField(value = mqPort, onValueChange = { mqPort = it }, label = { Text("Port") }, keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true, modifier = Modifier.weight(0.32f))
        }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedTextField(value = mqUser, onValueChange = { mqUser = it }, label = { Text("User") }, singleLine = true, modifier = Modifier.weight(1f))
            OutlinedTextField(value = mqPass, onValueChange = { mqPass = it }, label = { Text("Pass") }, visualTransformation = PasswordVisualTransformation(), singleLine = true, modifier = Modifier.weight(1f))
        }
        Spacer(Modifier.height(6.dp))
        Button(onClick = { vm.saveMqtt(mqEn, mqHost, mqPort.toIntOrNull() ?: 1883, mqUser, mqPass) }) { Text("Save MQTT") }
    }

    SectionCard("Logs (live)") {
        Box(
            modifier = Modifier
                .fillMaxWidth()
                .clip(RoundedCornerShape(6.dp))
                .background(Color(0xFF0A0A12))
                .padding(8.dp)
        ) {
            Text(
                text = state.frameLogs.ifBlank { "Tap Refresh to fetch /api/logs" },
                fontFamily = FontFamily.Monospace,
                fontSize = 11.sp,
                color = Color(0xFFD6DAE8)
            )
        }
        Spacer(Modifier.height(6.dp))
        OutlinedButton(onClick = { vm.refreshLogs() }) { Text("↻ Refresh Logs") }
    }
}
