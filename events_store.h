/* DigiFrame — special days (/events.json) + persisted config (/config.json) */
#pragma once

struct SpecialDay { String date; String type; String message; };
#define MAX_EVENTS 12
SpecialDay events[MAX_EVENTS];
int numEvents = 0;

void saveEvents() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < numEvents; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["d"] = events[i].date;
    o["t"] = events[i].type;
    o["m"] = events[i].message;
  }
  File f = LittleFS.open("/events.json", "w");
  serializeJson(doc, f);
  f.close();
}

void loadEvents() {
  numEvents = 0;
  if (!LittleFS.exists("/events.json")) return;
  File f = LittleFS.open("/events.json", "r");
  JsonDocument doc;
  if (deserializeJson(doc, f) == DeserializationError::Ok) {
    for (JsonObject o : doc.as<JsonArray>()) {
      if (numEvents >= MAX_EVENTS) break;
      events[numEvents++] = {
        o["d"].as<String>(),
        o["t"].is<const char*>() ? o["t"].as<String>() : String("custom"),
        o["m"].is<const char*>() ? o["m"].as<String>()
          : (o["n"].is<const char*>() ? o["n"].as<String>() : String(""))
      };
    }
  }
  f.close();
}

String todayMMDD() {
  char b[6];
  snprintf(b, sizeof(b), "%02d-%02d", tmNow.tm_mon + 1, tmNow.tm_mday);
  return String(b);
}

bool isSpecialToday() {
  String t = todayMMDD();
  for (int i = 0; i < numEvents; i++)
    if (events[i].date == t) return true;
  return false;
}

SpecialDay *todaysEvent() {
  String t = todayMMDD();
  for (int i = 0; i < numEvents; i++)
    if (events[i].date == t) return &events[i];
  return nullptr;
}

int daysToNextEvent(String &nameOut) {
  if (numEvents == 0) return -1;
  time_t now = time(nullptr);
  for (int d = 0; d < 366; d++) {
    time_t t = now + (time_t)d * 86400;
    struct tm tmp;
    localtime_r(&t, &tmp);
    char b[6];
    snprintf(b, sizeof(b), "%02d-%02d", tmp.tm_mon + 1, tmp.tm_mday);
    for (int i = 0; i < numEvents; i++)
      if (events[i].date == String(b)) { nameOut = events[i].message; return d; }
  }
  return -1;
}

void syncMediaVars() {
  nightRedClock = cfgNightRed;
  twitchWatch   = cfgTwitchUsers;
  ytChannelId   = cfgYtChannels;
  rssFeedUrl    = cfgRssUrl;
  auto applyHex = [](const char *h, uint16_t &dst) {
    if (!h || h[0] != '#' || strlen(h) != 7) return;
    uint32_t v = strtoul(h + 1, nullptr, 16);
    dst = RGB565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
  };
  applyHex(cfgTimeHex, C_TIME);
  applyHex(cfgDateHex, C_DATE);
  applyHex(cfgTempHex, C_TEMP);
  applyHex(cfgAccHex,  C_ACCENT);
}

void saveConfig() {
  syncMediaVars();
  JsonDocument d;
  d["devName"]   = cfgDeviceName;
  d["charMin"]   = charEveryMs / 60000UL;
  d["bright"]    = userBrightness;
  d["ssid"]      = cfgWifiSsid;
  d["pass"]      = cfgWifiPass;
  d["tgToken"]   = botToken;
  d["tgChat"]    = allowedChatId;
  d["lat"]       = cfgLat;
  d["lon"]       = cfgLon;
  d["city"]      = cfgCityName;
  d["autoLoc"]   = cfgAutoLoc;
  d["tz"]        = tzOffsetSec;
  d["tzRule"]    = cfgTzRule;
  d["mqttEn"]    = mqttEnable;
  d["mqttHost"]  = mqttHost;
  d["mqttPort"]  = mqttPort;
  d["mqttUser"]  = mqttUser;
  d["mqttPass"]  = mqttPass;
  d["orient"]    = cfgOrient;
  d["tempF"]     = cfgTempF;
  d["h24"]       = cfg24h;
  d["nightRed"]  = cfgNightRed;
  d["nightDim"]  = cfgNightDim;
  d["nightSt"]   = cfgNightStartHr;
  d["nightEn"]   = cfgNightEndHr;
  d["nightBri"]  = cfgNightBright;
  d["clkStyle"]  = cfgClockStyle;
  d["showSec"]   = cfgShowSecBar;
  d["showPart"]  = cfgShowParticles;
  d["showSpk"]   = cfgShowSpark;
  d["showAqi"]   = cfgShowAqiRot;
  d["cTime"]     = cfgTimeHex;
  d["cDate"]     = cfgDateHex;
  d["cTemp"]     = cfgTempHex;
  d["cAcc"]      = cfgAccHex;
  d["notifTxt"]  = cfgNotifShowText;
  d["notifBar"]  = cfgNotifBar;
  d["castNotif"] = cfgCastNotif;
  d["twitch"]    = cfgTwitchUsers;
  d["yt"]        = cfgYtChannels;
  d["rss"]       = cfgRssUrl;
  d["aurora"]    = cfgAuroraAlert;
  d["iss"]       = cfgIssAlert;
  d["dndEn"]     = cfgDndEn;
  d["dndSt"]     = cfgDndStart;
  d["dndEnd"]    = cfgDndEnd;
  d["eveScene"]  = cfgEveningScene;
  d["eveHr"]     = cfgEveningHr;
  d["mornEn"]    = cfgMorningBriefEn;
  d["mornHr"]    = cfgMorningHr;
  d["giftMsg"]   = cfgGiftWelcome;
  d["giftShown"] = cfgGiftShown;
  d["rocket"]    = cfgRocketAlert;
  d["flight"]    = cfgFlightAlert;
  d["sticky"]    = stickyNote;
  d["streak"]    = stickyStreak;
  d["plSpec"]    = cfgPlaylist;
  File f = LittleFS.open("/config.json", "w");
  serializeJson(d, f);
  f.close();
}

void loadConfig() {
  if (!LittleFS.exists("/config.json")) {
    syncMediaVars();
    return;
  }
  File f = LittleFS.open("/config.json", "r");
  JsonDocument d;
  if (deserializeJson(d, f) == DeserializationError::Ok) {
    if (d["devName"].is<const char*>()) {
      String nm = d["devName"].as<String>();
      nm.trim();
      if (nm.length()) cfgDeviceName = nm;
    }
    if (d["charMin"].is<int>())          charEveryMs    = (uint32_t)d["charMin"].as<int>() * 60000UL;
    if (d["bright"].is<int>())           userBrightness = constrain(d["bright"].as<int>(), 1, 255);
    if (d["ssid"].is<const char*>())     cfgWifiSsid    = d["ssid"].as<String>();
    if (d["pass"].is<const char*>())     cfgWifiPass    = d["pass"].as<String>();
    if (d["tgToken"].is<const char*>())  botToken       = d["tgToken"].as<String>();
    if (d["tgChat"].is<const char*>())   allowedChatId  = d["tgChat"].as<String>();
    if (d["lat"].is<const char*>())      strlcpy(cfgLat, d["lat"], sizeof(cfgLat));
    if (d["lon"].is<const char*>())      strlcpy(cfgLon, d["lon"], sizeof(cfgLon));
    if (d["city"].is<const char*>())     cfgCityName    = d["city"].as<String>();
    if (d["autoLoc"].is<bool>())         cfgAutoLoc     = d["autoLoc"].as<bool>();
    if (d["tz"].is<int>())               tzOffsetSec    = d["tz"].as<int>();
    if (d["tzRule"].is<const char*>())   strlcpy(cfgTzRule, d["tzRule"], sizeof(cfgTzRule));
    if (d["mqttEn"].is<bool>())          mqttEnable     = d["mqttEn"].as<bool>();
    if (d["mqttHost"].is<const char*>()) mqttHost       = d["mqttHost"].as<String>();
    if (d["mqttPort"].is<int>())         mqttPort       = d["mqttPort"].as<int>();
    if (d["mqttUser"].is<const char*>()) mqttUser       = d["mqttUser"].as<String>();
    if (d["mqttPass"].is<const char*>()) mqttPass       = d["mqttPass"].as<String>();
    if (d["orient"].is<int>())           cfgOrient      = constrain(d["orient"].as<int>(), 0, 3);
    if (d["tempF"].is<bool>())           cfgTempF       = d["tempF"].as<bool>();
    if (d["h24"].is<bool>())             cfg24h         = d["h24"].as<bool>();
    if (d["nightRed"].is<bool>())        cfgNightRed    = d["nightRed"].as<bool>();
    if (d["nightDim"].is<bool>())        cfgNightDim    = d["nightDim"].as<bool>();
    if (d["nightSt"].is<int>())          cfgNightStartHr = constrain(d["nightSt"].as<int>(), 0, 23);
    if (d["nightEn"].is<int>())          cfgNightEndHr   = constrain(d["nightEn"].as<int>(), 0, 23);
    if (d["nightBri"].is<int>())         cfgNightBright   = constrain(d["nightBri"].as<int>(), 1, 255);
    if (d["clkStyle"].is<int>())         cfgClockStyle    = (uint8_t)constrain(d["clkStyle"].as<int>(), 0, 3);
    if (d["showSec"].is<bool>())         cfgShowSecBar    = d["showSec"].as<bool>();
    if (d["showPart"].is<bool>())        cfgShowParticles = d["showPart"].as<bool>();
    if (d["showSpk"].is<bool>())         cfgShowSpark     = d["showSpk"].as<bool>();
    if (d["showAqi"].is<bool>())         cfgShowAqiRot    = d["showAqi"].as<bool>();
    if (d["cTime"].is<const char*>())    strlcpy(cfgTimeHex, d["cTime"], sizeof(cfgTimeHex));
    if (d["cDate"].is<const char*>())    strlcpy(cfgDateHex, d["cDate"], sizeof(cfgDateHex));
    if (d["cTemp"].is<const char*>())    strlcpy(cfgTempHex, d["cTemp"], sizeof(cfgTempHex));
    if (d["cAcc"].is<const char*>())     strlcpy(cfgAccHex,  d["cAcc"],  sizeof(cfgAccHex));
    if (d["notifTxt"].is<bool>())        cfgNotifShowText = d["notifTxt"].as<bool>();
    if (d["notifBar"].is<int>())         cfgNotifBar      = (uint8_t)constrain(d["notifBar"].as<int>(), 0, 2);
    if (d["castNotif"].is<int>())        cfgCastNotif     = (uint8_t)constrain(d["castNotif"].as<int>(), 0, 2);
    if (d["twitch"].is<const char*>())   cfgTwitchUsers = d["twitch"].as<String>();
    if (d["yt"].is<const char*>())       cfgYtChannels  = d["yt"].as<String>();
    if (d["rss"].is<const char*>())      cfgRssUrl      = d["rss"].as<String>();
    if (d["aurora"].is<bool>())          cfgAuroraAlert    = d["aurora"].as<bool>();
    if (d["iss"].is<bool>())             cfgIssAlert       = d["iss"].as<bool>();
    if (d["dndEn"].is<bool>())           cfgDndEn          = d["dndEn"].as<bool>();
    if (d["dndSt"].is<int>())            cfgDndStart       = (uint8_t)constrain(d["dndSt"].as<int>(), 0, 23);
    if (d["dndEnd"].is<int>())           cfgDndEnd         = (uint8_t)constrain(d["dndEnd"].as<int>(), 0, 23);
    if (d["eveScene"].is<int>())         cfgEveningScene   = (int8_t)constrain(d["eveScene"].as<int>(), -1, 6);
    if (d["eveHr"].is<int>())            cfgEveningHr      = (uint8_t)constrain(d["eveHr"].as<int>(), 0, 23);
    if (d["mornEn"].is<bool>())          cfgMorningBriefEn = d["mornEn"].as<bool>();
    if (d["mornHr"].is<int>())           cfgMorningHr      = (uint8_t)constrain(d["mornHr"].as<int>(), 0, 23);
    if (d["giftMsg"].is<const char*>())  cfgGiftWelcome    = d["giftMsg"].as<String>();
    if (d["giftShown"].is<bool>())       cfgGiftShown      = d["giftShown"].as<bool>();
    if (d["rocket"].is<bool>())          cfgRocketAlert    = d["rocket"].as<bool>();
    if (d["flight"].is<bool>())          cfgFlightAlert    = d["flight"].as<bool>();
    if (d["sticky"].is<const char*>())   stickyNote        = d["sticky"].as<String>();
    if (d["streak"].is<int>())           stickyStreak      = (uint16_t)max(0, d["streak"].as<int>());
    if (d["plSpec"].is<const char*>())   cfgPlaylist       = d["plSpec"].as<String>();
  }
  f.close();
  syncMediaVars();
}

static int netsFind(const KnownNet *t, uint8_t n, const char *ssid) {
  for (uint8_t i = 0; i < n; i++)
    if (!strcmp(t[i].ssid, ssid)) return i;
  return -1;
}

static void netsToFront(KnownNet *t, uint8_t i) {
  if (!i) return;
  KnownNet k = t[i];
  memmove(&t[1], &t[0], i * sizeof(KnownNet));
  t[0] = k;
}

bool netsUpsertFront(KnownNet *t, uint8_t &n, const char *ssid, const char *pass) {
  if (!ssid || !*ssid || strlen(ssid) > 32 || strlen(pass) > 64) return false;
  int i = netsFind(t, n, ssid);
  if (i < 0) {
    if (n < WIFI_SAVED_MAX) n++;
    i = n - 1;
    memset(&t[i], 0, sizeof(KnownNet));
    strlcpy(t[i].ssid, ssid, sizeof(t[i].ssid));
  }
  strlcpy(t[i].pass, pass, sizeof(t[i].pass));
  netsToFront(t, i);
  return true;
}

bool netsForget(KnownNet *t, uint8_t &n, const char *ssid) {
  int i = netsFind(t, n, ssid);
  if (i < 0) return false;
  memmove(&t[i], &t[i + 1], (n - i - 1) * sizeof(KnownNet));
  n--;
  return true;
}

bool netsPromote(KnownNet *t, uint8_t n, const char *ssid,
                 const uint8_t *bssid, uint8_t ch) {
  int i = netsFind(t, n, ssid);
  if (i < 0) return false;
  bool changed = i != 0 || t[i].ch != ch || memcmp(t[i].bssid, bssid, 6);
  memcpy(t[i].bssid, bssid, 6);
  t[i].ch = ch;
  netsToFront(t, i);
  return changed;
}

static bool netHasBssid(const KnownNet &k) {
  static const uint8_t zero[6] = {0};
  return k.ch && memcmp(k.bssid, zero, 6);
}

static bool netsMirror() {
  String s = numKnownNets ? knownNets[0].ssid : "";
  String p = numKnownNets ? knownNets[0].pass : "";
  if (s == cfgWifiSsid && p == cfgWifiPass) return false;
  cfgWifiSsid = s;
  cfgWifiPass = p;
  return true;
}

void saveWifiNets() {
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  for (uint8_t i = 0; i < numKnownNets; i++) {
    const KnownNet &k = knownNets[i];
    JsonObject o = a.add<JsonObject>();
    o["s"] = k.ssid;
    o["p"] = k.pass;
    char b[13] = "";
    if (netHasBssid(k))
      snprintf(b, sizeof(b), "%02x%02x%02x%02x%02x%02x",
               k.bssid[0], k.bssid[1], k.bssid[2], k.bssid[3], k.bssid[4], k.bssid[5]);
    o["b"] = b;
    o["c"] = k.ch;
  }
  File f = LittleFS.open("/wifi.json", "w");
  serializeJson(d, f);
  f.close();
  if (netsMirror()) saveConfig();
}

void loadWifiNets() {
  numKnownNets = 0;
  if (!LittleFS.exists("/wifi.json")) {
    if (cfgWifiSsid.length() && cfgWifiSsid != "YOUR_WIFI_SSID")
      netsUpsertFront(knownNets, numKnownNets, cfgWifiSsid.c_str(), cfgWifiPass.c_str());
    return;
  }
  File f = LittleFS.open("/wifi.json", "r");
  JsonDocument d;
  if (deserializeJson(d, f) == DeserializationError::Ok) {
    for (JsonObject o : d.as<JsonArray>()) {
      if (numKnownNets >= WIFI_SAVED_MAX) break;
      const char *s = o["s"] | "";
      if (!*s || strlen(s) > 32) continue;
      KnownNet &k = knownNets[numKnownNets++];
      memset(&k, 0, sizeof(k));
      strlcpy(k.ssid, s, sizeof(k.ssid));
      strlcpy(k.pass, o["p"] | "", sizeof(k.pass));
      const char *b = o["b"] | "";
      if (strlen(b) == 12)
        for (int j = 0; j < 6; j++) {
          char h[3] = { b[2 * j], b[2 * j + 1], 0 };
          k.bssid[j] = (uint8_t)strtoul(h, nullptr, 16);
        }
      k.ch = (uint8_t)(o["c"] | 0);
    }
  }
  f.close();
  netsMirror();
}
