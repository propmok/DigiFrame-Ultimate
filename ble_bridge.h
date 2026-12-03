/* DigiFrame — 3-in-1 NimBLE v2 Bridge (Control, Live EQ Stream, Time/Loc Sync & WiFi Provisioning) */
#pragma once
#include <array>
#include <NimBLEDevice.h>

// Nordic UART Service (NUS) UUIDs — compatible with Android BLE & Web Bluetooth
#define BLE_SVC_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_RX_UUID  "6E400002-B5A3-F393-E0A9-E50E24DCCA9E" // Phone -> DigiFrame
#define BLE_TX_UUID  "6E400003-B5A3-F393-E0A9-E50E24DCCA9E" // DigiFrame -> Phone

static NimBLECharacteristic *bleTxChar = nullptr;
static String bleRxQueue = "";
static portMUX_TYPE bleMux = portMUX_INITIALIZER_UNLOCKED;

// Live 16-band Equalizer stream buffer (updated at ~20-30 FPS from Android Visualizer API)
std::array<volatile uint8_t, 16> bleEqBands = {};
volatile uint32_t bleEqLastAt = 0;

void bleReply(const String &msg) {
  if (!bleTxChar) return;
  bleTxChar->setValue((uint8_t*)msg.c_str(), msg.length());
  bleTxChar->notify();
}

class DigiBleRxCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *pChar, NimBLEConnInfo &connInfo) override {
    std::string val = pChar->getValue();
    if (val.empty()) return;

    // Fast-path binary Equalizer frame: 'E','Q',':' + 16 band height bytes (0..64)
    if (val.size() >= 19 && val.at(0) == 'E' && val.at(1) == 'Q' && val.at(2) == ':') {
      for (int i = 0; i < 16; i++) {
        uint8_t v = (uint8_t)val.at(3 + i);
        bleEqBands.at(i) = (v > 64) ? 64 : v;
      }
      bleEqLastAt = millis();
      return;
    }

    portENTER_CRITICAL(&bleMux);
    bleRxQueue += String(val.c_str()) + "\n";
    portEXIT_CRITICAL(&bleMux);
  }
};

static DigiBleRxCallbacks bleRxCb;

void setupBle() {
  if (NimBLEDevice::isInitialized()) return;
  String devName = cfgDeviceName.length() ? cfgDeviceName : ("DigiFrame-" + deviceId());
  NimBLEDevice::init(devName.c_str());
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);

  NimBLEServer *pServer = NimBLEDevice::createServer();
  NimBLEService *pSvc   = pServer->createService(BLE_SVC_UUID);

  bleTxChar = pSvc->createCharacteristic(BLE_TX_UUID, NIMBLE_PROPERTY::NOTIFY);
  NimBLECharacteristic *pRx = pSvc->createCharacteristic(
      BLE_RX_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  pRx->setCallbacks(&bleRxCb);

  pSvc->start();
  NimBLEAdvertising *pAdv = NimBLEDevice::getAdvertising();
  pAdv->addServiceUUID(BLE_SVC_UUID);
  pAdv->enableScanResponse(true);
  pAdv->start();
  logLine("BLE ready: " + devName);
}

void stopBle() {
  if (!NimBLEDevice::isInitialized()) return;
  NimBLEDevice::deinit(true);
  bleTxChar = nullptr;
  logLine("BLE paused for HTTPS Cast");
}

void processBleCmd(String cmd) {
  cmd.trim();
  if (!cmd.length()) return;

  if (cmd == "PING" || cmd == "STATUS") {
    bleReply("OK:" + cfgDeviceName + "|IP:" + WiFi.localIP().toString() + "|B:" + String(userBrightness));
  } else if (cmd == "STOP") {
    ctlStop();
    bleReply("OK:STOP");
  } else if (cmd == "CELEBRATE") {
    ctlCelebrate();
    bleReply("OK:CELEBRATE");
  } else if (cmd.startsWith("TMR:")) {
    ctlStartTimer(cmd.substring(4).toInt());
    bleReply("OK:TMR");
  } else if (cmd.startsWith("POM:")) {
    // POM:workSec,breakSec,loop(0|1)
    String rem = cmd.substring(4);
    int c1 = rem.indexOf(',');
    int c2 = (c1 >= 0) ? rem.indexOf(',', c1 + 1) : -1;
    int w = (c1 >= 0) ? rem.substring(0, c1).toInt() : rem.toInt();
    int b = (c1 >= 0) ? ((c2 >= 0) ? rem.substring(c1 + 1, c2).toInt() : rem.substring(c1 + 1).toInt()) : 300;
    bool lp = (c2 >= 0) ? (rem.substring(c2 + 1).toInt() != 0) : true;
    ctlStartPomodoro(w, b, lp);
    bleReply("OK:POM");
  } else if (cmd.startsWith("MSG:")) {
    ctlSendMsg(cmd.substring(4), false);
    bleReply("OK:MSG");
  } else if (cmd.startsWith("PIN:")) {
    ctlSendMsg(cmd.substring(4), true);
    bleReply("OK:PIN");
  } else if (cmd.startsWith("BRIGHT:")) {
    ctlSetBrightness(cmd.substring(7).toInt());
    bleReply("OK:BRIGHT");
  } else if (cmd.startsWith("AMB:")) {
    startAmbient(cmd.substring(4).toInt(), true);
    bleReply("OK:AMB");
  } else if (cmd.startsWith("ARC:")) {
    startArcade(cmd.substring(4).toInt());
    bleReply("OK:ARC");
  } else if (cmd.startsWith("PAD:")) {
    arcadeSetInput(cmd.substring(4));
  } else if (cmd.startsWith("GIF:")) {
    bool ok = ctlPlayGif(cmd.substring(4));
    bleReply(ok ? "OK:GIF" : "ERR:GIF");
  } else if (cmd.startsWith("TIME:")) {
    time_t epoch = (time_t)strtoll(cmd.substring(5).c_str(), nullptr, 10);
    if (epoch > 1600000000) {
      struct timeval tv = { .tv_sec = epoch, .tv_usec = 0 };
      settimeofday(&tv, nullptr);
      localtime_r(&epoch, &tmNow);
      logLine("BLE time synced");
      bleReply("OK:TIME");
    } else {
      bleReply("ERR:TIME");
    }
  } else if (cmd.startsWith("LOC:")) {
    int comma = cmd.indexOf(',', 4);
    if (comma > 4 && ctlSetLoc(cmd.substring(4, comma), cmd.substring(comma + 1))) {
      bleReply("OK:LOC");
    } else {
      bleReply("ERR:LOC");
    }
  } else if (cmd.startsWith("WIFI:")) {
    int bar = cmd.indexOf('|', 5);
    if (bar > 5 && ctlSetWifi(cmd.substring(5, bar), cmd.substring(bar + 1))) {
      bleReply("OK:WIFI");
    } else {
      bleReply("ERR:WIFI");
    }
  } else if (cmd.startsWith("NOTIF:")) {
    String arg = cmd.substring(6);
    int p1 = arg.indexOf('|');
    int p2 = (p1 >= 0) ? arg.indexOf('|', p1 + 1) : -1;
    String id  = (p1 >= 0) ? arg.substring(0, p1) : "";
    String snd = (p1 >= 0) ? ((p2 >= 0) ? arg.substring(p1 + 1, p2) : arg.substring(p1 + 1)) : arg;
    String txt = (p2 >= 0) ? arg.substring(p2 + 1) : "";
    notifPush(id, snd, txt, false, -1);
    bleReply("OK:NOTIF");
  } else if (cmd.startsWith("MININOTIF:")) {
    // MININOTIF:id|cnt[|sender|text] (cnt<=0 clears; empty/non-numeric increments)
    String arg = cmd.substring(10);
    int p1 = arg.indexOf('|');
    int p2 = (p1 >= 0) ? arg.indexOf('|', p1 + 1) : -1;
    int p3 = (p2 >= 0) ? arg.indexOf('|', p2 + 1) : -1;
    String id = (p1 >= 0) ? arg.substring(0, p1) : arg;
    int cnt = -1;
    if (p1 >= 0) {
      String cs = (p2 >= 0) ? arg.substring(p1 + 1, p2) : arg.substring(p1 + 1);
      cs.trim();
      if (cs.length() && (isDigit((unsigned char)cs[0]) || cs[0] == '-')) cnt = cs.toInt();
    }
    String snd = (p2 >= 0) ? ((p3 >= 0) ? arg.substring(p2 + 1, p3) : arg.substring(p2 + 1)) : id;
    String txt = (p3 >= 0) ? arg.substring(p3 + 1) : "";
    notifPush(id, snd, txt, true, cnt);
    bleReply("OK:MININOTIF");
  } else if (cmd == "NOTIFCLEAR" || cmd.startsWith("NOTIFCLEAR:")) {
    String id = cmd.length() > 11 ? cmd.substring(11) : "";
    notifClear(id);
    bleReply("OK:NOTIFCLEAR");
  } else if (cmd.startsWith("NOTIFCFG:")) {
    String arg = cmd.substring(9);
    int c1 = arg.indexOf(',');
    int c2 = (c1 >= 0) ? arg.indexOf(',', c1 + 1) : -1;
    bool showT = arg.toInt() != 0;
    int bar = (c1 >= 0) ? arg.substring(c1 + 1, c2 >= 0 ? c2 : arg.length()).toInt() : cfgNotifBar;
    int cst = (c2 >= 0) ? arg.substring(c2 + 1).toInt() : -1;
    ctlSetNotifCfg(showT, bar, cst);
    bleReply("OK:NOTIFCFG");
  } else if (cmd.startsWith("LAYOUT:")) {
    // LAYOUT:style,sec,part,spark,aqi,#cTime,#cDate,#cTemp,#cAcc
    String parts[9];
    String rem = cmd.substring(7);
    int idx = 0;
    while (idx < 9) {
      int cm = rem.indexOf(',');
      if (cm < 0) { parts[idx++] = rem; break; }
      parts[idx++] = rem.substring(0, cm);
      rem = rem.substring(cm + 1);
    }
    if (idx >= 5) {
      ctlSetLayout(parts[0].toInt(), parts[1].toInt() != 0, parts[2].toInt() != 0,
                   parts[3].toInt() != 0, parts[4].toInt() != 0,
                   idx > 5 ? parts[5] : "", idx > 6 ? parts[6] : "",
                   idx > 7 ? parts[7] : "", idx > 8 ? parts[8] : "");
      bleReply("OK:LAYOUT");
    } else {
      bleReply("ERR:LAYOUT");
    }
  } else if (cmd == "FACTORYRESET") {
    bleReply("OK:FACTORYRESET");
    tgEnqueue(TGC_FACTORY_RESET);
  } else if (cmd.startsWith("SCHED:")) {
    // SCHED:dndEn,dndSt,dndEnd,eveScene,eveHr,mornEn,mornHr
    String p[7];
    String rem = cmd.substring(6);
    int idx = 0;
    while (idx < 7) {
      int cm = rem.indexOf(',');
      if (cm < 0) { p[idx++] = rem; break; }
      p[idx++] = rem.substring(0, cm);
      rem = rem.substring(cm + 1);
    }
    if (idx >= 5) {
      ctlSetSchedule(p[0].toInt() != 0, p[1].toInt(), p[2].toInt(),
                     p[3].toInt(), p[4].toInt(),
                     idx > 5 ? p[5].toInt() != 0 : cfgMorningBriefEn,
                     idx > 6 ? p[6].toInt() : cfgMorningHr);
      bleReply("OK:SCHED");
    } else {
      bleReply("ERR:SCHED");
    }
  } else if (cmd.startsWith("QR:")) {
    startCustomQr(cmd.substring(3));
    bleReply("OK:QR");
  } else if (cmd.startsWith("PL:")) {
    String arg = cmd.substring(3);
    int col = arg.indexOf(':');
    bool on = (col >= 0 ? arg.substring(0, col) : arg).toInt() != 0;
    String spec = (col >= 0) ? arg.substring(col + 1) : "";
    ctlStartPlaylist(on, spec);
    bleReply("OK:PL");
  } else if (cmd.startsWith("STICKY:")) {
    String arg = cmd.substring(7);
    int bar = arg.indexOf('|');
    if (bar >= 0) {
      int st = arg.substring(0, bar).toInt();
      ctlSetSticky(arg.substring(bar + 1), st, false, false);
    } else {
      ctlSetSticky(arg, -1, false, false);
    }
    bleReply("OK:STICKY");
  } else {
    bleReply("ERR:UNKNOWN");
  }
}

void loopBle() {
  if (bleRxQueue.isEmpty()) return;
  String batch;
  portENTER_CRITICAL(&bleMux);
  batch = bleRxQueue;
  bleRxQueue = "";
  portEXIT_CRITICAL(&bleMux);

  int start = 0;
  while (start < (int)batch.length()) {
    int nl = batch.indexOf('\n', start);
    if (nl < 0) nl = batch.length();
    processBleCmd(batch.substring(start, nl));
    start = nl + 1;
  }
}
