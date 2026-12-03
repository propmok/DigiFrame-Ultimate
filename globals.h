/* DigiFrame — shared state, constants & RTOS primitives */
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <FFat.h>
#define LittleFS FFat
#include <ArduinoJson.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <AnimatedGIF.h>
#include <UniversalTelegramBot.h>
#include <PubSubClient.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <time.h>

#ifndef RGB565
#define RGB565(r, g, b) ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
#endif

#ifndef FW_VERSION
#define FW_VERSION "1.2.0"
#endif
#ifndef UPDATE_REPO
#define UPDATE_REPO "owner/DigiFrame"
#endif
#ifndef UPDATE_ASSET_SUFFIX
#define UPDATE_ASSET_SUFFIX "esp32s3.bin"
#endif

#ifndef PANEL_W
#define PANEL_W 64
#endif
#ifndef PANEL_H
#define PANEL_H 64
#endif
#ifndef PANEL_CHAIN
#define PANEL_CHAIN 1
#endif
#ifndef PANEL_MIN_REFRESH
#define PANEL_MIN_REFRESH 120
#endif

#ifndef FRAME_MS
#define FRAME_MS 33
#endif
#ifndef NET_SERVICE_MS
#define NET_SERVICE_MS 5
#endif
#ifndef SERIAL_TX_TIMEOUT_MS
#define SERIAL_TX_TIMEOUT_MS 50
#endif

#ifndef NIGHT_START_HR
#define NIGHT_START_HR 22
#endif
#ifndef NIGHT_END_HR
#define NIGHT_END_HR 7
#endif
#ifndef NIGHT_BRIGHTNESS
#define NIGHT_BRIGHTNESS 25
#endif
#ifndef CELEBRATE_BRIGHTNESS
#define CELEBRATE_BRIGHTNESS 180
#endif
#ifndef MSG_MINUTES
#define MSG_MINUTES 5
#endif
#ifndef MAX_EVENTS
#define MAX_EVENTS 12
#endif
#ifndef MAX_WIFI_NETS
#define MAX_WIFI_NETS 5
#endif
#ifndef LOG_LINES
#define LOG_LINES 80
#endif
#define LOG_LINE_LEN 128

enum DisplayMode : uint8_t {
  MODE_SETUP = 0,
  MODE_CLOCK,
  MODE_MSG,
  MODE_GIF,
  MODE_CELEBRATE,
  MODE_TEST,
  MODE_PANELTEST,
  MODE_CAST,
  MODE_CARD,
  MODE_ARCADE,
  MODE_AMBIENT,
  MODE_QR
};

enum TgCmd : uint8_t {
  TGC_NONE = 0, TGC_PLAY_GIF, TGC_DEL_GIF, TGC_MSG, TGC_PIN, TGC_STOP,
  TGC_CELEBRATE, TGC_BRIGHTNESS, TGC_TEST, TGC_ORIENT, TGC_TEMPUNIT,
  TGC_CLOCK24, TGC_INTERVAL, TGC_ADD_EVENT, TGC_DEL_EVENT,
  TGC_ARCADE, TGC_AMBIENT, TGC_CARD, TGC_CAST_CLEAR, TGC_AUTOLOC,
  TGC_TWITCH_ALERT, TGC_NOTIF, TGC_NOTIF_CLEAR, TGC_CAST_NOTIF, TGC_REBOOT,
  TGC_FACTORY_RESET
};

struct TgRequest {
  TgCmd cmd = TGC_NONE;
  int intArg = 0;
  uint32_t durArg = 0;
  String strArg;
  String colorArg;
};

struct KnownNet {
  char ssid[33];
  char pass[65];
  uint8_t bssid[6];
  uint8_t ch;
};

struct PsramJsonAlloc : ArduinoJson::Allocator {
  void *allocate(size_t n) override {
    void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : malloc(n);
  }
  void deallocate(void *p) override { heap_caps_free(p); }
  void *reallocate(void *p, size_t n) override {
    void *q = heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return q ? q : realloc(p, n);
  }
};
PsramJsonAlloc psramJsonAlloc;

CapturePanel *dma = nullptr;
AnimatedGIF *gif = nullptr;
uint16_t *gifCanvas = nullptr;
uint16_t *castBuf = nullptr;
uint16_t *castDrawBuf = nullptr;
volatile bool castPending = false;
volatile bool castDirty = false;
portMUX_TYPE castMux = portMUX_INITIALIZER_UNLOCKED;
WebServer web(80);
WiFiClientSecure tgClient;
UniversalTelegramBot bot("", tgClient);
WiFiClient mqttNet;
PubSubClient mqtt(mqttNet);

TaskHandle_t tgTaskHandle = nullptr;
TaskHandle_t weatherTaskHandle = nullptr;
TaskHandle_t mqttTaskHandle = nullptr;
volatile bool netQuiesce = false;
volatile bool tgIdle = true;
volatile bool weatherIdle = true;

DisplayMode mode = MODE_CLOCK;
bool sceneNeedsReset = false;
bool gifOpen = false;
uint32_t gifNextFrameAt = 0;
File fsGifFile;

bool frameDue = false;
uint32_t frameDueAt = 0;
uint32_t lastFrameMs = 0;

String cfgDeviceName = "DigiFrame";
uint8_t userBrightness = 110;
uint8_t cfgOrient = 0;
bool cfgTempF = false;
bool cfg24h = true;
uint32_t charEveryMs = 900000UL;

char cfgLat[16] = "48.3809";
char cfgLon[16] = "-89.2477";
String cfgCityName = "";
bool cfgAutoLoc = true;
volatile bool autoLocNow = false;
int tzOffsetSec = -18000;
char cfgTzRule[48] = "EST5EDT,M3.2.0,M11.1.0";

String cfgWifiSsid = "";
String cfgWifiPass = "";

String botToken = "";
String allowedChatId = "";
bool tgTokenDirty = false;

bool mqttEnable = false;
String mqttHost = "";
int mqttPort = 1883;
String mqttUser = "";
String mqttPass = "";
bool mqttConfigDirty = false;

KnownNet knownNets[MAX_WIFI_NETS];
uint8_t numKnownNets = 0;
KnownNet wifiLearned;
volatile bool wifiLearnedDirty = false;
volatile bool wifiGotIpDirty = false;
bool portalActive = false;
bool wifiRetryNow = false;
String qrLastText = "";

String lastCelebDate = "";
String celebType = "custom";
String celebMsg = "";
uint8_t celebPhase = 0;
uint32_t celebPhaseAt = 0;

String testChat = "";
uint8_t testStep = 0;
uint32_t testStepAt = 0;
int testSavedWCode = -1;

String scrollText = "";
int scrollX = PANEL_W;
uint32_t msgEndsAt = 0;

String currentGifPath = "";
bool gifIsUserPlay = false;

volatile float wTemp = NAN;
volatile int wCode = -1;
bool wIsDay = true;
volatile bool weatherNow = false;

volatile int wAqi = -1;
volatile float wPm25 = NAN;
volatile float wFeelsLike = NAN;
float auroraKp = -1.0f;
bool auroraAlerted = false;
bool aqiAlerted = false;

bool nightRedClock = true;
uint32_t timerEndMs = 0;
uint32_t timerTotalMs = 0;
bool pomLoop = false;
bool pomIsBreak = false;
uint16_t pomWorkSec = 1500;
uint16_t pomBreakSec = 300;

String twitchWatch = "";
String twitchLiveNow = "";
String ytChannelId = "";
String ytLastVideoId = "";
String ytLiveOrNewTitle = "";

float wGusts = NAN;
float wHourly[12] = {NAN};
bool wHasHourly = false;

bool issAlerted = false;
bool cfgRocketAlert = true;
bool cfgFlightAlert = false;
String nextLaunchTxt = "";
String lastFlightHex = "";
String rssFeedUrl = "";
String rssLastTitle = "";

bool cfgNightRed = true;
bool cfgNightDim = true;
uint8_t cfgNightStartHr = NIGHT_START_HR;
uint8_t cfgNightEndHr = NIGHT_END_HR;
uint8_t cfgNightBright = NIGHT_BRIGHTNESS;
String cfgTwitchUsers = "";
String cfgYtChannels = "";
String cfgRssUrl = "";
bool cfgAuroraAlert = true;
bool cfgIssAlert = true;
bool cfgDndEn = false;
uint8_t cfgDndStart = 23;
uint8_t cfgDndEnd = 7;
int8_t cfgEveningScene = -1;
uint8_t cfgEveningHr = 20;
bool cfgMorningBriefEn = false;
uint8_t cfgMorningHr = 8;
String cfgGiftWelcome = "";
bool cfgGiftShown = false;

String castTicker = "";
uint32_t castTickerEndsAt = 0;
uint8_t castMediaProg = 0;

String stickyNote = "";
uint16_t stickyStreak = 0;

bool playlistActive = false;
String cfgPlaylist = "clk:45,amb7:20,wx:15,gif:20";
uint32_t playlistNextAt = 0;
uint8_t playlistIdx = 0;

String qrCustomText = "";
String qrCustomLabel = "";
bool qrCustomRedraw = false;

int devHour = -1;
int devWCode = -1;
int devSavedWCode = -1;

File webUpload;

volatile bool updBusy = false;
volatile bool updInstallNow = false;
char updUrl[256] = "";
char updTag[32] = "";
uint32_t updSize = 0;
char updErr[96] = "";

struct tm tmNow;

uint16_t C_TIME   = 0xFFFF;
uint16_t C_DATE   = 0xAD55;
uint16_t C_TEMP   = 0xFFE0;
uint16_t C_MSG    = 0x07FF;
uint16_t C_ACCENT = 0x07FF;

uint8_t cfgClockStyle   = 0;      // 0=Classic, 1=Minimal, 2=Detailed, 3=Analog
bool cfgShowSecBar      = true;
bool cfgShowParticles   = true;
bool cfgShowSpark       = true;
bool cfgShowAqiRot      = true;
char cfgTimeHex[8]      = "#ffffff";
char cfgDateHex[8]      = "#a8aaad";
char cfgTempHex[8]      = "#ffe000";
char cfgAccHex[8]       = "#00ffff";

bool cfgNotifShowText   = true;   // true=full message text, false=badge + "NEW MESSAGE"
uint8_t cfgNotifBar     = 1;      // 0=off, 1=top, 2=bottom
uint8_t cfgCastNotif    = 1;      // during cast: 0=off, 1=mini bar overlay, 2=card & resume
bool cardReturnCast     = false;  // true while MODE_CARD paused an active cast
uint16_t cardNotifCount = 0;      // >0 when displaying a synced notification card
const uint16_t *cardBadgeImg = nullptr;

char (*logBuf)[LOG_LINE_LEN] = nullptr;
int logHead = 0;
SemaphoreHandle_t logMutex = nullptr;

TgRequest tgReq;
volatile bool tgReqReady = false;
SemaphoreHandle_t tgReqMutex = nullptr;

// Converts friendly name like "Alex's Frame" -> DNS/DHCP safe "alexs-frame"
inline String deviceHostnameSlug() {
  String s = cfgDeviceName;
  s.trim();
  s.toLowerCase();
  String out = "";
  bool lastDash = false;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
      out += c;
      lastDash = false;
    } else if (c == ' ' || c == '-' || c == '_') {
      if (!lastDash && out.length() > 0) {
        out += '-';
        lastDash = true;
      }
    }
  }
  while (out.endsWith("-")) out.remove(out.length() - 1);
  if (!out.length()) out = "digiframe";
  if (out.length() > 24) out = out.substring(0, 24);
  return out;
}

inline uint32_t panelScanPeriodMs() {
  return (1000UL / PANEL_MIN_REFRESH) + 2;
}

inline bool isHourInRange(int h, int startHr, int endHr) {
  if (startHr == endHr) return false;
  if (startHr < endHr) return (h >= startHr && h < endHr);
  return (h >= startHr || h < endHr);
}

inline void panelPresent() {
  if (!dma) return;
  dma->flipDMABuffer();
}

inline float tempDisp(float c) {
  return cfgTempF ? (c * 1.8f + 32.0f) : c;
}

inline char tempUnit() {
  return cfgTempF ? 'F' : 'C';
}

inline void applyTimezone() {
  if (cfgTzRule[0] != '\0') {
    setenv("TZ", cfgTzRule, 1);
    tzset();
    configTzTime(cfgTzRule, "pool.ntp.org", "time.nist.gov");
  } else {
    configTime(tzOffsetSec, 0, "pool.ntp.org", "time.nist.gov");
  }
}

inline int currentUtcOffsetSec() {
  time_t now = time(nullptr);
  if (now < 100000) return tzOffsetSec;
  struct tm utcTm, locTm;
  gmtime_r(&now, &utcTm);
  localtime_r(&now, &locTm);
  utcTm.tm_isdst = 0;
  locTm.tm_isdst = 0;
  return (int)difftime(mktime(&locTm), mktime(&utcTm));
}

void initPsramGlobals() {
  void *gMem = heap_caps_malloc(sizeof(AnimatedGIF), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  gif = gMem ? new (gMem) AnimatedGIF() : new AnimatedGIF();
  gifCanvas = (uint16_t *)heap_caps_calloc(PANEL_W * PANEL_H, sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!gifCanvas) gifCanvas = (uint16_t *)calloc(PANEL_W * PANEL_H, sizeof(uint16_t));
  castBuf = (uint16_t *)heap_caps_calloc(PANEL_W * PANEL_H, sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!castBuf) castBuf = (uint16_t *)calloc(PANEL_W * PANEL_H, sizeof(uint16_t));
  castDrawBuf = (uint16_t *)heap_caps_calloc(PANEL_W * PANEL_H, sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!castDrawBuf) castDrawBuf = (uint16_t *)calloc(PANEL_W * PANEL_H, sizeof(uint16_t));
  logBuf = (char (*)[LOG_LINE_LEN])heap_caps_calloc(LOG_LINES, LOG_LINE_LEN, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!logBuf) logBuf = (char (*)[LOG_LINE_LEN])calloc(LOG_LINES, LOG_LINE_LEN);
}

void logLine(const String &s) {
  if (logBuf) {
    if (logMutex) xSemaphoreTake(logMutex, portMAX_DELAY);
    strlcpy(logBuf[logHead], s.c_str(), LOG_LINE_LEN);
    logHead = (logHead + 1) % LOG_LINES;
    if (logMutex) xSemaphoreGive(logMutex);
  }
  Serial.println(s);
}

void startCard(const String &title, const String &sub, const String &icon, const String &hexCol, uint32_t sec);
void drawClockNotifBar(int y);
int notifActiveCount();
void httpsStart();
void httpsStop();
bool httpsRunning();
void setupBle();
void stopBle();

void tgEnqueue(TgCmd c, int i = 0, const String &s = "", uint32_t dur = 0, const String &col = "") {
  if (!tgReqMutex) return;
  xSemaphoreTake(tgReqMutex, portMAX_DELAY);
  tgReq.cmd = c;
  tgReq.intArg = i;
  tgReq.durArg = dur;
  tgReq.strArg = s;
  tgReq.colorArg = col;
  tgReqReady = true;
  xSemaphoreGive(tgReqMutex);
}

void tgEnqueueCard(const String &title, const String &sub, const String &icon,
                   const String &hexCol, uint32_t ms) {
  tgEnqueue(TGC_CARD, 0, title + "|" + sub + "|" + icon, ms / 1000UL, hexCol);
}
