/* DigiFrame — Arduino Nano ESP32 / ESP32-S3 64x64 HUB75 clock, weather, GIFs & web portal */
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <FFat.h>
#define LittleFS FFat
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <PubSubClient.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include <UniversalTelegramBot.h>
#include <AnimatedGIF.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <time.h>
#include <sys/time.h>

#include "config.h"
#include "capture.h"
#include "globals.h"
#include "textdraw.h"
#include "panel_cfg.h"
#include "events_store.h"
#include "gif_player.h"
#include "weather.h"
#include "scene.h"
#include "scroll.h"
#include "party.h"
#include "qr_display.h"
#include "wifi_manager.h"
#include "updater.h"
#include "control.h"
#include "extras.h"
#include "notif.h"
#include "telegram.h"
#include "mqtt_ha.h"
#include "web_portal.h"
#include "tls_cert.h"
#include "ble_bridge.h"
#include "hw_addons.h"

static WiFiUDP eqUdp;
static bool eqUdpStarted = false;
static WiFiUDP castUdp;
static bool castUdpStarted = false;

static void loopUdpEq() {
  if (!eqUdpStarted && WiFi.status() == WL_CONNECTED) {
    eqUdpStarted = eqUdp.begin(EQ_UDP_PORT);
  }
  if (!eqUdpStarted) return;
  int pktLen = eqUdp.parsePacket();
  while (pktLen > 0) {
    uint8_t buf[96];
    int n = eqUdp.read(buf, min(pktLen, (int)sizeof(buf) - 1));
    if (n >= 19 && buf[0] == 'E' && buf[1] == 'Q' && buf[2] == ':') {
      if (n == 19) {
        for (int i = 0; i < 16; i++) {
          uint8_t v = buf[3 + i];
          bleEqBands.at(i) = (v > 64) ? 64 : v;
        }
      } else {
        buf[n] = 0;
        char *p = (char *)(buf + 3);
        for (int i = 0; i < 16 && p && *p; i++) {
          int v = atoi(p);
          bleEqBands.at(i) = (uint8_t)constrain(v, 0, 64);
          p = strchr(p, ',');
          if (p) p++;
        }
      }
      bleEqLastAt = millis();
    }
    pktLen = eqUdp.parsePacket();
  }
}

static void loopUdpCast() {
  if (!castUdpStarted && WiFi.status() == WL_CONNECTED) {
    castUdpStarted = castUdp.begin(CAST_UDP_PORT);
  }
  if (!castUdpStarted || !castAlloc()) return;
  static uint32_t lastUdpDirtyAt = 0;
  bool gotAny = false;
  int pktLen = castUdp.parsePacket();
  int packets = 0;
  while (pktLen > 0 && packets < 32) {
    packets++;
    if (pktLen == 1028) {
      uint8_t hdr[4];
      castUdp.read(hdr, 4);
      if (hdr[0] == 'D' && hdr[1] == 'F' && hdr[3] < 8) {
        uint8_t strip = hdr[3];
        uint8_t stripBuf[1024];
        int got = castUdp.read(stripBuf, 1024);
        if (got == 1024) {
          portENTER_CRITICAL(&castMux);
          memcpy(castBuf + (strip * 512), stripBuf, 1024);
          portEXIT_CRITICAL(&castMux);
          castLastAt = millis();
          gotAny = true;
          if (strip == 7) {
            castDirty = true;
            lastUdpDirtyAt = castLastAt;
          }
          if (!(mode == MODE_CARD && cardReturnCast) && mode != MODE_CAST) {
            closeGif();
            mode = MODE_CAST;
          }
        }
      }
    } else {
      castUdp.flush();
    }
    pktLen = castUdp.parsePacket();
  }
  if (gotAny && !castDirty && (millis() - lastUdpDirtyAt >= 20UL)) {
    castDirty = true;
    lastUdpDirtyAt = millis();
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  logMutex   = xSemaphoreCreateMutex();
  tgReqMutex = xSemaphoreCreateMutex();
  initPsramGlobals();

  if (!FFat.begin(true)) {
    logLine("FFat mount FAILED");
  } else {
    logLine("FFat mounted OK (" + String(FFat.totalBytes() / 1024) + " KB)");
  }

  loadConfig();
  loadWifiNets();
  loadEvents();
  notifInit();
  seedDefaultGifs();
  loadUpdateErr();
  panelCfgBoot();
  HUB75_I2S_CFG mx(PANEL_W, PANEL_H, 1);
  const int8_t *pp = panelActive.pins;
  mx.gpio.r1  = *(pp + 0);  mx.gpio.g1  = *(pp + 1);  mx.gpio.b1  = *(pp + 2);
  mx.gpio.r2  = *(pp + 3);  mx.gpio.g2  = *(pp + 4);  mx.gpio.b2  = *(pp + 5);
  mx.gpio.a   = *(pp + 6);  mx.gpio.b   = *(pp + 7);  mx.gpio.c   = *(pp + 8);
  mx.gpio.d   = *(pp + 9);  mx.gpio.e   = *(pp + 10);
  mx.gpio.lat = *(pp + 11); mx.gpio.oe  = *(pp + 12); mx.gpio.clk = *(pp + 13);
  mx.driver         = (HUB75_I2S_CFG::shift_driver)panelActive.drv;
  mx.clkphase       = panelActive.clkph;
  mx.latch_blanking = panelActive.latblk;
  mx.i2sspeed       = panelActive.clk20m ? HUB75_I2S_CFG::HZ_20M : PANEL_I2S_HZ;
  mx.min_refresh_rate = panelActive.minRef;
  mx.setPixelColorDepthBits(PANEL_COLOR_DEPTH);
  mx.double_buff    = false;

  dma = new CapturePanel(mx);
  if (!dma->begin()) {
    logLine("PANEL BEGIN FAILED");
    while (1) delay(1000);
  }
  logLine("Panel: " + String(panelActive.clk20m ? 20 : 16) + "MHz target=" + String(panelActive.minRef) + "Hz");

#if defined(LED_RED) && defined(LED_GREEN) && defined(LED_BLUE)
  pinMode(LED_RED, OUTPUT);   digitalWrite(LED_RED, HIGH);
  pinMode(LED_GREEN, OUTPUT); digitalWrite(LED_GREEN, HIGH);
  pinMode(LED_BLUE, OUTPUT);  digitalWrite(LED_BLUE, HIGH);
#elif defined(RGB_BUILTIN)
  int rgbGpio = RGB_BUILTIN;
#ifdef SOC_GPIO_PIN_COUNT
  if (rgbGpio >= SOC_GPIO_PIN_COUNT) rgbGpio -= SOC_GPIO_PIN_COUNT;
#endif
  bool rgbShared = false;
  for (int i = 0; i < 14; i++) {
    if (*(pp + i) == RGB_BUILTIN || *(pp + i) == rgbGpio) rgbShared = true;
  }
  if (!rgbShared) rgbLedWrite(RGB_BUILTIN, 0, 0, 0);
#endif

  dma->cp437(true);
  dma->setRotation(cfgOrient);
  dma->setBrightness8(userBrightness);
  dma->fillScreen(0);
  panelPresent();

  if (gif) gif->begin(LITTLE_ENDIAN_PIXELS);
  tgClient.setInsecure();

  if (panelTrial) mode = MODE_PANELTEST;

  setupBle();

  if (!wifiConnect(20000)) {
    startPortal();
  } else {
    wifiRestartMdns();
    applyTimezone();
  }

  setupWeb();
  mqttInit();
  hwAddonsInit();

  xTaskCreatePinnedToCore(tgTask,      "tg",      8192, NULL, 1, &tgTaskHandle,      0);
  xTaskCreatePinnedToCore(weatherTask, "weather", 8192, NULL, 1, &weatherTaskHandle, 0);

  Serial.setTimeout(SERIAL_TX_TIMEOUT_MS);
  logLine(cfgDeviceName + " " FW_VERSION " ready");
}

void loop() {
  uint32_t ms = millis();

  static uint32_t lastNetAt = 0;
  if (ms - lastNetAt >= NET_SERVICE_MS) {
    lastNetAt = ms;
    web.handleClient();
    wifiManagerTick();
    mqttLoop();
  }

  loopBle();
  loopUdpEq();
  loopUdpCast();
  hwAddonsTick(ms);
  tickPlaylist(ms);
  processTgQueue();

  if (castPending) {
    castPending = false;
    closeGif();
    mode = MODE_CAST;
  }
  if (httpsRunning() && mode != MODE_CAST && !(mode == MODE_CARD && cardReturnCast)) {
    httpsStop();
#ifndef CONCURRENT_BLE_HTTPS
    setupBle();
#endif
  } else if ((mode == MODE_CAST || (mode == MODE_CARD && cardReturnCast)) && (int32_t)(millis() - castLastAt) > 600000L) {
    ctlStop();
  }

  if (alertGifActive && (int32_t)(millis() - alertGifEndsAt) >= 0) {
    alertGifActive = false;
    closeGif();
    cardBadgeImg = nullptr;
    startCard(queuedCardTitle, queuedCardSub, queuedCardIcon, queuedCardCol, queuedCardSec);
  }

  if (updInstallNow) {
    updInstallNow = false;
    updateInstall();
  }

  if (panelRebootAt && (int32_t)(ms - panelRebootAt) >= 0) {
    ESP.restart();
  }

  static uint32_t lastSecAt = 0;
  static int lastEveningDay = -1;
  static int lastBriefDay = -1;
  if (ms - lastSecAt >= 1000) {
    lastSecAt = ms;
    panelTick();
    if (!cfgGiftShown && cfgGiftWelcome.length() && !portalActive && mode == MODE_CLOCK) {
      cfgGiftShown = true;
      saveConfig();
      startCard("WELCOME!", cfgGiftWelcome, "heart", "#ff5078", 16);
    }
    if (getLocalTime(&tmNow, 5)) {
      applyNightBrightness();
      SpecialDay *ev = todaysEvent();
      if (ev && mode == MODE_CLOCK && lastCelebDate != ev->date) {
        lastCelebDate = ev->date;
        startCelebration(ev->type, ev->message);
      }
      if (cfgEveningScene >= 0 && tmNow.tm_year > 120 && tmNow.tm_hour == cfgEveningHr &&
          tmNow.tm_min == 0 && lastEveningDay != tmNow.tm_yday && mode == MODE_CLOCK) {
        lastEveningDay = tmNow.tm_yday;
        startAmbient(cfgEveningScene, true);
      }
      if (cfgMorningBriefEn && tmNow.tm_year > 120 && tmNow.tm_hour == cfgMorningHr &&
          tmNow.tm_min == 0 && lastBriefDay != tmNow.tm_yday && mode == MODE_CLOCK &&
          !(cfgDndEn && isHourInRange(tmNow.tm_hour, cfgDndStart, cfgDndEnd))) {
        lastBriefDay = tmNow.tm_yday;
        String sub = "";
        if (!isnan(wTemp)) sub += String((int)roundf(tempDisp(wTemp))) + tempUnit();
        if (wAqi >= 0) sub += (sub.length() ? " AQ" : "AQ") + String(wAqi);
        if (ev && ev->message.length()) sub += (sub.length() ? " " : "") + ev->message;
        startCard("MORNING", sub.length() ? sub : String("HAVE A GREAT DAY"), "sun", "#ffd65a", 15);
      }
    }
  }
  if (ms >= frameDueAt) {
    frameDueAt = ms + FRAME_MS;
    frameDue   = true;
    frameNo++;
  } else {
    frameDue = false;
  }

  switch (mode) {
    case MODE_CAST:
      runCast();
      break;
    case MODE_CARD:
      runCard();
      break;
    case MODE_ARCADE:
      runArcade();
      break;
    case MODE_AMBIENT:
      runAmbient();
      break;
    case MODE_SETUP:
      renderSetupQR();
      break;
    case MODE_QR:
      renderCustomQR();
      break;
    case MODE_PANELTEST:
      if (frameDue) { renderPanelTest(); panelPresent(); }
      break;
    case MODE_MSG:
      if (ms >= msgEndsAt) { mode = MODE_CLOCK; applyNightBrightness(); }
      else if (renderScroll(C_MSG)) panelPresent();
      break;
    case MODE_GIF: {
      int res = 1;
      if (playGifFrameIfDue(&res)) {
        panelPresent();
        if (res == 0) {
          if (gifIsUserPlay) { if (gif) gif->reset(); }
          else { closeGif(); mode = MODE_CLOCK; }
        }
      }
      break;
    }
    case MODE_CELEBRATE:
      runCelebration();
      break;
    case MODE_TEST:
      runTest();
      break;
    case MODE_CLOCK:
    default:
      if (charEveryMs > 0) {
        static uint32_t lastCameoAt = 0;
        if (!lastCameoAt) lastCameoAt = ms;
        if (ms - lastCameoAt >= charEveryMs) {
          lastCameoAt = ms;
          String cameo = pickRandomChar();
          if (cameo.length() && openGif(cameo, false)) { mode = MODE_GIF; break; }
        }
      }
      if (frameDue) renderClock();
      break;
  }

  delay(1);
}
