/* DigiFrame — Weather, Sparkline, Air Quality, Aurora Kp, ISS Pass, Twitch/YouTube & RSS Poller */
#pragma once

int calcMoonPhaseIndex() {
  if (tmNow.tm_year <= 120) return 0;
  time_t now = time(nullptr);
  double days = (double)(now - 947182440L) / 86400.0;
  double cycle = fmod(days, 29.53058867);
  if (cycle < 0) cycle += 29.53058867;
  return (int)((cycle / 29.53058867) * 8.0 + 0.5) & 7;
}

void fetchWeather() {
  WiFiClient plain;
  HTTPClient http;
  http.setTimeout(8000);
  http.setReuse(false);

  // 1. Open-Meteo Current Weather + Wind Gusts + Next 12h Temp Sparkline (HTTP avoids 40KB TLS heap)
  String url = String("http://api.open-meteo.com/v1/forecast?latitude=") + cfgLat +
               "&longitude=" + cfgLon +
               "&current=temperature_2m,apparent_temperature,weather_code,wind_gusts_10m"
               "&hourly=temperature_2m&forecast_hours=12";
  int rc = -1;
  if (http.begin(plain, url)) {
    rc = http.GET();
    if (rc == 200) {
      JsonDocument doc(&psramJsonAlloc);
      if (deserializeJson(doc, http.getString()) == DeserializationError::Ok) {
        wTemp = doc["current"]["temperature_2m"].as<float>();
        wFeelsLike = doc["current"]["apparent_temperature"].as<float>();
        wCode = doc["current"]["weather_code"].as<int>();
        wGusts = doc["current"]["wind_gusts_10m"].as<float>();

        JsonArray arr = doc["hourly"]["temperature_2m"].as<JsonArray>();
        if (!arr.isNull() && arr.size() >= 12) {
          for (int i = 0; i < 12; i++) wHourly[i] = arr[i].as<float>();
          wHasHourly = true;
        }
      } else {
        logLine("Weather JSON parse fail");
      }
    } else {
      logLine("Weather HTTP fail: " + String(rc));
    }
  } else {
    logLine("Weather begin fail");
  }
  http.end();

  // 2. Open-Meteo Air Quality (HTTP avoids TLS heap exhaustion)
  String aqUrl = String("http://air-quality-api.open-meteo.com/v1/air-quality?latitude=") + cfgLat +
                 "&longitude=" + cfgLon + "&current=us_aqi,pm2_5";
  if (http.begin(plain, aqUrl)) {
    int arc = http.GET();
    if (arc == 200) {
      JsonDocument aqDoc(&psramJsonAlloc);
      if (deserializeJson(aqDoc, http.getString()) == DeserializationError::Ok) {
        wAqi = aqDoc["current"]["us_aqi"].as<int>();
        wPm25 = aqDoc["current"]["pm2_5"].as<float>();
        if (wAqi > 100 && !aqiAlerted) {
          aqiAlerted = true;
          tgEnqueueCard("AIR ALERT", "AQI " + String(wAqi) + " PM" + String((int)wPm25), "warn", "#ff7722", 12000);
        } else if (wAqi <= 90) {
          aqiAlerted = false;
        }
      }
    }
  }
  http.end();
  plain.stop();

  if (rc == 200 && !isnan(wTemp)) {
    logLine("Weather: " + String(wTemp, 1) + "C code=" + String(wCode) + " AQI=" + String(wAqi));
  }

  // 3. NOAA SWPC Planetary Kp Index (only attempt TLS when contiguous internal block allows)
  if (heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) >= 36000) {
    WiFiClientSecure c;
    c.setInsecure();
    HTTPClient kpHttp;
    kpHttp.setTimeout(8000);
    kpHttp.setReuse(false);
    if (kpHttp.begin(c, "https://services.swpc.noaa.gov/products/noaa-planetary-k-index.json") && kpHttp.GET() == 200) {
      String body = kpHttp.getString();
      int lastBracket = body.lastIndexOf('[');
      if (lastBracket > 0) {
        String tail = body.substring(lastBracket);
        int q1 = tail.indexOf("\",\"");
        if (q1 > 0) {
          int q2 = tail.indexOf('\"', q1 + 3);
          if (q2 > q1 + 3) {
            auroraKp = tail.substring(q1 + 3, q2).toFloat();
            if (cfgAuroraAlert && auroraKp >= 5.0f && !auroraAlerted) {
              auroraAlerted = true;
              tgEnqueueCard("AURORA!", "Kp " + String(auroraKp, 1) + " Look North", "star", "#33ff88", 15000);
            } else if (auroraKp < 4.5f) {
              auroraAlerted = false;
            }
          }
        }
      }
    }
    kpHttp.end();
  }
}
void checkIssOverhead() {
  if (!cfgIssAlert || tmNow.tm_year <= 120 || (tmNow.tm_hour >= 7 && tmNow.tm_hour < 18)) return;
  WiFiClient plain;
  HTTPClient http;
  http.setTimeout(8000);
  if (http.begin(plain, "http://api.open-notify.org/iss-now.json") && http.GET() == 200) {
    JsonDocument doc(&psramJsonAlloc);
    if (deserializeJson(doc, http.getString()) == DeserializationError::Ok) {
      float issLat = doc["iss_position"]["latitude"].as<float>();
      float issLon = doc["iss_position"]["longitude"].as<float>();
      float myLat = atof(cfgLat);
      float myLon = atof(cfgLon);
      float dLat = issLat - myLat;
      float dLon = (issLon - myLon) * cosf(myLat * 0.0174533f);
      float distDeg = sqrtf(dLat * dLat + dLon * dLon);
      if (distDeg <= 7.5f && !issAlerted) {
        issAlerted = true;
        tgEnqueueCard("ISS PASS", "Look Up Overhead!", "star", "#64dcff", 14000);
      } else if (distDeg > 12.0f) {
        issAlerted = false;
      }
    }
  }
  http.end();
}

void pollMediaFeeds() {
  WiFiClientSecure c;
  c.setInsecure();
  HTTPClient http;
  http.setTimeout(8000);

  if (twitchWatch.length()) {
    int start = 0;
    String foundLive = "";
    while (start < (int)twitchWatch.length()) {
      int comma = twitchWatch.indexOf(',', start);
      String entry = (comma >= 0) ? twitchWatch.substring(start, comma) : twitchWatch.substring(start);
      start = (comma >= 0) ? comma + 1 : twitchWatch.length();
      int colon = entry.indexOf(':');
      String user = (colon >= 0) ? entry.substring(0, colon) : entry;
      String gifHint = (colon >= 0) ? entry.substring(colon + 1) : "";
      user.trim(); user.toLowerCase(); gifHint.trim();
      if (!user.length()) continue;

      if (http.begin(c, "https://gql.twitch.tv/gql")) {
        http.addHeader("Client-ID", "kimne78kx3ncx6brgo4mv6wki5h1ko");
        http.addHeader("Content-Type", "application/json");
        String q = "{\"query\":\"query{user(login:\\\"" + user + "\\\"){displayName stream{title viewersCount}}}\"}";
        if (http.POST(q) == 200) {
          JsonDocument doc(&psramJsonAlloc);
          if (deserializeJson(doc, http.getString()) == DeserializationError::Ok) {
            JsonVariant st = doc["data"]["user"]["stream"];
            if (!st.isNull()) {
              String dName = doc["data"]["user"]["displayName"] | user;
              String title = st["title"] | "Live Stream";
              foundLive = dName;
              if (twitchLiveNow != dName) {
                twitchLiveNow = dName;
                tgEnqueue(TGC_TWITCH_ALERT, 0, user + "|" + dName + ": " + title + "|" + gifHint);
              }
              http.end();
              break;
            }
          }
        }
        http.end();
      }
    }
    if (!foundLive.length()) twitchLiveNow = "";
  }

  if (ytChannelId.length()) {
    String rssUrl = "https://www.youtube.com/feeds/videos.xml?channel_id=" + ytChannelId;
    if (http.begin(c, rssUrl) && http.GET() == 200) {
      String xml = http.getString();
      int v1 = xml.indexOf("<yt:videoId>");
      int v2 = xml.indexOf("</yt:videoId>");
      if (v1 > 0 && v2 > v1) {
        String vid = xml.substring(v1 + 12, v2);
        int t1 = xml.indexOf("<title>", v2);
        int t2 = xml.indexOf("</title>", t1);
        String title = (t1 > 0 && t2 > t1) ? xml.substring(t1 + 7, t2) : "New Upload";
        if (ytLastVideoId.length() && ytLastVideoId != vid) {
          ytLiveOrNewTitle = title;
          tgEnqueueCard("NEW YOUTUBE", title, "play", "#ff2222", 14000);
        }
        ytLastVideoId = vid;
      }
    }
    http.end();
  }

  if (rssFeedUrl.length()) {
    if (http.begin(c, rssFeedUrl) && http.GET() == 200) {
      String xml = http.getString();
      int itemPos = xml.indexOf("<item>");
      if (itemPos > 0) {
        int t1 = xml.indexOf("<title>", itemPos);
        int t2 = xml.indexOf("</title>", t1);
        if (t1 > 0 && t2 > t1) {
          String hl = xml.substring(t1 + 7, t2);
          hl.replace("<![CDATA[", "");
          hl.replace("]]>", "");
          hl.trim();
          if (hl.length() && rssLastTitle.length() && rssLastTitle != hl) {
            tgEnqueue(TGC_MSG, 0, "NEWS: " + hl);
          }
          rssLastTitle = hl;
        }
      }
    }
    http.end();
  }
}

uint16_t aqiColor(int aqi) {
  if (aqi < 0)    return RGB565(130, 140, 155);
  if (aqi <= 50)  return RGB565(60, 230, 110);
  if (aqi <= 100) return RGB565(250, 215, 60);
  if (aqi <= 150) return RGB565(255, 130, 40);
  if (aqi <= 200) return RGB565(245, 50, 60);
  return RGB565(190, 60, 240);
}

void drawWeatherIconAnim(int x, int y, uint32_t f) {
  if (wCode < 0) return;
  bool night = (tmNow.tm_hour >= 20 || tmNow.tm_hour < 5);
  uint16_t SUN1 = dma->color565(255, 214, 90), SUN2 = dma->color565(255, 160, 70);
  uint16_t CL1  = dma->color565(225, 230, 245), CL2 = dma->color565(150, 160, 180);
  uint16_t BLU  = dma->color565(110, 180, 255), WHT = dma->color565(235, 240, 250);
  uint16_t BOLT = dma->color565(255, 220, 80),  MOON = dma->color565(225, 228, 240);

  if (wCode == 0) {
    if (night) {
      int phase = calcMoonPhaseIndex();
      dma->fillCircle(x + 5, y + 4, 3, MOON);
      if (phase != 4) {
        int shift = (phase < 4) ? (2 + phase) : -(10 - phase);
        dma->fillCircle(x + 5 + shift, y + 3, 3, 0);
      }
      if ((f / 8) % 2) dma->drawPixel(x + 10, y + 1, WHT);
      else             dma->drawPixel(x + 1, y + 7, WHT);
    } else {
      dma->fillCircle(x + 5, y + 4, 2, SUN1);
      dma->drawPixel(x + 5, y + 4, SUN2);
      if ((f / 6) % 2) {
        dma->drawPixel(x + 5, y, SUN1); dma->drawPixel(x + 5, y + 8, SUN1);
        dma->drawPixel(x + 1, y + 4, SUN1); dma->drawPixel(x + 9, y + 4, SUN1);
      } else {
        dma->drawPixel(x + 2, y + 1, SUN2); dma->drawPixel(x + 8, y + 1, SUN2);
        dma->drawPixel(x + 2, y + 7, SUN2); dma->drawPixel(x + 8, y + 7, SUN2);
      }
    }
  } else if (wCode <= 3) {
    dma->fillCircle(x + 3, y + 3, 2, SUN1);
    int d = (f / 10) % 4; if (d == 3) d = 1;
    dma->fillRoundRect(x + 2 + d, y + 4, 8, 4, 2, CL1);
    dma->drawFastHLine(x + 3 + d, y + 7, 6, CL2);
  } else if (wCode <= 48) {
    for (int b = 0; b < 3; b++) {
      int off = ((f / 8) + b * 2) % 4;
      dma->drawFastHLine(x + off, y + 2 + b * 3, 7, (b % 2) ? CL2 : CL1);
    }
  } else if (wCode <= 67 || (wCode >= 80 && wCode <= 82)) {
    dma->fillRoundRect(x + 1, y, 9, 4, 2, CL1);
    dma->drawFastHLine(x + 2, y + 3, 7, CL2);
    for (int k = 0; k < 3; k++) {
      int ry = y + 5 + (int)((f / 3 + k * 2) % 5);
      dma->drawPixel(x + 2 + k * 3, ry, BLU);
    }
  } else if (wCode <= 86) {
    dma->fillRoundRect(x + 1, y, 9, 4, 2, CL1);
    dma->drawFastHLine(x + 2, y + 3, 7, CL2);
    for (int k = 0; k < 3; k++) {
      int ry = y + 5 + (int)((f / 5 + k * 2) % 5);
      dma->drawPixel(x + 2 + k * 3 + (int)((f / 7 + k) % 2), ry, WHT);
    }
  } else {
    dma->fillRoundRect(x + 1, y, 9, 4, 2, CL2);
    if ((f / 5) % 3 != 0) {
      dma->drawPixel(x + 5, y + 4, BOLT); dma->drawPixel(x + 4, y + 5, BOLT);
      dma->drawPixel(x + 5, y + 6, BOLT); dma->drawPixel(x + 4, y + 7, BOLT);
    }
  }
}

bool fetchAutoLocation() {
  WiFiClient plain;
  HTTPClient http;
  http.setTimeout(6000);
  if (!http.begin(plain, "http://ip-api.com/json/?fields=status,lat,lon,city,offset")) {
    return false;
  }
  bool ok = false;
  if (http.GET() == 200) {
    JsonDocument doc(&psramJsonAlloc);
    if (deserializeJson(doc, http.getString()) == DeserializationError::Ok &&
        doc["status"] == "success" &&
        doc["lat"].is<float>() && doc["lon"].is<float>()) {
      float lat = doc["lat"].as<float>();
      float lon = doc["lon"].as<float>();
      int off   = doc["offset"] | currentUtcOffsetSec();
      String city = doc["city"] | "";
      tgEnqueue(TGC_AUTOLOC, off, String(lat, 4) + "," + String(lon, 4), 0, city);
      ok = true;
    }
  }
  http.end();
  return ok;
}

void checkRocketLaunch() {
  if (!cfgRocketAlert && nextLaunchTxt.length() > 0) return;
  WiFiClientSecure c;
  c.setInsecure();
  HTTPClient http;
  http.setTimeout(8000);
  http.setReuse(false);
  if (http.begin(c, "https://ll.thespacedevs.com/2.2.0/launch/upcoming/?limit=1&mode=list") && http.GET() == 200) {
    JsonDocument doc(&psramJsonAlloc);
    if (deserializeJson(doc, http.getString()) == DeserializationError::Ok) {
      JsonObject first = doc["results"][0];
      const char *nm = first["name"] | "";
      const char *net = first["net"] | "";
      if (*nm && *net) {
        int Y = 0, M = 0, D = 0, hh = 0, mm = 0, ss = 0;
        if (sscanf(net, "%d-%d-%dT%d:%d:%d", &Y, &M, &D, &hh, &mm, &ss) == 6) {
          struct tm lt = {};
          lt.tm_year = Y - 1900; lt.tm_mon = M - 1; lt.tm_mday = D;
          lt.tm_hour = hh; lt.tm_min = mm; lt.tm_sec = ss;
          // Convert UTC struct tm manually to epoch
          int yr = Y;
          int mon = M;
          if (mon <= 2) { yr--; mon += 12; }
          long days = 365L * yr + yr / 4 - yr / 100 + yr / 400 + (153L * (mon - 3) + 2) / 5 + D - 719469L;
          time_t launchEp = (time_t)days * 86400L + hh * 3600L + mm * 60L + ss;
          time_t nowEp = time(nullptr);
          long diffMin = (long)((launchEp - nowEp) / 60L);
          String shortNm = String(nm);
          int bar = shortNm.indexOf('|');
          if (bar > 0) shortNm = shortNm.substring(bar + 1);
          shortNm.trim();
          if (shortNm.length() > 26) shortNm = shortNm.substring(0, 26);
          if (diffMin >= -10 && diffMin <= 1440) {
            nextLaunchTxt = shortNm + " T-" + String(max(0L, diffMin)) + "m";
          } else {
            nextLaunchTxt = shortNm + " " + String(net).substring(5, 16);
          }
          static String lastLaunchAlert = "";
          if (cfgRocketAlert && diffMin >= 0 && diffMin <= 45 && lastLaunchAlert != String(net)) {
            lastLaunchAlert = String(net);
            tgEnqueueCard("ROCKET T-" + String(diffMin) + "m", shortNm, "bolt", "#ff8c32", 16000);
          }
        }
      }
    }
  }
  http.end();
}

void checkFlightOverhead() {
  if (!cfgFlightAlert) return;
  WiFiClientSecure c;
  c.setInsecure();
  HTTPClient http;
  http.setTimeout(7000);
  http.setReuse(false);
  String url = String("https://api.adsb.lol/v2/lat/") + cfgLat + "/lon/" + cfgLon + "/dist/5";
  if (http.begin(c, url) && http.GET() == 200) {
    JsonDocument doc(&psramJsonAlloc);
    if (deserializeJson(doc, http.getString()) == DeserializationError::Ok) {
      JsonArray ac = doc["ac"];
      if (ac.size() > 0) {
        JsonObject p = ac[0];
        String cs = String((const char *)(p["flight"] | p["hex"] | "PLANE"));
        cs.trim();
        String hex = String((const char *)(p["hex"] | ""));
        int alt = p["alt_baro"] | 0;
        if (cs.length() && hex != lastFlightHex) {
          lastFlightHex = hex;
          String sub = cs + (alt > 0 ? (" " + String(alt) + "ft") : "");
          tgEnqueueCard("FLIGHT OVERHEAD", sub, "star", "#38c8ff", 14000);
        }
      }
    }
  }
  http.end();
}

void weatherTask(void *pv) {
  (void)pv;
  uint32_t lastWeather = 0, lastMedia = 0, lastIss = 0, lastAutoLocTry = 0, lastRocket = 0, lastFlight = 0;
  bool autoLocDone = false;
  for (;;) {
    if (!netQuiesce && mode != MODE_CAST && WiFi.status() == WL_CONNECTED) {
      uint32_t ms = millis();
      if (autoLocNow || (cfgAutoLoc && !autoLocDone && (!lastAutoLocTry || ms - lastAutoLocTry >= 60000UL))) {
        weatherIdle = false;
        autoLocNow = false;
        lastAutoLocTry = ms;
        if (fetchAutoLocation()) autoLocDone = true;
        weatherIdle = true;
      }
      uint32_t weatherPeriod = (wCode < 0) ? 60000UL : 900000UL;
      if (weatherNow || !lastWeather || (ms - lastWeather >= weatherPeriod)) {
        weatherIdle = false; weatherNow = false; lastWeather = ms;
        fetchWeather();
        weatherIdle = true;
      }
      if ((twitchWatch.length() || ytChannelId.length() || rssFeedUrl.length()) &&
          (!lastMedia || (ms - lastMedia >= 180000UL))) {
        weatherIdle = false; lastMedia = ms;
        pollMediaFeeds();
        weatherIdle = true;
      }
      if (!lastIss || (ms - lastIss >= 120000UL)) {
        weatherIdle = false; lastIss = ms;
        checkIssOverhead();
        weatherIdle = true;
      }
      if (!lastRocket || (ms - lastRocket >= 1800000UL)) {
        weatherIdle = false; lastRocket = ms;
        checkRocketLaunch();
        weatherIdle = true;
      }
      if (cfgFlightAlert && (!lastFlight || (ms - lastFlight >= 60000UL))) {
        weatherIdle = false; lastFlight = ms;
        checkFlightOverhead();
        weatherIdle = true;
      }
    } else {
      weatherIdle = true;
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
