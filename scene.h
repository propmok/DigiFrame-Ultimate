/* DigiFrame — clock (AQI, Aurora, Sparkline, Gusts, Days-Until, Particles, Timer & Stream Dots) & shared art */
#pragma once
uint32_t frameNo = 0;
static inline uint8_t prng8(uint32_t s) {
  s ^= s >> 13;
  s *= 0x5bd1e995UL;
  s ^= s >> 15;
  return (uint8_t)(s & 0xFF);
}

void drawCenteredText(const String &s, int y, uint16_t col, uint8_t sz = 1) {
  if (!dma) return;
  dma->setTextSize(sz);
  dma->setTextWrap(false);
  int16_t x1, y1;
  uint16_t w, h;
  dma->getTextBounds(s, 0, y, &x1, &y1, &w, &h);
  int x = (PANEL_W - (int)w) / 2;
  if (x < 0) x = 0;
  dma->setTextColor(col);
  dma->setCursor(x, y);
  dma->print(s);
}

void drawSpark(int x, int y, uint16_t col) {
  if (!dma) return;
  dma->drawPixel(x, y, col);
  dma->drawPixel(x - 1, y, col);
  dma->drawPixel(x + 1, y, col);
  dma->drawPixel(x, y - 1, col);
  dma->drawPixel(x, y + 1, col);
}

void drawFirework(int cx, int cy, uint32_t f, uint16_t c1, uint16_t c2) {
  if (!dma) return;
  int phase = (f / 2) % 14;
  if (phase < 4) {
    int ry = cy + (4 - phase) * 3;
    dma->drawPixel(cx, ry, c1);
    dma->drawPixel(cx, ry + 1, c2);
  } else {
    int r = phase - 3;
    for (int a = 0; a < 8; a++) {
      int dx = (a == 0 || a == 4) ? 0 : (a < 4 ? 1 : -1);
      int dy = (a == 2 || a == 6) ? 0 : (a > 2 && a < 6 ? 1 : -1);
      dma->drawPixel(cx + dx * r, cy + dy * r, (a % 2) ? c1 : c2);
      if (r > 2) dma->drawPixel(cx + dx * (r - 1), cy + dy * (r - 1), c2);
    }
  }
}

void drawCakeAndCat(uint32_t f) {
  if (!dma) return;
  uint16_t PINK = dma->color565(255, 130, 180);
  uint16_t CREAM = dma->color565(255, 240, 210);
  uint16_t CHOC = dma->color565(130, 75, 45);
  uint16_t FLAME = ((f / 4) % 2) ? dma->color565(255, 220, 60) : dma->color565(255, 130, 30);

  // Cake base + frosting + candle
  dma->fillRoundRect(20, 44, 24, 12, 2, CHOC);
  dma->fillRect(20, 44, 24, 4, CREAM);
  dma->drawFastHLine(21, 49, 22, PINK);
  dma->fillRect(31, 38, 2, 6, 0xFFFF);
  dma->fillCircle(32, 36, 1, FLAME);
}

int getNextEventCountdown(String &labelOut) {
  if (tmNow.tm_year <= 120 || numEvents <= 0) return -1;
  int curM = tmNow.tm_mon + 1;
  int curD = tmNow.tm_mday;
  int bestDays = 999;
  for (int i = 0; i < numEvents; i++) {
    if (events[i].date.length() < 5) continue;
    int em = events[i].date.substring(0, 2).toInt();
    int ed = events[i].date.substring(3, 5).toInt();
    int diff = (em - curM) * 30 + (ed - curD);
    if (diff < 0) diff += 365;
    if (diff > 0 && diff <= 30 && diff < bestDays) {
      bestDays = diff;
      labelOut = events[i].message.length() ? events[i].message : events[i].type;
      if (labelOut.length() > 6) labelOut = labelOut.substring(0, 6);
      labelOut.toUpperCase();
    }
  }
  return (bestDays <= 30) ? bestDays : -1;
}

void drawHourlySparkline() {
  if (!wHasHourly) return;
  float mn = 999.0f, mx = -999.0f;
  for (int i = 0; i < 12; i++) {
    if (isnan(wHourly[i])) return;
    if (wHourly[i] < mn) mn = wHourly[i];
    if (wHourly[i] > mx) mx = wHourly[i];
  }
  float span = mx - mn;
  if (span < 1.0f) span = 1.0f;
  int prevX = -1, prevY = -1;
  for (int i = 0; i < 12; i++) {
    int x = 4 + i * 5;
    int y = 62 - (int)(((wHourly[i] - mn) / span) * 4.0f);
    uint16_t col = (wHourly[i] <= 0.0f) ? RGB565(70, 160, 255) : RGB565(255, 165, 60);
    if (prevX >= 0) dma->drawLine(prevX, prevY, x, y, col);
    prevX = x; prevY = y;
  }
}

void drawClockWeatherParticles(int activeCode, bool isNight) {
  if (activeCode >= 71 && activeCode <= 86) {
    for (int i = 0; i < 8; i++) {
      int px = (i * 19 + (frameNo / 6) * ((i % 2) ? 1 : -1) + PANEL_W) % PANEL_W;
      int py = (i * 11 + frameNo / 3) % 44;
      dma->drawPixel(px, py, RGB565(90, 100, 120));
    }
  } else if ((activeCode >= 51 && activeCode <= 67) || (activeCode >= 80 && activeCode <= 82)) {
    for (int i = 0; i < 7; i++) {
      int px = (i * 13 + 5) % PANEL_W;
      int py = (i * 9 + frameNo * 2) % 43;
      dma->drawPixel(px, py, RGB565(40, 80, 150));
    }
  } else if (activeCode == 0 && isNight) {
    for (int i = 0; i < 6; i++) {
      if (((frameNo / 10) + i) % 3 == 0) {
        dma->drawPixel((i * 23 + 3) % PANEL_W, (i * 7 + 1) % 10, RGB565(110, 115, 135));
      }
    }
  }
}
void renderClock() {
  if (!dma) return;
  dma->fillScreen(0);

  int hNow = (devHour >= 0) ? devHour : tmNow.tm_hour;
  int mNow = tmNow.tm_min;
  bool isNight = (tmNow.tm_year > 120) && (hNow >= 21 || hNow < 6);
  bool redSleep = (nightRedClock || cfgNightRed) && (tmNow.tm_year > 120) &&
                  ((hNow == 23 && mNow >= 30) || hNow < 6);

  int activeCode = (devWCode >= 0) ? devWCode : wCode;
  if (!redSleep) drawClockWeatherParticles(activeCode, isNight);

  if (tmNow.tm_year > 120 && tmNow.tm_min == 0 && tmNow.tm_sec < 3 && !redSleep) {
    int shimmerX = (frameNo * 4) % PANEL_W;
    dma->drawFastHLine(0, 0, PANEL_W, RGB565(25, 45, 70));
    dma->drawFastHLine(shimmerX, 0, 12, C_ACCENT);
  }

  if (auroraKp >= 4.0f && !redSleep) {
    uint16_t aurCol = ((frameNo / 8) % 2) ? RGB565(40, 255, 120) : RGB565(15, 130, 65);
    dma->fillRect(1, 1, 2, 2, aurCol);
  }
  if (twitchLiveNow.length() && !redSleep) {
    dma->fillRect(PANEL_W - 3, 1, 2, 2, RGB565(160, 70, 255));
  }

  char tBuf[16];
  bool isPm = false;
  if (tmNow.tm_year > 120) {
    int h = hNow;
    if (!cfg24h) {
      isPm = (h >= 12);
      h = h % 12;
      if (h == 0) h = 12;
      snprintf(tBuf, sizeof(tBuf), "%d:%02d", h, mNow);
    } else {
      snprintf(tBuf, sizeof(tBuf), "%02d:%02d", h, mNow);
    }
  } else {
    snprintf(tBuf, sizeof(tBuf), "--:--");
  }

  uint16_t colTime = redSleep ? RGB565(150, 12, 12) : C_TIME;
  uint16_t colDate = redSleep ? RGB565(100, 10, 10) : C_DATE;
  uint16_t colAcc  = redSleep ? RGB565(130, 12, 12) : C_ACCENT;

  dma->setTextSize(2);
  dma->setTextWrap(false);
  int16_t x1, y1;
  uint16_t tw, th;
  dma->getTextBounds(tBuf, 0, 8, &x1, &y1, &tw, &th);
  int tx = (PANEL_W - (int)tw) / 2;
  if (!cfg24h && tx > 4) tx -= 3;
  dma->setTextColor(colTime);
  dma->setCursor(tx, 8);
  dma->print(tBuf);

  if (!cfg24h && tmNow.tm_year > 120) {
    dma->setTextSize(1);
    dma->setTextColor(colDate);
    dma->setCursor(tx + tw + 1, 15);
    dma->print(isPm ? "P" : "A");
  }

  uint32_t ms = millis();
  if (timerEndMs > 0) {
    if (ms >= timerEndMs) {
      timerEndMs = 0; timerTotalMs = 0;
      startCard("TIMER", "TIME UP!", "star", "#ff6644", 12000);
      panelPresent();
      return;
    }
    uint32_t rem = timerEndMs - ms;
    int barW = (timerTotalMs > 0) ? (int)((rem * (PANEL_W - 4)) / timerTotalMs) : 0;
    dma->drawFastHLine(2, 27, PANEL_W - 4, RGB565(40, 20, 20));
    dma->drawFastHLine(2, 27, constrain(barW, 1, PANEL_W - 4), RGB565(255, 90, 60));
  } else if (tmNow.tm_year > 120) {
    int barW = map(tmNow.tm_sec, 0, 59, 2, PANEL_W - 4);
    dma->drawFastHLine(2, 27, PANEL_W - 4, RGB565(25, 30, 40));
    dma->drawFastHLine(2, 27, barW, colAcc);
  }

  if (timerEndMs > ms) {
    uint32_t secLeft = (timerEndMs - ms + 999) / 1000;
    char tmBuf[20];
    snprintf(tmBuf, sizeof(tmBuf), "TMR %02lu:%02lu", secLeft / 60, secLeft % 60);
    drawCenteredText(tmBuf, 33, RGB565(255, 140, 80), 1);
  } else if (tmNow.tm_year > 120) {
    String evLabel;
    int daysUntil = getNextEventCountdown(evLabel);
    if (daysUntil > 0 && ((ms / 6000UL) % 3 == 2)) {
      char evBuf[20];
      snprintf(evBuf, sizeof(evBuf), "%dD %s", daysUntil, evLabel.c_str());
      drawCenteredText(evBuf, 33, RGB565(255, 200, 90), 1);
    } else {
      const char *WDAYS[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
      const char *MONS[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                              "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
      char dBuf[20];
      snprintf(dBuf, sizeof(dBuf), "%s %s %d",
               WDAYS[tmNow.tm_wday % 7], MONS[tmNow.tm_mon % 12], tmNow.tm_mday);
      drawCenteredText(dBuf, 33, colDate, 1);
    }
  }

  dma->drawFastHLine(4, 45, PANEL_W - 8, redSleep ? RGB565(60, 8, 8) : RGB565(30, 35, 45));

  if (redSleep) {
    panelPresent();
    return;
  }

  drawHourlySparkline();

  int savedCode = wCode;
  wCode = activeCode;
  drawWeatherIconAnim(4, 48, frameNo);
  wCode = savedCode;

  if (wAqi >= 0) {
    dma->fillRoundRect(PANEL_W - 6, 51, 4, 4, 1, aqiColor(wAqi));
  }

  uint8_t slot = (ms / 4000UL) % 3;
  dma->setTextSize(1);
  dma->setCursor(20, 49);

  if (slot == 1 && wAqi >= 0) {
    char aqBuf[16];
    snprintf(aqBuf, sizeof(aqBuf), "AQ %d", wAqi);
    dma->setTextColor(aqiColor(wAqi));
    dma->print(aqBuf);
  } else if (slot == 2 && !isnan(wGusts)) {
    char gBuf[16];
    snprintf(gBuf, sizeof(gBuf), "G%.0fkm", wGusts);
    dma->setTextColor(RGB565(130, 210, 255));
    dma->print(gBuf);
  } else if (!isnan(wTemp)) {
    char wBuf[16];
    snprintf(wBuf, sizeof(wBuf), "%.0f%c", tempDisp(wTemp), tempUnit());
    dma->setTextColor(C_TEMP);
    dma->print(wBuf);
  } else {
    dma->setTextColor(C_DATE);
    dma->print("--");
  }

  panelPresent();
}
