/* DigiFrame — WiFi connect, setup-hotspot fallback, auto-reconnect & custom hostname */
#pragma once
#include <DNSServer.h>

DNSServer dnsServer;
uint32_t  lastStaRetryAt = 0;
uint32_t  wifiDownSince  = 0;

static const char* wifiReasonStr(uint8_t r) {
  switch (r) {
    case 2:   return " (auth expired)";
    case 8:   return " (left network)";
    case 15:  return " (handshake timeout - wrong password?)";
    case 200: return " (beacon timeout - weak signal?)";
    case 201: return " (network not found - 2.4 GHz? channel 12/13? in range?)";
    case 202: return " (auth failed - wrong password?)";
    case 203: return " (association failed - channel busy? try disconnecting phone from hotspot)";
    case 204: return " (handshake timeout - wrong password?)";
    default:  return "";
  }
}

void wifiApplyHostname() {
  String slug = deviceHostnameSlug();
  WiFi.setHostname(slug.c_str());
}

void wifiRestartMdns() {
  String slug = deviceHostnameSlug();
  MDNS.end();
  if (MDNS.begin(slug.c_str())) {
    MDNS.addService("http", "tcp", 80);
    MDNS.addService("https", "tcp", 443);
    logLine("mDNS: http://" + slug + ".local");
  }
}

void wifiEventsInit() {
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
    static uint8_t  lastReason = 0;
    static uint32_t lastLogAt  = 0;
    uint8_t r = info.wifi_sta_disconnected.reason;
    if (r == lastReason && millis() - lastLogAt < 30000) return;
    lastReason = r; lastLogAt = millis();
    logLine("WiFi fail: reason " + String(r) + wifiReasonStr(r));
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
    const auto &c = info.wifi_sta_connected;
    memset(&wifiLearned, 0, sizeof(wifiLearned));
    memcpy(wifiLearned.ssid, c.ssid, min((size_t)c.ssid_len, sizeof(wifiLearned.ssid) - 1));
    memcpy(wifiLearned.bssid, c.bssid, 6);
    wifiLearned.ch   = c.channel;
    wifiLearnedDirty = true;
  }, ARDUINO_EVENT_WIFI_STA_CONNECTED);

  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t) {
    wifiGotIpDirty = true;
  }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
}

static int wifiVisibleNets(int sc, int8_t *net, int16_t *scan) {
  int m = 0;
  for (int i = 0; i < numKnownNets; i++) {
    int best = -1;
    for (int j = 0; j < sc; j++)
      if (WiFi.SSID(j) == knownNets[i].ssid && (best < 0 || WiFi.RSSI(j) > WiFi.RSSI(best)))
        best = j;
    if (best < 0) continue;
    int k = m++;
    while (k > 0 && WiFi.RSSI(scan[k - 1]) < WiFi.RSSI(best)) {
      net[k] = net[k - 1]; scan[k] = scan[k - 1]; k--;
    }
    net[k] = i; scan[k] = best;
  }
  return m;
}

struct WifiPick { char ssid[33]; uint8_t bssid[6]; uint8_t ch; int8_t rssi; };

static bool wifiPickBest(int sc, WifiPick &p) {
  int8_t net[WIFI_SAVED_MAX]; int16_t scan[WIFI_SAVED_MAX];
  if (!wifiVisibleNets(sc, net, scan)) return false;
  strlcpy(p.ssid, knownNets[net[0]].ssid, sizeof(p.ssid));
  memcpy(p.bssid, WiFi.BSSID(scan[0]), 6);
  p.ch   = WiFi.channel(scan[0]);
  p.rssi = WiFi.RSSI(scan[0]);
  return true;
}

static bool wifiBeginSsid(const char *ssid, uint8_t ch = 0, const uint8_t *bssid = nullptr) {
  int i = netsFind(knownNets, numKnownNets, ssid);
  if (i < 0) return false;
  wifiApplyHostname();
  WiFi.begin(knownNets[i].ssid, knownNets[i].pass, ch, bssid);
  return true;
}

void startPortal() {
  if (portalActive) return;
  closeGif();
  WiFi.mode(WIFI_AP_STA);
  wifiApplyHostname();
  String apName = (cfgDeviceName.length() && cfgDeviceName != "DigiFrame")
                  ? (cfgDeviceName + " Setup") : String(AP_SSID);
  if (apName.length() > 31) apName = apName.substring(0, 31);
  WiFi.softAP(apName.c_str(), AP_PASS);
  dnsServer.start(53, "*", WiFi.softAPIP());
  portalActive   = true;
  qrLastText     = "";
  mode           = MODE_SETUP;
  dma->setBrightness8(150);
  lastStaRetryAt = millis();
  logLine("PORTAL up: AP '" + apName + "' pass '" AP_PASS "' -> http://192.168.4.1");
}

void stopPortal() {
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  wifiApplyHostname();
  portalActive = false;
  wifiRestartMdns();
  dma->setBrightness8(userBrightness);
  if (mode == MODE_SETUP) mode = panelTrial ? MODE_PANELTEST : MODE_CLOCK;
  logLine("PORTAL down — WiFi OK, IP " + WiFi.localIP().toString());
  applyTimezone();
}

static bool wifiWait(uint32_t ms) {
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < ms) delay(100);
  return WiFi.status() == WL_CONNECTED;
}
bool wifiConnect(uint32_t timeoutMs) {
  static bool evReg = false;
  if (!evReg) { evReg = true; wifiEventsInit(); }
  WiFi.mode(WIFI_STA);
  wifiApplyHostname();
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  if (!numKnownNets) { logLine("WiFi: no saved networks"); return false; }
  uint32_t t0 = millis();

  const KnownNet &k0 = knownNets[0];
  if (netHasBssid(k0)) {
    WiFi.begin(k0.ssid, k0.pass, k0.ch, k0.bssid);
    if (wifiWait(WIFI_FAST_MS)) {
      logLine("WiFi: '" + String(k0.ssid) + "' fast reconnect in " + String(millis() - t0) + " ms");
      return true;
    }
    WiFi.disconnect();
  }

  int sc = WiFi.scanNetworks(false, true);
  int8_t net[WIFI_SAVED_MAX]; int16_t scan[WIFI_SAVED_MAX];
  int m = sc > 0 ? wifiVisibleNets(sc, net, scan) : 0;
  WifiPick picks[WIFI_SAVED_MAX];
  for (int i = 0; i < m; i++) {
    strlcpy(picks[i].ssid, knownNets[net[i]].ssid, sizeof(picks[i].ssid));
    memcpy(picks[i].bssid, WiFi.BSSID(scan[i]), 6);
    picks[i].ch   = WiFi.channel(scan[i]);
    picks[i].rssi = WiFi.RSSI(scan[i]);
  }
  WiFi.scanDelete();
  logLine("WiFi: " + String(m) + " of " + String(numKnownNets) + " saved networks visible");
  for (int i = 0; i < m; i++) {
    uint32_t used = millis() - t0;
    if (used + 2000 > timeoutMs) break;
    wifiBeginSsid(picks[i].ssid, picks[i].ch, picks[i].bssid);
    if (wifiWait((timeoutMs - used) / (m - i))) {
      logLine("WiFi: '" + String(picks[i].ssid) + "' connected in " + String(millis() - t0) + " ms");
      return true;
    }
    WiFi.disconnect();
  }

  if (!m && millis() - t0 + 2000 < timeoutMs) {
    wifiApplyHostname();
    WiFi.begin(k0.ssid, k0.pass);
    if (wifiWait(timeoutMs - (millis() - t0))) return true;
  }
  return false;
}

void wifiManagerTick() {
  uint32_t ms = millis();

  if (portalActive) dnsServer.processNextRequest();

  static uint32_t lastHousekeepAt = 0;
  if (ms - lastHousekeepAt < WIFI_TICK_MS) return;
  lastHousekeepAt = ms;

  if (wifiLearnedDirty) {
    wifiLearnedDirty = false;
    KnownNet k = wifiLearned;
    if (netsPromote(knownNets, numKnownNets, k.ssid, k.bssid, k.ch)) {
      saveWifiNets();
      logLine("WiFi: remembered '" + String(k.ssid) + "' on ch " + String(k.ch));
    }
  }
  if (wifiGotIpDirty) {
    wifiGotIpDirty = false;
    if (!portalActive && WiFi.status() == WL_CONNECTED) {
      wifiRestartMdns();
      applyTimezone();
    }
  }

  static uint32_t lastScanAt = 0;
  static WifiPick pick;
  static bool     havePick  = false;
  static uint8_t  rrNext    = 0;

  if (portalActive) {
    if (WiFi.status() == WL_CONNECTED) { stopPortal(); return; }

    int sc = WiFi.scanComplete();
    if (sc >= 0) {
      havePick = wifiPickBest(sc, pick);
      if (havePick) {
        logLine("scan: '" + String(pick.ssid) + "' ch " + String(pick.ch) + ", " +
                String(pick.rssi) + " dBm");
        lastStaRetryAt = ms - 30001;
      } else {
        logLine("scan: no saved network visible (" + String(sc) + " networks seen)");
      }
      WiFi.scanDelete();
    }

    if (wifiRetryNow || ms - lastStaRetryAt > 30000) {
      lastStaRetryAt = ms;
      WiFi.disconnect();
      if (wifiRetryNow && numKnownNets) {
        logLine("portal: scanning & trying WiFi '" + String(knownNets[0].ssid) + "' ...");
        int n = WiFi.scanNetworks(false, true);
        WifiPick p0;
        if (n > 0 && wifiPickBest(n, p0)) {
          WiFi.scanDelete();
          logLine("portal: found '" + String(p0.ssid) + "' on ch " + String(p0.ch) + " (" + String(p0.rssi) + " dBm)");
          wifiBeginSsid(p0.ssid, p0.ch, p0.bssid);
        } else {
          WiFi.scanDelete();
          wifiBeginSsid(knownNets[0].ssid);
        }
      } else if (havePick && wifiBeginSsid(pick.ssid, pick.ch, pick.bssid)) {
        logLine("portal: trying WiFi '" + String(pick.ssid) + "' ...");
      } else if (numKnownNets) {
        if (rrNext >= numKnownNets) rrNext = 0;
        logLine("portal: trying WiFi '" + String(knownNets[rrNext].ssid) + "' ...");
        wifiBeginSsid(knownNets[rrNext++].ssid);
      }
      wifiRetryNow = false;
      havePick     = false;
    } else if (sc == WIFI_SCAN_FAILED && ms - lastScanAt > 60000 &&
               ms - lastStaRetryAt > 10000) {
      lastScanAt = ms;
      WiFi.scanNetworks(true, true);
    }
    return;
  }

  if (wifiRetryNow) {
    wifiRetryNow = false;
    if (!numKnownNets) return;
    logLine("WiFi: switching to '" + String(knownNets[0].ssid) + "'");
    WiFi.disconnect();
    wifiBeginSsid(knownNets[0].ssid);
    wifiDownSince = 0;
    return;
  }

  if (WiFi.status() == WL_CONNECTED) { wifiDownSince = 0; return; }
  if (!wifiDownSince) { wifiDownSince = ms ? ms : 1; return; }
  if (ms - wifiDownSince > (uint32_t)WIFI_FAIL_PORTAL_MIN * 60000UL) { startPortal(); return; }

  if (ms - wifiDownSince < WIFI_ROAM_AFTER_MS || !numKnownNets) return;
  int sc = WiFi.scanComplete();
  if (sc >= 0) {
    if (wifiPickBest(sc, pick) && wifiBeginSsid(pick.ssid, pick.ch, pick.bssid))
      logLine("WiFi: roaming to '" + String(pick.ssid) + "' ch " + String(pick.ch));
    WiFi.scanDelete();
  } else if (sc == WIFI_SCAN_FAILED && ms - lastScanAt > WIFI_ROAM_AFTER_MS) {
    lastScanAt = ms;
    WiFi.scanNetworks(true, true);
  }
}
