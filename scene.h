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
  bool redSleep = cfgNightRed && (tmNow.tm_year > 120) &&
                  isHourInRange(hNow, cfgNightStartHr, cfgNightEndHr);

  bool hasNotifBar = (!redSleep && cfgNotifBar != 0 && notifActiveCount() > 0);
  bool topBar = hasNotifBar && (cfgNotifBar == 1);
  bool botBar = hasNotifBar && (cfgNotifBar == 2);

  int activeCode = (devWCode >= 0) ? devWCode : wCode;
  if (!redSleep && cfgShowParticles && cfgClockStyle != 1) drawClockWeatherParticles(activeCode, isNight);

  if (tmNow.tm_year > 120 && tmNow.tm_min == 0 && tmNow.tm_sec < 3 && !redSleep && !topBar) {
    int shimmerX = (frameNo * 4) % PANEL_W;
    dma->drawFastHLine(0, 0, PANEL_W, RGB565(25, 45, 70));
    dma->drawFastHLine(shimmerX, 0, 12, C_ACCENT);
  }

  if (auroraKp >= 4.0f && !redSleep && !topBar) {
    uint16_t aurCol = ((frameNo / 8) % 2) ? RGB565(40, 255, 120) : RGB565(15, 130, 65);
    dma->fillRect(1, 1, 2, 2, aurCol);
  }
  if (twitchLiveNow.length() && !redSleep && !topBar) {
    dma->fillRect(PANEL_W - 3, 1, 2, 2, RGB565(160, 70, 255));
  }
  if ((stickyNote.length() || stickyStreak > 0) && !redSleep && !topBar) {
    dma->fillRect(PANEL_W - 7, 1, 2, 2, RGB565(255, 195, 65));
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
  uint16_t colTemp = redSleep ? RGB565(120, 10, 10) : C_TEMP;

  uint32_t ms = millis();
  if (timerEndMs > 0 && ms >= timerEndMs) {
    if (pomLoop && pomWorkSec > 0 && pomBreakSec > 0) {
      pomIsBreak = !pomIsBreak;
      uint16_t nextSec = pomIsBreak ? pomBreakSec : pomWorkSec;
      timerTotalMs = (uint32_t)nextSec * 1000UL;
      timerEndMs   = ms + timerTotalMs;
      startCard(pomIsBreak ? "BREAK TIME!" : "FOCUS TIME!",
                String(nextSec / 60) + " MIN LOOP",
                pomIsBreak ? "sun" : "bolt",
                pomIsBreak ? "#3ce66e" : "#ff5078",
                6);
    } else {
      timerEndMs = 0; timerTotalMs = 0; pomLoop = false; pomIsBreak = false;
      startCard("TIMER", "TIME UP!", "star", "#ff6644", 12);
    }
    panelPresent();
    return;
  }

  auto drawWeatherVal = [&](int x, int y, bool forceTemp) {
    uint8_t slot = (!forceTemp && cfgShowAqiRot) ? ((ms / 4000UL) % 3) : 0;
    dma->setTextSize(1);
    dma->setCursor(x, y);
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
      dma->setTextColor(colTemp);
      dma->print(wBuf);
    } else {
      dma->setTextColor(colDate);
      dma->print("--");
    }
  };

  if (cfgClockStyle == 3 && !redSleep) {
    // Style 3: Analog dial
    int cx = 32;
    int cy = topBar ? 35 : (botBar ? 27 : 31);
    int r  = (topBar || botBar) ? 22 : 25;
    dma->drawCircle(cx, cy, r, RGB565(35, 40, 55));
    for (int i = 0; i < 12; i++) {
      float a = i * 0.523599f - 1.570796f;
      int x0 = cx + (int)roundf(cosf(a) * (r - 2));
      int y0 = cy + (int)roundf(sinf(a) * (r - 2));
      int x1 = cx + (int)roundf(cosf(a) * r);
      int y1 = cy + (int)roundf(sinf(a) * r);
      dma->drawLine(x0, y0, x1, y1, (i % 3 == 0) ? colAcc : colDate);
    }
    if (tmNow.tm_year > 120) {
      float ha = ((hNow % 12) + mNow / 60.0f) * 0.523599f - 1.570796f;
      float ma = (mNow + tmNow.tm_sec / 60.0f) * 0.104720f - 1.570796f;
      float sa = tmNow.tm_sec * 0.104720f - 1.570796f;
      dma->drawLine(cx, cy, cx + (int)roundf(cosf(ha) * (r * 0.52f)), cy + (int)roundf(sinf(ha) * (r * 0.52f)), colTime);
      dma->drawLine(cx, cy, cx + (int)roundf(cosf(ma) * (r * 0.78f)), cy + (int)roundf(sinf(ma) * (r * 0.78f)), colAcc);
      if (cfgShowSecBar) {
        dma->drawLine(cx, cy, cx + (int)roundf(cosf(sa) * (r * 0.85f)), cy + (int)roundf(sinf(sa) * (r * 0.85f)), RGB565(255, 80, 80));
      }
      dma->fillCircle(cx, cy, 1, colTime);
    }
    if (!isnan(wTemp)) {
      char wBuf[10];
      snprintf(wBuf, sizeof(wBuf), "%.0f%c", tempDisp(wTemp), tempUnit());
      dma->setTextSize(1);
      dma->setTextColor(colTemp);
      dma->setCursor(1, topBar ? 11 : 1);
      dma->print(wBuf);
    }
  } else if (cfgClockStyle == 1) {
    // Style 1: Minimal
    int ty = topBar ? 19 : (botBar ? 13 : 16);
    dma->setTextSize(2);
    dma->setTextWrap(false);
    int16_t x1, y1; uint16_t tw, th;
    dma->getTextBounds(tBuf, 0, ty, &x1, &y1, &tw, &th);
    int tx = (PANEL_W - (int)tw) / 2;
    if (!cfg24h && tx > 4) tx -= 3;
    dma->setTextColor(colTime);
    dma->setCursor(tx, ty);
    dma->print(tBuf);
    if (!cfg24h && tmNow.tm_year > 120) {
      dma->setTextSize(1);
      dma->setTextColor(colDate);
      dma->setCursor(tx + tw + 1, ty + 7);
      dma->print(isPm ? "P" : "A");
    }
    if (cfgShowSecBar && tmNow.tm_year > 120) {
      int barW = map(tmNow.tm_sec, 0, 59, 2, PANEL_W - 12);
      dma->drawFastHLine(6, ty + 18, barW, colAcc);
    }
    if (!redSleep) {
      int wy = botBar ? 40 : (topBar ? 46 : 44);
      int savedCode = wCode; wCode = activeCode;
      drawWeatherIconAnim(14, wy, frameNo);
      wCode = savedCode;
      drawWeatherVal(30, wy + 1, true);
    }
  } else if (cfgClockStyle == 2) {
    // Style 2: Detailed
    int ty = topBar ? 11 : 4;
    if (tmNow.tm_year > 120) {
      char fullT[14];
      int h = cfg24h ? hNow : ((hNow % 12) ? (hNow % 12) : 12);
      snprintf(fullT, sizeof(fullT), "%02d:%02d:%02d", h, mNow, tmNow.tm_sec);
      drawCenteredText(fullT, ty, colTime, 1);
      const char *WDAYS[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
      const char *MONS[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
      char dBuf[20];
      snprintf(dBuf, sizeof(dBuf), "%s %s %d", WDAYS[tmNow.tm_wday % 7], MONS[tmNow.tm_mon % 12], tmNow.tm_mday);
      drawCenteredText(dBuf, ty + 10, colDate, 1);
    } else {
      drawCenteredText("--:--:--", ty, colTime, 1);
    }
    if (!redSleep) {
      int wy = topBar ? 33 : (botBar ? 28 : 30);
      dma->drawFastHLine(4, wy - 3, PANEL_W - 8, RGB565(30, 35, 45));
      int savedCode = wCode; wCode = activeCode;
      drawWeatherIconAnim(3, wy, frameNo);
      wCode = savedCode;
      if (!isnan(wTemp)) {
        char wBuf[10]; snprintf(wBuf, sizeof(wBuf), "%.0f%c", tempDisp(wTemp), tempUnit());
        dma->setTextSize(1); dma->setTextColor(colTemp); dma->setCursor(17, wy + 1); dma->print(wBuf);
      }
      if (wAqi >= 0) {
        char aqBuf[10]; snprintf(aqBuf, sizeof(aqBuf), "Q%d", wAqi);
        dma->setTextSize(1); dma->setTextColor(aqiColor(wAqi)); dma->setCursor(41, wy + 1); dma->print(aqBuf);
      }
      if (!botBar && cfgShowSpark) drawHourlySparkline();
      String evLabel; int dU = getNextEventCountdown(evLabel);
      if (dU > 0) {
        char evB[16]; snprintf(evB, sizeof(evB), "%dD %s", dU, evLabel.c_str());
        drawCenteredText(evB, botBar ? 43 : 45, colAcc, 1);
      }
    }
  } else {
    // Style 0: Classic
    int ty = topBar ? 11 : (botBar ? 5 : 8);
    dma->setTextSize(2);
    dma->setTextWrap(false);
    int16_t x1, y1; uint16_t tw, th;
    dma->getTextBounds(tBuf, 0, ty, &x1, &y1, &tw, &th);
    int tx = (PANEL_W - (int)tw) / 2;
    if (!cfg24h && tx > 4) tx -= 3;
    dma->setTextColor(colTime);
    dma->setCursor(tx, ty);
    dma->print(tBuf);

    if (!cfg24h && tmNow.tm_year > 120) {
      dma->setTextSize(1);
      dma->setTextColor(colDate);
      dma->setCursor(tx + tw + 1, ty + 7);
      dma->print(isPm ? "P" : "A");
    }

    int barY = ty + 18;
    if (timerEndMs > 0) {
      uint32_t rem = timerEndMs - ms;
      int barW = (timerTotalMs > 0) ? (int)((rem * (PANEL_W - 4)) / timerTotalMs) : 0;
      dma->drawFastHLine(2, barY, PANEL_W - 4, RGB565(40, 20, 20));
      dma->drawFastHLine(2, barY, constrain(barW, 1, PANEL_W - 4), RGB565(255, 90, 60));
    } else if (cfgShowSecBar && tmNow.tm_year > 120) {
      int barW = map(tmNow.tm_sec, 0, 59, 2, PANEL_W - 4);
      dma->drawFastHLine(2, barY, PANEL_W - 4, RGB565(25, 30, 40));
      dma->drawFastHLine(2, barY, barW, colAcc);
    }

    int dateY = ty + 24;
    if (timerEndMs > ms) {
      uint32_t secLeft = (timerEndMs - ms + 999) / 1000;
      char tmBuf[20];
      snprintf(tmBuf, sizeof(tmBuf), "TMR %02lu:%02lu", secLeft / 60, secLeft % 60);
      drawCenteredText(tmBuf, dateY, RGB565(255, 140, 80), 1);
    } else if (tmNow.tm_year > 120) {
      String evLabel;
      int daysUntil = getNextEventCountdown(evLabel);
      if (daysUntil > 0 && ((ms / 6000UL) % 3 == 2)) {
        char evBuf[20];
        snprintf(evBuf, sizeof(evBuf), "%dD %s", daysUntil, evLabel.c_str());
        drawCenteredText(evBuf, dateY, RGB565(255, 200, 90), 1);
      } else {
        const char *WDAYS[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
        const char *MONS[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
        char dBuf[20];
        snprintf(dBuf, sizeof(dBuf), "%s %s %d",
                 WDAYS[tmNow.tm_wday % 7], MONS[tmNow.tm_mon % 12], tmNow.tm_mday);
        drawCenteredText(dBuf, dateY, colDate, 1);
      }
    }

    int divY = ty + 35;
    dma->drawFastHLine(4, divY, PANEL_W - 8, redSleep ? RGB565(60, 8, 8) : RGB565(30, 35, 45));

    if (!redSleep) {
      if (!botBar && cfgShowSpark) drawHourlySparkline();
      int wy = divY + 2;
      int savedCode = wCode;
      wCode = activeCode;
      drawWeatherIconAnim(4, wy, frameNo);
      wCode = savedCode;
      if (wAqi >= 0) dma->fillRoundRect(PANEL_W - 6, wy + 3, 4, 4, 1, aqiColor(wAqi));
      drawWeatherVal(20, wy + 1, false);
    }
  }

  if (topBar) drawClockNotifBar(0);
  else if (botBar) drawClockNotifBar(PANEL_H - 9);

  panelPresent();
}
