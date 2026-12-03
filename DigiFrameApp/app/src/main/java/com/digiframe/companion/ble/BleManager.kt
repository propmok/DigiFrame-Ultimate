package com.digiframe.companion.ble

import android.Manifest
import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCallback
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothProfile
import android.bluetooth.BluetoothStatusCodes
import android.bluetooth.le.BluetoothLeScanner
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.Context
import android.content.pm.PackageManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import androidx.core.content.ContextCompat
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import java.nio.charset.StandardCharsets
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.UUID
import java.util.concurrent.ConcurrentLinkedQueue

data class BleDeviceItem(
    val name: String,
    val address: String,
    val rssi: Int,
    val hasNusUuid: Boolean
)

enum class BleConnState { Disconnected, Connecting, Connected }

data class BleStatusSnapshot(
    val state: BleConnState = BleConnState.Disconnected,
    val connectedName: String = "",
    val connectedAddress: String = "",
    val scanning: Boolean = false,
    val lastReply: String = "",
    val reportedIp: String = "",
    val reportedBrightness: Int? = null,
    val devices: List<BleDeviceItem> = emptyList(),
    val logs: List<String> = emptyList()
)

class BleManager(
    private val context: Context,
    private val onIpDiscovered: (String) -> Unit
) {
    private val btManager =
        context.getSystemService(Context.BLUETOOTH_SERVICE) as? BluetoothManager
    private val adapter: BluetoothAdapter? get() = btManager?.adapter
    private val mainHandler = Handler(Looper.getMainLooper())

    private val _state = MutableStateFlow(BleStatusSnapshot())
    val state: StateFlow<BleStatusSnapshot> = _state.asStateFlow()

    private var scanner: BluetoothLeScanner? = null
    private var gatt: BluetoothGatt? = null
    private var rxChar: BluetoothGattCharacteristic? = null
    private var txChar: BluetoothGattCharacteristic? = null

    private val txQueue = ConcurrentLinkedQueue<ByteArray>()
    @Volatile
    private var writing = false

    private val stopScanRunnable = Runnable { stopScan() }

    fun hasBlePermissions(): Boolean {
        val perms = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            listOf(Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT)
        } else {
            listOf(Manifest.permission.ACCESS_FINE_LOCATION)
        }
        return perms.all {
            ContextCompat.checkSelfPermission(context, it) == PackageManager.PERMISSION_GRANTED
        }
    }

    fun isBluetoothOn(): Boolean = adapter?.isEnabled == true

    private fun log(msg: String) {
        val ts = SimpleDateFormat("HH:mm:ss", Locale.US).format(Date())
        _state.update { s -> s.copy(logs = (listOf("$ts $msg") + s.logs).take(30)) }
    }

    private val scanCallback = object : ScanCallback() {
        @SuppressLint("MissingPermission")
        override fun onScanResult(callbackType: Int, result: ScanResult) {
            val dev = result.device ?: return
            val advName = result.scanRecord?.deviceName ?: dev.name ?: ""
            val hasNus = result.scanRecord?.serviceUuids?.any {
                it.uuid.toString().equals(SVC_UUID.toString(), ignoreCase = true)
            } == true
            if (!hasNus && !advName.contains("DigiFrame", ignoreCase = true)) return

            val item = BleDeviceItem(
                name = advName.ifBlank { "DigiFrame" },
                address = dev.address,
                rssi = result.rssi,
                hasNusUuid = hasNus
            )
            _state.update { cur ->
                val filtered = cur.devices.filterNot { it.address == item.address }
                cur.copy(devices = (filtered + item).sortedByDescending { it.rssi })
            }
        }

        override fun onScanFailed(errorCode: Int) {
            log("BLE scan error: $errorCode")
            _state.update { it.copy(scanning = false) }
        }
    }

    @SuppressLint("MissingPermission")
    fun startScan() {
        if (!hasBlePermissions()) {
            log("Missing BLE permissions")
            return
        }
        val ad = adapter
        if (ad == null || !ad.isEnabled) {
            log("Bluetooth is disabled")
            return
        }
        stopScan()
        scanner = ad.bluetoothLeScanner
        val sc = scanner ?: return
        _state.update { it.copy(scanning = true, devices = emptyList()) }
        log("Scanning for DigiFrame BLE...")
        val settings = ScanSettings.Builder()
            .setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY)
            .build()
        sc.startScan(null, settings, scanCallback)
        mainHandler.removeCallbacks(stopScanRunnable)
        mainHandler.postDelayed(stopScanRunnable, 8000L)
    }

    @SuppressLint("MissingPermission")
    fun stopScan() {
        mainHandler.removeCallbacks(stopScanRunnable)
        if (!hasBlePermissions()) {
            _state.update { it.copy(scanning = false) }
            return
        }
        try {
            scanner?.stopScan(scanCallback)
        } catch (_: Exception) {
        }
        _state.update { it.copy(scanning = false) }
    }

    @SuppressLint("MissingPermission")
    fun connect(address: String) {
        if (!hasBlePermissions()) {
            log("Missing BLE permissions")
            return
        }
        val ad = adapter ?: return
        stopScan()
        disconnect()
        val dev = try {
            ad.getRemoteDevice(address)
        } catch (e: Exception) {
            log("Bad MAC $address: ${e.message}")
            return
        }
        val name = dev.name ?: "DigiFrame"
        _state.update {
            it.copy(
                state = BleConnState.Connecting,
                connectedName = name,
                connectedAddress = address
            )
        }
        log("Connecting to $name ($address)...")
        gatt = dev.connectGatt(context, false, gattCallback, BluetoothDevice.TRANSPORT_LE)
    }

    @SuppressLint("MissingPermission")
    fun disconnect() {
        txQueue.clear()
        writing = false
        rxChar = null
        txChar = null
        val cur = gatt
        gatt = null
        if (cur != null && hasBlePermissions()) {
            try {
                cur.disconnect()
                cur.close()
            } catch (_: Exception) {
            }
        }
        _state.update {
            it.copy(
                state = BleConnState.Disconnected,
                connectedName = "",
                connectedAddress = ""
            )
        }
    }

    fun sendCommand(cmd: String): Boolean {
        val payload = (cmd.trim() + "\n").toByteArray(StandardCharsets.UTF_8)
        return enqueueBytes(payload, logLabel = "TX: ${cmd.trim()}")
    }

    /** Fast-path unbuffered 19-byte EQ stream ('E','Q',':' + 16 heights 0..64) using WRITE_TYPE_NO_RESPONSE. */
    @SuppressLint("MissingPermission")
    fun sendEqFrame(bands16: IntArray): Boolean {
        if (_state.value.state != BleConnState.Connected || writing) return false
        val g = gatt ?: return false
        val ch = rxChar ?: return false
        if (!hasBlePermissions()) return false
        val pkt = ByteArray(19)
        pkt[0] = 'E'.code.toByte()
        pkt[1] = 'Q'.code.toByte()
        pkt[2] = ':'.code.toByte()
        for (i in 0 until 16) {
            pkt[3 + i] = bands16.getOrElse(i) { 0 }.coerceIn(0, 64).toByte()
        }
        return try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                g.writeCharacteristic(
                    ch,
                    pkt,
                    BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE
                ) == android.bluetooth.BluetoothStatusCodes.SUCCESS
            } else {
                @Suppress("DEPRECATION")
                ch.writeType = BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE
                @Suppress("DEPRECATION")
                ch.value = pkt
                @Suppress("DEPRECATION")
                g.writeCharacteristic(ch)
            }
        } catch (_: Exception) {
            false
        }
    }

    @SuppressLint("MissingPermission")
    private fun enqueueBytes(bytes: ByteArray, logLabel: String): Boolean {
        if (_state.value.state != BleConnState.Connected || gatt == null || rxChar == null) {
            return false
        }
        txQueue.add(bytes)
        log(logLabel)
        drainQueue()
        return true
    }

    @SuppressLint("MissingPermission")
    private fun drainQueue() {
        if (writing) return
        val g = gatt ?: return
        val ch = rxChar ?: return
        val next = txQueue.poll() ?: return
        if (!hasBlePermissions()) return
        writing = true
        val ok = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            g.writeCharacteristic(
                ch,
                next,
                BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
            ) == BluetoothStatusCodes.SUCCESS
        } else {
            @Suppress("DEPRECATION")
            ch.writeType = BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
            @Suppress("DEPRECATION")
            ch.value = next
            @Suppress("DEPRECATION")
            g.writeCharacteristic(ch)
        }
        if (!ok) {
            writing = false
            log("BLE write failed")
        }
    }

    private val gattCallback = object : BluetoothGattCallback() {
        @SuppressLint("MissingPermission")
        override fun onConnectionStateChange(g: BluetoothGatt, status: Int, newState: Int) {
            if (newState == BluetoothProfile.STATE_CONNECTED) {
                log("GATT connected; requesting MTU 185")
                g.requestMtu(185)
            } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                log("GATT disconnected (status=$status)")
                txQueue.clear()
                writing = false
                rxChar = null
                txChar = null
                try {
                    g.close()
                } catch (_: Exception) {
                }
                if (gatt == g) gatt = null
                _state.update {
                    it.copy(
                        state = BleConnState.Disconnected,
                        connectedName = "",
                        connectedAddress = ""
                    )
                }
            }
        }

        @SuppressLint("MissingPermission")
        override fun onMtuChanged(g: BluetoothGatt, mtu: Int, status: Int) {
            log("MTU=$mtu (status=$status); discovering services")
            g.discoverServices()
        }

        @SuppressLint("MissingPermission")
        override fun onServicesDiscovered(g: BluetoothGatt, status: Int) {
            val svc = g.getService(SVC_UUID)
            if (svc == null) {
                log("NUS service not found")
                disconnect()
                return
            }
            rxChar = svc.getCharacteristic(RX_UUID)
            txChar = svc.getCharacteristic(TX_UUID)
            if (rxChar == null || txChar == null) {
                log("NUS characteristics missing")
                disconnect()
                return
            }
            val tx = txChar!!
            g.setCharacteristicNotification(tx, true)
            val cccd = tx.getDescriptor(CCCD_UUID)
            if (cccd != null) {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                    g.writeDescriptor(cccd, BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE)
                } else {
                    @Suppress("DEPRECATION")
                    cccd.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                    @Suppress("DEPRECATION")
                    g.writeDescriptor(cccd)
                }
            } else {
                markReady(g)
            }
        }

        override fun onDescriptorWrite(
            g: BluetoothGatt,
            descriptor: BluetoothGattDescriptor,
            status: Int
        ) {
            markReady(g)
        }

        override fun onCharacteristicWrite(
            g: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            status: Int
        ) {
            writing = false
            drainQueue()
        }

        @Suppress("DEPRECATION")
        override fun onCharacteristicChanged(
            g: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic
        ) {
            handleTxBytes(characteristic.value ?: return)
        }

        override fun onCharacteristicChanged(
            g: BluetoothGatt,
            characteristic: BluetoothGattCharacteristic,
            value: ByteArray
        ) {
            handleTxBytes(value)
        }
    }

    @SuppressLint("MissingPermission")
    private fun markReady(g: BluetoothGatt) {
        val devName = try {
            g.device?.name ?: "DigiFrame"
        } catch (_: Exception) {
            "DigiFrame"
        }
        _state.update {
            it.copy(
                state = BleConnState.Connected,
                connectedName = devName,
                connectedAddress = g.device?.address ?: ""
            )
        }
        log("BLE ready! Requesting STATUS...")
        sendCommand("STATUS")
    }

    private fun handleTxBytes(bytes: ByteArray) {
        val reply = String(bytes, StandardCharsets.UTF_8).trim()
        if (reply.isEmpty()) return
        log("RX: $reply")
        _state.update { it.copy(lastReply = reply) }
        // Expected: OK:<devName>|IP:<ip>|B:<bright>
        if (reply.contains("|IP:")) {
            var ipFound = ""
            var brightFound: Int? = null
            for (part in reply.split("|")) {
                if (part.startsWith("IP:")) {
                    val candidate = part.removePrefix("IP:").trim()
                    if (candidate.isNotEmpty() && candidate != "0.0.0.0") {
                        ipFound = candidate
                    }
                } else if (part.startsWith("B:")) {
                    brightFound = part.removePrefix("B:").trim().toIntOrNull()
                }
            }
            if (ipFound.isNotEmpty()) {
                _state.update {
                    it.copy(
                        reportedIp = ipFound,
                        reportedBrightness = brightFound ?: it.reportedBrightness
                    )
                }
                onIpDiscovered(ipFound)
            }
        }
    }

    companion object {
        val SVC_UUID: UUID = UUID.fromString("6E400001-B5A3-F393-E0A9-E50E24DCCA9E")
        val RX_UUID: UUID = UUID.fromString("6E400002-B5A3-F393-E0A9-E50E24DCCA9E")
        val TX_UUID: UUID = UUID.fromString("6E400003-B5A3-F393-E0A9-E50E24DCCA9E")
        val CCCD_UUID: UUID = UUID.fromString("00002902-0000-1000-8000-00805F9B34FB")
    }
}
