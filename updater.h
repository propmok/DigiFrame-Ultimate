/* DigiFrame — the OTA install path, shared by the manual upload and the one-click update */
#pragma once

void httpsStart();
void httpsStop();

void otaScreen(const String &line) {
  if (!dma) return;
  for (int b = 0; b < 2; b++) {
    dma->fillScreen(0);
    dma->setTextSize(1);
    drawText(2, 20, "UPDATING", 1, C_MSG);
    dma->setTextColor(C_TEMP);
    dma->setCursor(2, 34);
    dma->print(line);
    panelPresent();
  }
}

void otaQuiesce() {
  uint32_t before = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  WiFi.setSleep(false);
  httpsStop();
  netQuiesce = true;
  uint32_t t0 = millis();
  while ((!tgIdle || !weatherIdle) && millis() - t0 < 15000) delay(20);
  bool parked = tgIdle && weatherIdle;
  if (tgTaskHandle)      vTaskSuspend(tgTaskHandle);
  if (weatherTaskHandle) vTaskSuspend(weatherTaskHandle);
  if (mqttTaskHandle)    vTaskSuspend(mqttTaskHandle);
  closeGif();
  logLine("update: " + String(parked ? "parked" : "TIMED OUT") + " in " +
          String(millis() - t0) + "ms, free " + String(before / 1024) + "->" +
          String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024) +
          "KB largest " +
          String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024) + "KB");
}
void otaResume() {
  if (tgTaskHandle)      vTaskResume(tgTaskHandle);
  if (weatherTaskHandle) vTaskResume(weatherTaskHandle);
  if (mqttTaskHandle)    vTaskResume(mqttTaskHandle);
  netQuiesce = false;
  if (mode == MODE_CAST) httpsStart();
}

bool otaLooksLikeApp(const uint8_t *buf, size_t n) {
  if (n < 0x24) return false;
  uint32_t magic = 0;
  memcpy(&magic, buf + 0x20, 4);
  return magic == 0xABCD5432UL;
}

bool     otaBegun     = false;
String   otaError     = "";
uint32_t otaLastShown = 0;

void otaFail(const String &why) {
  otaError = why;
  strlcpy(updErr, why.c_str(), sizeof(updErr));
  Update.abort();
  otaBegun = false;
  otaResume();
  mode = MODE_CLOCK;
  logLine("OTA FAILED: " + why);
}

void panelTeardown() {
  if (!dma) return;
  dma->stopDMAoutput();
  delete dma;
  dma = nullptr;
}

void saveUpdateErr(const String &why) {
  File f = LittleFS.open("/update_err.txt", "w");
  if (!f) return;
  f.print(why);
  f.close();
}
void loadUpdateErr() {
  if (!LittleFS.exists("/update_err.txt")) return;
  File f = LittleFS.open("/update_err.txt", "r");
  if (f) {
    strlcpy(updErr, f.readString().c_str(), sizeof(updErr));
    f.close();
    logLine("last update failed: " + String(updErr));
  }
  LittleFS.remove("/update_err.txt");
}

bool updUrlAllowed(const String &u) {
  return u.startsWith("https://github.com/" UPDATE_REPO "/releases/download/");
}

void updateInstall() {
  if (!updUrl[0]) { logLine("update: nothing to install"); return; }
  updBusy      = true;
  otaError     = "";
  otaLastShown = 0;
  logLine("update: installing " + String(updTag) + " (" + String(updSize / 1024) + " KB)");
  otaQuiesce();

  otaScreen(String(updTag));
  delay(1200);
  panelTeardown();
  logLine("update: panel down, free " +
          String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024) + "KB largest " +
          String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024) + "KB");

  String fail = "";
  uint32_t done = 0;

  uint8_t *buf = (uint8_t *)heap_caps_malloc(UPDATE_CHUNK, MALLOC_CAP_SPIRAM);
  if (!buf) buf = (uint8_t *)malloc(UPDATE_CHUNK);
  if (!buf) fail = "no memory for download";

  if (!fail.length()) {
    WiFiClientSecure c;
    c.setInsecure();
    c.setTimeout(20);
    HTTPClient http;
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setTimeout(20000);
    if (!http.begin(c, String(updUrl))) {
      fail = "download: connect failed";
    } else {
      int code = http.GET();
      if (code != 200) {
        char tls[96] = "";
        if (code < 0) c.lastError(tls, sizeof(tls));
        fail = "download: HTTP " + String(code) +
               (tls[0] ? (" (" + String(tls) + ")") : String("")) +
               " largest " +
               String(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) / 1024) + "KB";
      } else {
        int         total    = http.getSize();
        WiFiClient *st       = http.getStreamPtr();
        uint32_t    lastData = millis();
        bool        started  = false;

        while (http.connected() && (total < 0 || done < (uint32_t)total)) {
          size_t avail = st->available();
          if (!avail) {
            if (millis() - lastData > 20000) { fail = "download stalled"; break; }
            vTaskDelay(1);
            continue;
          }
          int n = st->readBytes(buf, avail > UPDATE_CHUNK ? UPDATE_CHUNK : avail);
          if (n <= 0) { vTaskDelay(1); continue; }
          lastData = millis();

          if (!started) {
            if (!otaLooksLikeApp(buf, n)) { fail = "not an app image"; break; }
            if (!Update.begin(total > 0 ? (size_t)total : UPDATE_SIZE_UNKNOWN)) {
              fail = Update.errorString(); break;
            }
            otaBegun = started = true;
          }
          if (Update.write(buf, n) != (size_t)n) { fail = Update.errorString(); break; }
          done += n;
          if (done - otaLastShown > 262144) {
            otaLastShown = done;
            logLine("update: " + String(done / 1024) + " KB");
          }
        }
        if (!fail.length() && !started) fail = "download: empty response";
      }
      http.end();
    }
  }
  free(buf);

  if (!fail.length() && !Update.end(true)) fail = Update.errorString();
  otaBegun = false;
  updBusy  = false;

  if (fail.length()) {
    Update.abort();
    logLine("UPDATE FAILED: " + fail);
    saveUpdateErr(fail);
    delay(300);
    ESP.restart();
  }
  logLine("update OK (" + String(done / 1024) + " KB) - rebooting");
  delay(400);
  ESP.restart();
}
