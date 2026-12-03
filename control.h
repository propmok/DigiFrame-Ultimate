/* DigiFrame — unified control surface (HTTP, Telegram, MQTT) */
#pragma once

void startCast();
void startCard(const String &title, const String &sub, const String &icon, const String &hexCol, uint32_t sec);
void startArcade(int game);
void startAmbient(int style, bool showClock);
void notifPush(const String &rawId, const String &rawSender, const String &rawText,
               bool barOnly = false, int explicitCount = -1);
void notifClear(const String &rawId);
void triggerTwitchAlert(const String &user, const String &title, const String &gifHint);
extern bool alertGifActive;

bool nightBrightnessOverride = false;

String deviceId() {
  uint64_t mac = ESP.getEfuseMac();
  char buf[8];

  snprintf(buf, sizeof(buf), "%06x", (uint32_t)(mac & 0xFFFFFF));
  return String(buf);
}

void applyNightBrightness() {
  if (!dma) return;
  uint8_t b = userBrightness;
  if (cfgNightDim && tmNow.tm_year > 120) {
    bool isNight = isHourInRange(tmNow.tm_hour, cfgNightStartHr, cfgNightEndHr);
    if (!isNight) {
      nightBrightnessOverride = false;
    } else if (!nightBrightnessOverride && b > cfgNightBright) {
      b = cfgNightBright;
    }
  } else {
    nightBrightnessOverride = false;
  }
  dma->setBrightness8(b);
}

bool ctlPlayGif(const String &rawName) {
  String nm = rawName;
  nm.trim();
  if (!nm.startsWith("/")) nm = "/" + nm;
  if (!openGif(nm, true)) return false;
  mode = MODE_GIF;
  logLine("GIF: " + nm);
  return true;
}

bool ctlDelGif(const String &rawName) {
  String nm = rawName;
  nm.trim();
  if (!nm.startsWith("/")) nm = "/" + nm;
  if (!LittleFS.exists(nm)) return false;
  if (mode == MODE_GIF && currentGifPath == nm) { closeGif(); mode = MODE_CLOCK; }
  return LittleFS.remove(nm);
}
String ctlListGifsJson() {
  JsonDocument d;
  JsonArray arr = d.to<JsonArray>();
  File root = LittleFS.open("/");
  File f = root.openNextFile();
  while (f) {
    String nm = f.name();
    if (nm.startsWith("/")) nm = nm.substring(1);
    if (nm.endsWith(".gif")) {
      JsonObject o = arr.add<JsonObject>();
      o["name"] = nm;
      o["size"] = f.size();
    }
    f = root.openNextFile();
  }
  String out; serializeJson(d, out);
  return out;
}

void ctlSendMsg(const String &txt, bool pinned) {
  scrollText = txt;
  scrollX = PANEL_W;
  msgEndsAt = pinned ? 0 : (millis() + (uint32_t)MSG_MINUTES * 60000UL);
  mode = MODE_MSG;
  logLine(String(pinned ? "PIN: " : "MSG: ") + txt);
}

void ctlStop() {
  alertGifActive = false;
  cardReturnCast = false;
  cardNotifCount = 0;
  if (mode == MODE_PANELTEST) panelRevert("stopped");
  closeGif();
  nightBrightnessOverride = false;
  mode = MODE_CLOCK;
  applyNightBrightness();
}

void ctlCelebrate() {
  startCelebration("custom", "");
}

bool ctlSetDeviceName(const String &nm) {
  String clean = nm;
  clean.trim();
  if (!clean.length()) return false;
  if (clean.length() > 30) clean = clean.substring(0, 30);
  cfgDeviceName = clean;
  saveConfig();
  wifiApplyHostname();
  if (WiFi.status() == WL_CONNECTED) wifiRestartMdns();
  mqttConfigDirty = true;
  logLine("Name set: " + cfgDeviceName + " (" + deviceHostnameSlug() + ".local)");
  return true;
}

void ctlSetFeeds(bool nightRed, const String &tw, const String &yt, const String &rss) {
  cfgNightRed    = nightRed;
  cfgTwitchUsers = tw; cfgTwitchUsers.trim();
  cfgYtChannels  = yt; cfgYtChannels.trim();
  cfgRssUrl      = rss; cfgRssUrl.trim();
  saveConfig();
}

void ctlSetLayout(int style, bool sec, bool part, bool spark, bool aqi,
                  const String &cT, const String &cD, const String &cTmp, const String &cAcc) {
  cfgClockStyle    = (uint8_t)constrain(style, 0, 3);
  cfgShowSecBar    = sec;
  cfgShowParticles = part;
  cfgShowSpark     = spark;
  cfgShowAqiRot    = aqi;
  auto cpHex = [](const String &in, char *dst, size_t sz) {
    if (in.length() == 7 && in[0] == '#') strlcpy(dst, in.c_str(), sz);
  };
  cpHex(cT,   cfgTimeHex, sizeof(cfgTimeHex));
  cpHex(cD,   cfgDateHex, sizeof(cfgDateHex));
  cpHex(cTmp, cfgTempHex, sizeof(cfgTempHex));
  cpHex(cAcc, cfgAccHex,  sizeof(cfgAccHex));
  saveConfig();
}

void ctlSetNotifCfg(bool showText, int barPos, int castMode = -1) {
  cfgNotifShowText = showText;
  cfgNotifBar      = (uint8_t)constrain(barPos, 0, 2);
  if (castMode >= 0) cfgCastNotif = (uint8_t)constrain(castMode, 0, 2);
  if (mode == MODE_CAST) castDirty = true;
  saveConfig();
}
void ctlSetNight(bool dimEn, int startHr, int endHr, int nightBri, bool nightRed) {
  cfgNightDim     = dimEn;
  cfgNightStartHr = (uint8_t)constrain(startHr, 0, 23);
  cfgNightEndHr   = (uint8_t)constrain(endHr, 0, 23);
  cfgNightBright  = (uint8_t)constrain(nightBri, 1, 255);
  cfgNightRed     = nightRed;
  nightBrightnessOverride = false;
  saveConfig();
  applyNightBrightness();
}

void ctlSetBrightness(int v) {
  userBrightness = (uint8_t)constrain(v, 1, 255);
  nightBrightnessOverride = true;
  if (dma) dma->setBrightness8(userBrightness);
  saveConfig();
}

void ctlSetOrient(int rot) {
  cfgOrient = (uint8_t)(rot & 3);
  if (dma) dma->setRotation(cfgOrient);
  saveConfig();
}

void ctlSetTempUnit(bool f) {
  cfgTempF = f;
  saveConfig();
}

void ctlSet24h(bool h24) {
  cfg24h = h24;
  saveConfig();
}

void ctlSetInterval(int mins) {
  charEveryMs = (mins <= 0) ? 0 : (uint32_t)mins * 60000UL;
  saveConfig();
}

String ctlListEventsJson() {
  JsonDocument d;
  JsonArray arr = d.to<JsonArray>();
  for (int i = 0; i < numEvents; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["date"] = events[i].date;
    o["type"] = events[i].type;
    o["message"] = events[i].message;
  }
  String out; serializeJson(d, out);
  return out;
}

bool ctlAddEvent(const String &date, const String &type, const String &msg) {
  for (int i = 0; i < numEvents; i++) {
    if (events[i].date == date) {
      events[i].type = type;
      events[i].message = msg;
      saveEvents();
      return true;
    }
  }
  if (numEvents >= MAX_EVENTS) return false;
  events[numEvents++] = { date, type, msg };
  saveEvents();
  return true;
}

bool ctlDelEvent(const String &date) {
  for (int i = 0; i < numEvents; i++) {
    if (events[i].date == date) {
      for (int j = i; j < numEvents - 1; j++) events[j] = events[j + 1];
      numEvents--;
      saveEvents();
      return true;
    }
  }
  return false;
}
bool ctlSetLoc(const String &la, const String &lo, bool fromAuto = false) {
  if (!la.length() || !lo.length()) return false;
  strlcpy(cfgLat, la.c_str(), sizeof(cfgLat));
  strlcpy(cfgLon, lo.c_str(), sizeof(cfgLon));
  if (!fromAuto) cfgAutoLoc = false;
  saveConfig();
  weatherNow = true;
  return true;
}

bool ctlSetManualTime(const String &dateStr, const String &timeStr) {
  int Y = 0, M = 0, D = 0, h = 0, m = 0;
  if (sscanf(dateStr.c_str(), "%d-%d-%d", &Y, &M, &D) != 3) return false;
  if (sscanf(timeStr.c_str(), "%d:%d", &h, &m) < 2) return false;
  if (Y < 2020 || M < 1 || M > 12 || D < 1 || D > 31 || h < 0 || h > 23 || m < 0 || m > 59) return false;
  struct tm t = {};
  t.tm_year = Y - 1900;
  t.tm_mon  = M - 1;
  t.tm_mday = D;
  t.tm_hour = h;
  t.tm_min  = m;
  t.tm_sec  = 0;
  t.tm_isdst = -1;
  time_t epoch = mktime(&t);
  if (epoch <= 0) return false;
  struct timeval tv = { .tv_sec = epoch, .tv_usec = 0 };
  settimeofday(&tv, nullptr);
  localtime_r(&epoch, &tmNow);
  logLine("Manual time set: " + dateStr + " " + timeStr);
  return true;
}

bool ctlSetTzRule(const String &rule) {
  strlcpy(cfgTzRule, rule.c_str(), sizeof(cfgTzRule));
  saveConfig();
  applyTimezone();
  return true;
}

void ctlSetTz(int sec) {
  tzOffsetSec  = sec;
  cfgTzRule[0] = '\0';
  saveConfig();
  applyTimezone();
}

void ctlSetTg(const String &tok, const String &chat) {
  if (tok.length())  { botToken = tok; tgTokenDirty = true; }
  if (chat.length()) { allowedChatId = chat; }
  saveConfig();
}

void ctlTgTest() {
  if (botToken.length() && allowedChatId.length()) {
    bot.sendMessage(allowedChatId, "✅ " + cfgDeviceName + " test message!");
  }
}

void ctlSetMqtt(bool en, const String &h, int p, const String &u, const String &w) {
  mqttEnable = en;
  if (h.length()) mqttHost = h;
  if (p > 0)      mqttPort = p;
  mqttUser = u;
  if (w.length()) mqttPass = w;
  mqttConfigDirty = true;
  saveConfig();
}
bool ctlSetWifi(const String &ssid, const String &pass) {
  if (!ssid.length()) return false;
  cfgWifiSsid = ssid;
  cfgWifiPass = pass;

  int idx = -1;
  for (uint8_t i = 0; i < numKnownNets; i++) {
    if (strcmp(knownNets[i].ssid, ssid.c_str()) == 0) { idx = i; break; }
  }
  if (idx < 0) {
    if (numKnownNets < WIFI_SAVED_MAX) numKnownNets++;
    idx = numKnownNets - 1;
  }
  for (int j = idx; j > 0; j--) knownNets[j] = knownNets[j - 1];
  memset(&knownNets[0], 0, sizeof(knownNets[0]));
  strlcpy(knownNets[0].ssid, ssid.c_str(), sizeof(knownNets[0].ssid));
  strlcpy(knownNets[0].pass, pass.c_str(), sizeof(knownNets[0].pass));

  saveWifiNets();
  logLine("WiFi saved: '" + ssid + "' (" + String(numKnownNets) + " total) — connecting...");
  wifiRetryNow = true;
  return true;
}

String ctlWifiNetsJson() {
  JsonDocument d;
  JsonArray arr = d.to<JsonArray>();
  for (uint8_t i = 0; i < numKnownNets; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["ssid"] = knownNets[i].ssid;
    o["cur"]  = (WiFi.status() == WL_CONNECTED && WiFi.SSID() == knownNets[i].ssid);
  }
  String out; serializeJson(d, out);
  return out;
}

bool ctlForgetWifi(const String &ssid) {
  for (uint8_t i = 0; i < numKnownNets; i++) {
    if (strcmp(knownNets[i].ssid, ssid.c_str()) == 0) {
      for (uint8_t j = i; j + 1 < numKnownNets; j++) knownNets[j] = knownNets[j + 1];
      numKnownNets--;
      saveWifiNets();
      return true;
    }
  }
  return false;
}

String ctlLogsText() {
  String out;
  if (!logBuf) return out;
  if (logMutex) xSemaphoreTake(logMutex, portMAX_DELAY);
  for (int i = 0; i < LOG_LINES; i++) {
    int idx = (logHead + i) % LOG_LINES;
    if (logBuf[idx][0]) { out += logBuf[idx]; out += "\n"; }
  }
  if (logMutex) xSemaphoreGive(logMutex);
  return out;
}

String ctlUpdateStart(const String &u, const String &t, uint32_t sz) {
  if (updBusy) return "update already running";
  if (!u.length()) return "missing url";
  strlcpy(updUrl, u.c_str(), sizeof(updUrl));
  strlcpy(updTag, t.c_str(), sizeof(updTag));
  updSize = sz;
  updErr[0] = '\0';
  updInstallNow = true;
  return "";
}

String ctlPanelJson() {
  JsonDocument doc;
  JsonArray names = doc["names"].to<JsonArray>();
  for (int i = 0; i < PANEL_PIN_COUNT; i++) names.add(PANEL_PIN_NAMES[i]);
  JsonArray drvs = doc["drivers"].to<JsonArray>();
  for (size_t i = 0; i < PANEL_DRIVER_COUNT; i++) drvs.add(PANEL_DRIVERS[i]);
  JsonArray gpios = doc["gpios"].to<JsonArray>();
  for (uint8_t g : PANEL_GPIO_OK) gpios.add(g);
  panelCfgToJson(panelActive, doc["active"].to<JsonObject>());
  panelCfgToJson(panelDefaults(), doc["defaults"].to<JsonObject>());
  String out; serializeJson(doc, out);
  return out;
}

String ctlPanelDefaults()         { return panelApply(panelDefaults()); }
bool   ctlPanelKeep()             { return panelKeep(); }
void   ctlPanelRevert()           { panelRevert("user reverted"); }
String ctlPanelApplyJson(const String &body) {
  JsonDocument d;
  if (deserializeJson(d, body) != DeserializationError::Ok) return "bad JSON";
  PanelCfg c = panelActive;
  String err = panelCfgFromJson(d.as<JsonVariantConst>(), c);
  if (err.length()) return err;
  return panelApply(c);
}
String ctlStatusJson() {
  JsonDocument d;
  d["fw"]             = FW_VERSION;
  d["devName"]        = cfgDeviceName;
  d["slug"]           = deviceHostnameSlug();
  d["nightRed"]       = cfgNightRed;
  d["nightDim"]       = cfgNightDim;
  d["nightStart"]     = cfgNightStartHr;
  d["nightEnd"]       = cfgNightEndHr;
  d["nightBright"]    = cfgNightBright;
  d["clkStyle"]       = cfgClockStyle;
  d["showSec"]        = cfgShowSecBar;
  d["showPart"]       = cfgShowParticles;
  d["showSpk"]        = cfgShowSpark;
  d["showAqi"]        = cfgShowAqiRot;
  d["cTime"]          = cfgTimeHex;
  d["cDate"]          = cfgDateHex;
  d["cTemp"]          = cfgTempHex;
  d["cAcc"]           = cfgAccHex;
  d["notifTxt"]       = cfgNotifShowText;
  d["notifBar"]       = cfgNotifBar;
  d["castNotif"]      = cfgCastNotif;
  d["notifCnt"]       = notifActiveCount();
  d["twitch"]         = cfgTwitchUsers;
  d["yt"]             = cfgYtChannels;
  d["rss"]            = cfgRssUrl;
  d["updRepo"]        = UPDATE_REPO;
  d["updAsset"]       = UPDATE_ASSET_SUFFIX;
  d["updBusy"]        = updBusy;
  d["updErr"]         = updErr;
  d["mode"]           = (int)mode;
  d["bright"]         = userBrightness;
  d["orient"]         = cfgOrient;
  d["tempF"]          = cfgTempF;
  d["h24"]            = cfg24h;
  d["ssid"]           = numKnownNets ? knownNets[0].ssid : "";
  d["wifiSt"]         = portalActive ? "ap" : (WiFi.status() == WL_CONNECTED ? "up" : "down");
  d["ip"]             = WiFi.localIP().toString();
  d["heap"]           = ESP.getFreeHeap() / 1024;
  d["lat"]            = cfgLat;
  d["lon"]            = cfgLon;
  d["autoLoc"]        = cfgAutoLoc;
  d["tz"]             = tzOffsetSec;
  d["tzRule"]         = cfgTzRule;
  d["utcNow"]         = currentUtcOffsetSec();
  d["token"]          = botToken.length() > 8 ? (botToken.substring(0, 6) + "…") : "";
  d["chat"]           = allowedChatId;
  d["mqttEn"]         = mqttEnable;
  d["mqttHost"]       = mqttHost;
  d["mqttPort"]       = mqttPort;
  d["mqttUser"]       = mqttUser;
  d["panelTrial"]     = panelTrial;
  d["panelTrialLeft"] = panelTrialLeftSec();
  String out; serializeJson(d, out);
  return out;
}
void processTgQueue() {
  if (!tgReqReady || !tgReqMutex) return;
  xSemaphoreTake(tgReqMutex, portMAX_DELAY);
  TgRequest r = tgReq;
  tgReqReady = false;
  xSemaphoreGive(tgReqMutex);

  switch (r.cmd) {
    case TGC_PLAY_GIF:   ctlPlayGif(r.strArg); break;
    case TGC_DEL_GIF:    ctlDelGif(r.strArg); break;
    case TGC_MSG:        ctlSendMsg(r.strArg, false); break;
    case TGC_PIN:        ctlSendMsg(r.strArg, true); break;
    case TGC_STOP:       ctlStop(); break;
    case TGC_CELEBRATE:  ctlCelebrate(); break;
    case TGC_BRIGHTNESS: ctlSetBrightness(r.intArg); break;
    case TGC_TEST:       startTest(r.strArg); break;
    case TGC_ORIENT:     ctlSetOrient(r.intArg); break;
    case TGC_TEMPUNIT:   ctlSetTempUnit(r.intArg != 0); break;
    case TGC_CLOCK24:    ctlSet24h(r.intArg != 0); break;
    case TGC_INTERVAL:   ctlSetInterval(r.intArg); break;
    case TGC_ADD_EVENT: {
      int p1 = r.strArg.indexOf('|');
      int p2 = (p1 >= 0) ? r.strArg.indexOf('|', p1 + 1) : -1;
      if (p1 > 0) {
        String dt = r.strArg.substring(0, p1);
        String tp = (p2 >= 0) ? r.strArg.substring(p1 + 1, p2) : "custom";
        String ms = (p2 >= 0) ? r.strArg.substring(p2 + 1) : r.strArg.substring(p1 + 1);
        dt.trim(); tp.trim(); ms.trim();
        ctlAddEvent(dt, tp, ms);
      }
      break;
    }
    case TGC_DEL_EVENT:  ctlDelEvent(r.strArg); break;
    case TGC_ARCADE:     startArcade(r.intArg); break;
    case TGC_AMBIENT:    startAmbient(r.intArg, true); break;
    case TGC_CARD: {
      int p1 = r.strArg.indexOf('|');
      int p2 = (p1 >= 0) ? r.strArg.indexOf('|', p1 + 1) : -1;
      String t = (p1 >= 0) ? r.strArg.substring(0, p1) : r.strArg;
      String s = (p1 >= 0) ? ((p2 >= 0) ? r.strArg.substring(p1 + 1, p2) : r.strArg.substring(p1 + 1)) : "";
      String ic = (p2 >= 0) ? r.strArg.substring(p2 + 1) : "star";
      String col = r.colorArg.length() ? r.colorArg : String("#64dcff");
      t.trim(); s.trim(); ic.trim();
      startCard(t, s, ic, col, r.durArg);
      break;
    }
    case TGC_CAST_CLEAR: startCast(); break;
    case TGC_AUTOLOC: {
      int comma = r.strArg.indexOf(',');
      if (comma > 0) {
        String la = r.strArg.substring(0, comma);
        String lo = r.strArg.substring(comma + 1);
        if (abs(r.intArg - currentUtcOffsetSec()) > 1800) {
          tzOffsetSec = r.intArg;
          cfgTzRule[0] = '\0';
          applyTimezone();
        }
        ctlSetLoc(la, lo, true);
        String msg = "Auto-loc: ";
        if (r.colorArg.length()) msg += r.colorArg + " ";
        msg += "(" + la + ", " + lo + ")";
        logLine(msg);
      }
      break;
    }
    case TGC_TWITCH_ALERT: {
      int p1 = r.strArg.indexOf('|');
      int p2 = (p1 >= 0) ? r.strArg.indexOf('|', p1 + 1) : -1;
      String u = (p1 >= 0) ? r.strArg.substring(0, p1) : r.strArg;
      String t = (p1 >= 0) ? ((p2 >= 0) ? r.strArg.substring(p1 + 1, p2) : r.strArg.substring(p1 + 1)) : "";
      String g = (p2 >= 0) ? r.strArg.substring(p2 + 1) : "";
      triggerTwitchAlert(u, t, g);
      break;
    }
    case TGC_NOTIF: {
      int p1 = r.strArg.indexOf('|');
      int p2 = (p1 >= 0) ? r.strArg.indexOf('|', p1 + 1) : -1;
      String id  = (p1 >= 0) ? r.strArg.substring(0, p1) : "";
      String snd = (p1 >= 0) ? ((p2 >= 0) ? r.strArg.substring(p1 + 1, p2) : r.strArg.substring(p1 + 1)) : r.strArg;
      String txt = (p2 >= 0) ? r.strArg.substring(p2 + 1) : "";
      notifPush(id, snd, txt);
      break;
    }
    case TGC_NOTIF_CLEAR: notifClear(r.strArg); break;
    case TGC_CAST_NOTIF:  ctlSetNotifCfg(cfgNotifShowText, cfgNotifBar, r.intArg); break;
    case TGC_REBOOT:     delay(250); ESP.restart(); break;
    default: break;
  }
}
