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
#define LOG_LINES 40
#endif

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
  MODE_AMBIENT
};

enum TgCmd : uint8_t {
  TGC_NONE = 0, TGC_PLAY_GIF, TGC_DEL_GIF, TGC_MSG, TGC_PIN, TGC_STOP,
  TGC_CELEBRATE, TGC_BRIGHTNESS, TGC_TEST, TGC_ORIENT, TGC_TEMPUNIT,
  TGC_CLOCK24, TGC_LANG, TGC_INTERVAL, TGC_ADD_EVENT, TGC_DEL_EVENT,
  TGC_ARCADE, TGC_AMBIENT, TGC_CARD, TGC_CAST_CLEAR, TGC_REBOOT
};

struct TgRequest {
  TgCmd cmd = TGC_NONE;
  int intArg = 0;
  String strArg;
};

struct KnownNet {
  char ssid[33];
  char pass[65];
  uint8_t bssid[6];
  uint8_t ch;
};

CapturePanel *dma = nullptr;
AnimatedGIF gif;
WebServer web(80);
DNSServer dns;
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

bool sportEnable = false;
String sportSrc = "";
int sportHoldMin = 5;
int sportFx = 0;
uint16_t sportOnMask = 0;
int sportRotSec = 15;
int sportRefreshSec = 60;
KnownNet knownNets[MAX_WIFI_NETS];
uint8_t numKnownNets = 0;
KnownNet wifiLearned;
volatile bool wifiLearnedDirty = false;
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

float wTemp = NAN;
int wCode = -1;
bool wIsDay = true;
bool weatherNow = false;

int wAqi = -1;
float wPm25 = NAN;
float wFeelsLike = NAN;
float auroraKp = -1.0f;
bool auroraAlerted = false;
bool aqiAlerted = false;

bool nightRedClock = true;
uint32_t timerEndMs = 0;
uint32_t timerTotalMs = 0;

String twitchWatch = "";
String twitchLiveNow = "";
String ytChannelId = "";
String ytLastVideoId = "";
String ytLiveOrNewTitle = "";

float wGusts = NAN;
float wHourly[12] = {NAN};
bool wHasHourly = false;

bool issAlerted = false;
String rssFeedUrl = "";
String rssLastTitle = "";

bool cfgNightRed = true;
String cfgTwitchUsers = "";
String cfgYtChannels = "";
String cfgRssUrl = "";
bool cfgAuroraAlert = true;
bool cfgIssAlert = true;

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

String logBuf[LOG_LINES];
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

inline void panelPresent() {
  if (!dma) return;
  dma->flipDMABuffer();
  delay(panelScanPeriodMs());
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

void logLine(const String &s) {
  if (logMutex) xSemaphoreTake(logMutex, portMAX_DELAY);
  logBuf[logHead] = s;
  logHead = (logHead + 1) % LOG_LINES;
  if (logMutex) xSemaphoreGive(logMutex);
  Serial.println(s);
}

void tgEnqueue(TgCmd c, int i = 0, const String &s = "") {
  if (!tgReqMutex) return;
  xSemaphoreTake(tgReqMutex, portMAX_DELAY);
  tgReq.cmd = c;
  tgReq.intArg = i;
  tgReq.strArg = s;
  tgReqReady = true;
  xSemaphoreGive(tgReqMutex);
}
