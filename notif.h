/* DigiFrame — Contact Picture Badges, Privacy Notifications, Clock Notif Bar & Alert Chains */
#pragma once

#define BADGE_DIM         24
#define BADGE_MINI        8
#define BADGE_BYTES       (BADGE_DIM * BADGE_DIM * 2)
#define BADGE_MINI_BYTES  (BADGE_MINI * BADGE_MINI * 2)
#define MAX_BADGES        12
#define MAX_ACTIVE_NOTIFS 6

struct ContactBadge {
  bool     used = false;
  char     id[20] = "";
  char     name[24] = "";
  char     hex[8] = "#64dcff";
  uint16_t color565 = 0x07FF;
  uint16_t *img24 = nullptr;
  uint16_t *img8  = nullptr;
};

struct ActiveNotif {
  bool     active = false;
  char     id[20] = "";
  char     sender[24] = "";
  char     text[96] = "";
  uint16_t color565 = 0x07FF;
  int8_t   badgeIdx = -1;
  uint16_t count = 1;
  uint32_t atMs = 0;
};

static ContactBadge *badges = nullptr;
static ActiveNotif  *activeNotifs = nullptr;

// Deferred GIF -> Status Card alert chain (used by Twitch live GIF alerts)
bool     alertGifActive = false;
uint32_t alertGifEndsAt = 0;
String   queuedCardTitle = "";
String   queuedCardSub   = "";
String   queuedCardIcon  = "star";
String   queuedCardCol   = "#9146ff";
uint32_t queuedCardSec   = 12;

static String sanitizeBadgeId(const String &raw) {
  String out;
  for (size_t i = 0; i < raw.length() && out.length() < 18; i++) {
    char c = tolower((unsigned char)raw[i]);
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-') out += c;
  }
  return out;
}

static uint16_t hexTo565(const char *hex, uint16_t fallback = 0x07FF) {
  if (!hex) return fallback;
  String s(hex);
  if (s.startsWith("#")) s = s.substring(1);
  if (s.length() != 6) return fallback;
  uint32_t v = strtoul(s.c_str(), nullptr, 16);
  return RGB565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

static void buildMiniBadge(const uint16_t *src24, uint16_t *dst8) {
  if (!src24 || !dst8) return;
  for (int y = 0; y < BADGE_MINI; y++) {
    int sy = y * 3 + 1;
    for (int x = 0; x < BADGE_MINI; x++) {
      dst8[y * BADGE_MINI + x] = src24[sy * BADGE_DIM + (x * 3 + 1)];
    }
  }
}

static int findBadgeIdx(const char *id) {
  if (!badges || !id || !*id) return -1;
  String clean = sanitizeBadgeId(id);
  for (int i = 0; i < MAX_BADGES; i++) {
    if (badges[i].used && clean.equals(badges[i].id)) return i;
  }
  return -1;
}

static void saveBadgesMeta() {
  if (!badges) return;
  JsonDocument doc(&psramJsonAlloc);
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < MAX_BADGES; i++) {
    if (!badges[i].used) continue;
    JsonObject o = arr.add<JsonObject>();
    o["id"]   = badges[i].id;
    o["name"] = badges[i].name;
    o["hex"]  = badges[i].hex;
    o["img"]  = (badges[i].img24 != nullptr);
  }
  File f = LittleFS.open("/badges.json", "w");
  if (f) { serializeJson(doc, f); f.close(); }
}

void notifInit() {
  if (!badges) {
    badges = (ContactBadge *)heap_caps_calloc(MAX_BADGES, sizeof(ContactBadge), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!badges) badges = (ContactBadge *)calloc(MAX_BADGES, sizeof(ContactBadge));
  }
  if (!activeNotifs) {
    activeNotifs = (ActiveNotif *)heap_caps_calloc(MAX_ACTIVE_NOTIFS, sizeof(ActiveNotif), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!activeNotifs) activeNotifs = (ActiveNotif *)calloc(MAX_ACTIVE_NOTIFS, sizeof(ActiveNotif));
  }
  if (!badges || !LittleFS.exists("/badges.json")) return;
  File f = LittleFS.open("/badges.json", "r");
  if (!f) return;
  JsonDocument doc(&psramJsonAlloc);
  if (deserializeJson(doc, f) == DeserializationError::Ok) {
    int idx = 0;
    for (JsonObject o : doc.as<JsonArray>()) {
      if (idx >= MAX_BADGES) break;
      String id = sanitizeBadgeId(o["id"] | "");
      if (!id.length()) continue;
      ContactBadge &b = badges[idx];
      b.used = true;
      strlcpy(b.id, id.c_str(), sizeof(b.id));
      strlcpy(b.name, o["name"] | id.c_str(), sizeof(b.name));
      strlcpy(b.hex, o["hex"] | "#64dcff", sizeof(b.hex));
      b.color565 = hexTo565(b.hex, 0x07FF);
      String p = "/b_" + id + ".565";
      if ((o["img"] | false) && LittleFS.exists(p)) {
        File bf = LittleFS.open(p, "r");
        if (bf && bf.size() == BADGE_BYTES) {
          b.img24 = (uint16_t *)heap_caps_malloc(BADGE_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
          if (!b.img24) b.img24 = (uint16_t *)malloc(BADGE_BYTES);
          b.img8 = (uint16_t *)heap_caps_malloc(BADGE_MINI_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
          if (!b.img8) b.img8 = (uint16_t *)malloc(BADGE_MINI_BYTES);
          if (b.img24 && b.img8 && bf.read((uint8_t *)b.img24, BADGE_BYTES) == BADGE_BYTES) {
            buildMiniBadge(b.img24, b.img8);
          } else {
            free(b.img24); b.img24 = nullptr;
            free(b.img8);  b.img8  = nullptr;
          }
        }
        if (bf) bf.close();
      }
      idx++;
    }
  }
  f.close();
}

bool notifSaveBadge(const String &rawId, const String &name, const String &hexCol,
                    const uint8_t *rgb565Data, size_t dataLen) {
  if (!badges) return false;
  String id = sanitizeBadgeId(rawId);
  if (!id.length()) return false;
  int idx = findBadgeIdx(id.c_str());
  if (idx < 0) {
    for (int i = 0; i < MAX_BADGES; i++) if (!badges[i].used) { idx = i; break; }
  }
  if (idx < 0) return false;

  ContactBadge &b = badges[idx];
  b.used = true;
  strlcpy(b.id, id.c_str(), sizeof(b.id));
  String nm = name.length() ? name : id;
  strlcpy(b.name, nm.c_str(), sizeof(b.name));
  String hx = hexCol.length() == 7 ? hexCol : String("#64dcff");
  strlcpy(b.hex, hx.c_str(), sizeof(b.hex));
  b.color565 = hexTo565(b.hex, 0x07FF);

  if (rgb565Data && dataLen == BADGE_BYTES) {
    if (!b.img24) b.img24 = (uint16_t *)heap_caps_malloc(BADGE_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!b.img24) b.img24 = (uint16_t *)malloc(BADGE_BYTES);
    if (!b.img8)  b.img8  = (uint16_t *)heap_caps_malloc(BADGE_MINI_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!b.img8)  b.img8  = (uint16_t *)malloc(BADGE_MINI_BYTES);
    if (b.img24 && b.img8) {
      memcpy(b.img24, rgb565Data, BADGE_BYTES);
      buildMiniBadge(b.img24, b.img8);
      File bf = LittleFS.open("/b_" + id + ".565", "w");
      if (bf) { bf.write((const uint8_t *)b.img24, BADGE_BYTES); bf.close(); }
    }
  }
  saveBadgesMeta();
  logLine("Badge saved: " + id + " (" + nm + ")");
  return true;
}

bool notifDelBadge(const String &rawId) {
  if (!badges) return false;
  int idx = findBadgeIdx(rawId.c_str());
  if (idx < 0) return false;
  String path = "/b_" + String(badges[idx].id) + ".565";
  if (LittleFS.exists(path)) LittleFS.remove(path);
  if (cardBadgeImg == badges[idx].img24) cardBadgeImg = nullptr;
  free(badges[idx].img24); badges[idx].img24 = nullptr;
  free(badges[idx].img8);  badges[idx].img8  = nullptr;
  badges[idx].used = false;
  if (activeNotifs) {
    for (int i = 0; i < MAX_ACTIVE_NOTIFS; i++) {
      if (activeNotifs[i].active && activeNotifs[i].badgeIdx == idx) activeNotifs[i].badgeIdx = -1;
    }
  }
  saveBadgesMeta();
  return true;
}

String notifBadgesJson() {
  JsonDocument doc(&psramJsonAlloc);
  JsonArray arr = doc.to<JsonArray>();
  if (badges) {
    for (int i = 0; i < MAX_BADGES; i++) {
      if (!badges[i].used) continue;
      JsonObject o = arr.add<JsonObject>();
      o["id"]   = badges[i].id;
      o["name"] = badges[i].name;
      o["hex"]  = badges[i].hex;
      o["img"]  = (badges[i].img24 != nullptr);
    }
  }
  String out; serializeJson(doc, out);
  return out;
}

void notifClear(const String &rawId = "") {
  if (!activeNotifs) return;
  String id = sanitizeBadgeId(rawId);
  for (int i = 0; i < MAX_ACTIVE_NOTIFS; i++) {
    if (!activeNotifs[i].active) continue;
    if (!id.length() || id.equals(activeNotifs[i].id)) activeNotifs[i].active = false;
  }
  if (mode == MODE_CAST) castDirty = true;
}

void notifPush(const String &rawId, const String &rawSender, const String &rawText,
               bool barOnly, int explicitCount) {
  if (explicitCount == 0) { notifClear(rawId); return; }

  String id = sanitizeBadgeId(rawId);
  int bIdx = findBadgeIdx(id.c_str());
  String sender = rawSender.length() ? rawSender : ((bIdx >= 0) ? String(badges[bIdx].name) : (id.length() ? id : String("ALERT")));
  String hexCol = (bIdx >= 0) ? String(badges[bIdx].hex) : String("#64dcff");
  uint16_t col565 = (bIdx >= 0) ? badges[bIdx].color565 : 0x07FF;

  uint16_t nCount = (explicitCount > 0) ? (uint16_t)min(explicitCount, 999) : 1;
  if (activeNotifs) {
    int slot = -1;
    bool existing = false;
    for (int i = 0; i < MAX_ACTIVE_NOTIFS; i++) {
      if (activeNotifs[i].active && id.length() && id.equals(activeNotifs[i].id)) {
        slot = i; existing = true; break;
      }
    }
    if (slot < 0) {
      for (int i = 0; i < MAX_ACTIVE_NOTIFS; i++) {
        if (!activeNotifs[i].active) { slot = i; break; }
      }
    }
    if (slot < 0) {
      for (int i = 0; i < MAX_ACTIVE_NOTIFS - 1; i++) activeNotifs[i] = activeNotifs[i + 1];
      slot = MAX_ACTIVE_NOTIFS - 1;
    }
    ActiveNotif &n = activeNotifs[slot];
    if (explicitCount > 0) n.count = (uint16_t)min(explicitCount, 999);
    else if (existing && n.active) n.count = (uint16_t)min((int)n.count + 1, 999);
    else n.count = 1;
    nCount = n.count;
    n.active   = true;
    strlcpy(n.id, id.c_str(), sizeof(n.id));
    strlcpy(n.sender, sender.c_str(), sizeof(n.sender));
    strlcpy(n.text, cfgNotifShowText ? rawText.c_str() : "NEW MESSAGE", sizeof(n.text));
    n.color565 = col565;
    n.badgeIdx = (int8_t)bIdx;
    n.atMs     = millis();
  }

  if (barOnly || (cfgDndEn && tmNow.tm_year > 120 && isHourInRange(tmNow.tm_hour, cfgDndStart, cfgDndEnd))) {
    if (mode == MODE_CAST) castDirty = true;
    return;
  }
  if (mode == MODE_CAST) {
    if (cfgCastNotif == 0) return;
    if (cfgCastNotif == 1) { castDirty = true; return; }
  }
  String shownText = (cfgNotifShowText && rawText.length())
      ? rawText
      : (String(nCount) + (nCount == 1 ? " NEW ALERT" : " NEW ALERTS"));
  bool resumeCast = (mode == MODE_CAST) || (mode == MODE_CARD && cardReturnCast);
  alertGifActive = false;
  cardBadgeImg = (bIdx >= 0) ? badges[bIdx].img24 : nullptr;
  startCard(sender, shownText, "bell", hexCol, 12);
  cardNotifCount = nCount;
  if (resumeCast && cfgCastNotif == 2) cardReturnCast = true;
}

int notifActiveCount() {
  if (!activeNotifs) return 0;
  int c = 0;
  for (int i = 0; i < MAX_ACTIVE_NOTIFS; i++) if (activeNotifs[i].active) c++;
  return c;
}

String notifListJson() {
  JsonDocument doc(&psramJsonAlloc);
  JsonArray arr = doc.to<JsonArray>();
  if (activeNotifs) {
    for (int i = 0; i < MAX_ACTIVE_NOTIFS; i++) {
      if (!activeNotifs[i].active) continue;
      JsonObject o = arr.add<JsonObject>();
      o["id"]     = activeNotifs[i].id;
      o["sender"] = activeNotifs[i].sender;
      o["cnt"]    = activeNotifs[i].count ? activeNotifs[i].count : 1;
      o["text"]   = cfgNotifShowText ? activeNotifs[i].text : "NEW MESSAGE";
    }
  }
  String out; serializeJson(doc, out);
  return out;
}

void drawClockNotifBar(int y) {
  if (!dma || !activeNotifs) return;
  int cnt = notifActiveCount();
  if (cnt <= 0) return;

  uint16_t barBg = RGB565(12, 14, 24);
  dma->fillRect(0, y, PANEL_W, 9, barBg);
  int x = 1;
  for (int i = 0; i < MAX_ACTIVE_NOTIFS; i++) {
    if (!activeNotifs[i].active) continue;
    uint16_t nCnt = activeNotifs[i].count ? activeNotifs[i].count : 1;
    char cbuf[4];
    if (nCnt > 9) strcpy(cbuf, "9+");
    else snprintf(cbuf, sizeof(cbuf), "%u", (unsigned)nCnt);
    int clen = (int)strlen(cbuf);
    int textPx = (clen == 1) ? 5 : 11;
    int itemW = 8 + 1 + textPx + 1;
    if (x + itemW - 1 > PANEL_W) break;

    int8_t bIdx = activeNotifs[i].badgeIdx;
    if (bIdx >= 0 && bIdx < MAX_BADGES && badges && badges[bIdx].used && badges[bIdx].img8) {
      const uint16_t *p = badges[bIdx].img8;
      for (int py = 0; py < BADGE_MINI; py++) {
        for (int px = 0; px < BADGE_MINI; px++) {
          dma->drawPixel(x + px, y + 1 + py, p[py * BADGE_MINI + px]);
        }
      }
    } else {
      dma->fillRoundRect(x, y + 1, 8, 7, 2, activeNotifs[i].color565);
      char ch = toupper((unsigned char)activeNotifs[i].sender[0]);
      if (ch < '0') ch = '!';
      dma->drawChar(x + 2, y + 1, ch, 0x0000, activeNotifs[i].color565, 1);
    }
    for (int k = 0; k < clen; k++) {
      dma->drawChar(x + 9 + k * 6, y + 1, (unsigned char)cbuf[k], 0xFFFF, barBg, 1);
    }
    x += itemW;
  }
}

void triggerTwitchAlert(const String &user, const String &title, const String &gifHint) {
  String gifPath = "";
  String hint = gifHint;
  hint.trim();
  if (hint.length()) {
    if (!hint.startsWith("/")) hint = "/" + hint;
    if (!hint.endsWith(".gif")) hint += ".gif";
    if (LittleFS.exists(hint)) gifPath = hint;
  }
  if (!gifPath.length()) {
    String uLow = user; uLow.toLowerCase(); uLow.trim();
    String cand = "/tw_" + uLow + ".gif";
    if (LittleFS.exists(cand)) gifPath = cand;
    else if (LittleFS.exists("/twitch.gif")) gifPath = "/twitch.gif";
  }

  String sub = user + ": " + title;
  if (gifPath.length() && openGif(gifPath, true)) {
    mode = MODE_GIF;
    alertGifActive  = true;
    alertGifEndsAt  = millis() + 6000UL;
    queuedCardTitle = "TWITCH LIVE";
    queuedCardSub   = sub;
    queuedCardIcon  = "bolt";
    queuedCardCol   = "#9146ff";
    queuedCardSec   = 10;
    logLine("Twitch GIF alert: " + gifPath + " -> " + user);
  } else {
    alertGifActive = false;
    cardBadgeImg = nullptr;
    startCard("TWITCH LIVE", sub, "bolt", "#9146ff", 14);
  }
}
