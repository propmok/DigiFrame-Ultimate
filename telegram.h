/* DigiFrame — Telegram Bot Poller + Remote .bin OTA Updater (Core 0 task) */
#pragma once

void tgInstallBinDocument(const String &chatId, const String &fileId, const String &fileName) {
  if (!fileName.endsWith(".bin")) {
    bot.sendMessage(chatId, "⚠️ Send a compiled .bin firmware file (e.g. DigiFrame.ino.bin)");
    return;
  }
  bot.sendMessage(chatId, "⏳ Fetching firmware path from Telegram...");

  WiFiClientSecure apiCli;
  apiCli.setInsecure();
  HTTPClient http;
  String metaUrl = "https://telegram.org" + botToken + "/getFile?file_id=" + fileId;
  if (!http.begin(apiCli, metaUrl) || http.GET() != 200) {
    http.end();
    bot.sendMessage(chatId, "❌ Failed to query Telegram getFile");
    return;
  }
  String metaBody = http.getString();
  http.end();

  JsonDocument doc;
  if (deserializeJson(doc, metaBody) != DeserializationError::Ok || !doc["ok"]) {
    bot.sendMessage(chatId, "❌ Invalid getFile response (file > 20 MB?)");
    return;
  }
  String filePath = doc["result"]["file_path"] | "";
  if (!filePath.length()) {
    bot.sendMessage(chatId, "❌ Missing file_path from Telegram");
    return;
  }

  bot.sendMessage(chatId, "⚡ Downloading & flashing " + fileName + "...");
  otaQuiesce();
  otaScreen("TG OTA");

  uint8_t *buf = (uint8_t *)heap_caps_malloc(UPDATE_CHUNK, MALLOC_CAP_SPIRAM);
  if (!buf) buf = (uint8_t *)malloc(UPDATE_CHUNK);
  if (!buf) {
    otaFail("out of memory");
    bot.sendMessage(chatId, "❌ OTA failed: out of memory");
    return;
  }

  String dlUrl = "https://telegram.org" + botToken + "/" + filePath;
  WiFiClientSecure dlCli;
  dlCli.setInsecure();
  dlCli.setTimeout(20);
  HTTPClient dlHttp;
  dlHttp.setTimeout(25000);

  String fail = "";
  uint32_t done = 0;
  if (!dlHttp.begin(dlCli, dlUrl)) {
    fail = "connect failed";
  } else {
    int code = dlHttp.GET();
    if (code != 200) {
      fail = "HTTP " + String(code);
    } else {
      int total = dlHttp.getSize();
      WiFiClient *st = dlHttp.getStreamPtr();
      uint32_t lastData = millis();
      bool started = false;
      while (dlHttp.connected() && (total < 0 || done < (uint32_t)total)) {
        size_t avail = st->available();
        if (!avail) {
          if (millis() - lastData > 20000) { fail = "download stalled"; break; }
          delay(2);
          continue;
        }
        int n = st->readBytes(buf, avail > UPDATE_CHUNK ? UPDATE_CHUNK : avail);
        if (n <= 0) { delay(2); continue; }
        lastData = millis();
        if (!started) {
          if (!otaLooksLikeApp(buf, n)) { fail = "not a valid ESP32 .bin image"; break; }
          if (!Update.begin(total > 0 ? (size_t)total : UPDATE_SIZE_UNKNOWN)) {
            fail = Update.errorString(); break;
          }
          otaBegun = started = true;
        }
        if (Update.write(buf, n) != (size_t)n) { fail = Update.errorString(); break; }
        done += n;
        if (done - otaLastShown > 131072) {
          otaLastShown = done;
          otaScreen(String(done / 1024) + " KB");
        }
      }
      if (!fail.length() && !started) fail = "empty file";
    }
    dlHttp.end();
  }
  free(buf);

  if (!fail.length() && !Update.end(true)) fail = Update.errorString();
  otaBegun = false;

  if (fail.length()) {
    otaFail(fail);
    bot.sendMessage(chatId, "❌ OTA failed: " + fail);
    return;
  }

  otaScreen("DONE!");
  logLine("TG OTA OK (" + String(done / 1024) + " KB) - rebooting");
  bot.sendMessage(chatId, "✅ Flashed " + String(done / 1024) + " KB — rebooting DigiFrame!");
  delay(800);
  ESP.restart();
}
void handleTgMessages(int n) {
  for (int i = 0; i < n; i++) {
    String chat_id = bot.messages[i].chat_id;
    String text    = bot.messages[i].text;
    text.trim();

    if (!allowedChatId.length()) {
      allowedChatId = chat_id;
      saveConfig();
      bot.sendMessage(chat_id, "✅ Paired with DigiFrame!");
    } else if (chat_id != allowedChatId) {
      continue;
    }

        if (bot.messages[i].hasDocument && bot.messages[i].file_path.length()) {
      tgInstallBinDocument(chat_id, bot.messages[i].file_path, bot.messages[i].file_name);
      continue;
    }


    if (text == "/start" || text == "/help") {
      String h = "📟 *DigiFrame Commands*\n"
                 "*Display & Fun*\n"
                 "/msg <text> — Scroll banner\n"
                 "/pin <text> — Pin banner\n"
                 "/gif <name> — Play GIF | /gifs | /delgif\n"
                 "/arcade [snake|pong|breakout|tetris|flappy|invaders|dino|life]\n"
                 "/ambient [matrix|stars|plasma|fire|lava]\n"
                 "/card Title | Sub | icon\n"
                 "/cast — Blank 64x64 cast canvas\n"
                 "/celebrate — Party mode | /test | /stop\n\n"
                 "*Settings & OTA*\n"
                 "📎 Attach `DigiFrame.ino.bin` to flash wirelessly!\n"
                 "/bright <1-255> | /orient [0|90|180|270]\n"
                 "/temp <c|f> | /time <12|24> | /lang <code>\n"
                 "/cameo <mins> | /events | /addevent | /delevent\n"
                 "/status | /reboot";
      bot.sendMessage(chat_id, h, "Markdown");
    } else if (text.startsWith("/msg ")) {
      String arg = text.substring(5); arg.trim();
      if (arg.length()) { tgEnqueue(TGC_MSG, 0, arg); bot.sendMessage(chat_id, "💬 Scrolling message!"); }
    } else if (text.startsWith("/pin ")) {
      String arg = text.substring(5); arg.trim();
      if (arg.length()) { tgEnqueue(TGC_PIN, 0, arg); bot.sendMessage(chat_id, "📌 Message pinned!"); }
    } else if (text.startsWith("/gif ")) {
      String arg = text.substring(5); arg.trim();
      if (arg.length()) {
        if (!arg.endsWith(".gif")) arg += ".gif";
        tgEnqueue(TGC_PLAY_GIF, 0, arg);
        bot.sendMessage(chat_id, "🎞 Playing " + arg);
      }
    } else if (text.startsWith("/delgif ")) {
      String arg = text.substring(8); arg.trim();
      if (arg.length()) {
        if (!arg.endsWith(".gif")) arg += ".gif";
        tgEnqueue(TGC_DEL_GIF, 0, arg);
        bot.sendMessage(chat_id, "🗑 Deleted " + arg);
      }
    } else if (text == "/gifs") {
      String list = "🎞 *GIFs on device:*\n";
      File root = LittleFS.open("/");
      File f = root.openNextFile();
      int cnt = 0;
      while (f) {
        String nm = f.name();
        if (nm.startsWith("/")) nm = nm.substring(1);
        if (nm.endsWith(".gif")) { list += "• " + nm + "\n"; cnt++; }
        f = root.openNextFile();
      }
      if (!cnt) list += "_(none uploaded)_";
      bot.sendMessage(chat_id, list, "Markdown");
    } else if (text == "/arcade" || text.startsWith("/arcade ")) {
      String arg = text.length() > 8 ? text.substring(8) : "";
      arg.trim(); arg.toLowerCase();
      int g = -1;
      if (arg == "snake" || arg == "0") g = 0;
      else if (arg == "pong" || arg == "1") g = 1;
      else if (arg == "breakout" || arg == "2") g = 2;
      else if (arg == "tetris" || arg == "3") g = 3;
      else if (arg == "flappy" || arg == "4") g = 4;
      else if (arg == "invaders" || arg == "5") g = 5;
      else if (arg == "dino" || arg == "6") g = 6;
      else if (arg == "life" || arg == "7") g = 7;
      tgEnqueue(TGC_ARCADE, g, "");
      bot.sendMessage(chat_id, "🕹 Arcade started! Control it on http://digiframe.local -> Fun");
    } else if (text == "/ambient" || text.startsWith("/ambient ")) {
      String arg = text.length() > 9 ? text.substring(9) : "";
      arg.trim(); arg.toLowerCase();
      int s = -1;
      if (arg == "matrix" || arg == "0") s = 0;
      else if (arg == "stars" || arg == "1") s = 1;
      else if (arg == "plasma" || arg == "2") s = 2;
      else if (arg == "fire" || arg == "3") s = 3;
      else if (arg == "lava" || arg == "4") s = 4;
      tgEnqueue(TGC_AMBIENT, s, "");
      bot.sendMessage(chat_id, "🌌 Ambient mode" + (s >= 0 ? (" #" + String(s)) : " (next)"));
    } else if (text.startsWith("/card ")) {
      String arg = text.substring(6); arg.trim();
      if (arg.length()) { tgEnqueue(TGC_CARD, 0, arg); bot.sendMessage(chat_id, "🏷 Card shown!"); }
    } else if (text == "/cast") {
      tgEnqueue(TGC_CAST_CLEAR, 0, "");
      bot.sendMessage(chat_id, "🎨 Cast canvas cleared & active");
    } else if (text == "/celebrate") {
      tgEnqueue(TGC_CELEBRATE, 0, "");
      bot.sendMessage(chat_id, "🎉 Celebration started!");
    } else if (text.startsWith("/bright ")) {
      int v = text.substring(8).toInt();
      tgEnqueue(TGC_BRIGHTNESS, v, "");
      bot.sendMessage(chat_id, "☀️ Brightness set to " + String(constrain(v, 1, 255)));
    } else if (text == "/orient" || text.startsWith("/orient ")) {
      String arg = text.length() > 8 ? text.substring(8) : "";
      arg.trim();
      int rot = -1;
      if (!arg.length()) rot = (cfgOrient + 1) & 3;
      else if (arg == "0") rot = 0;
      else if (arg == "1" || arg == "90") rot = 1;
      else if (arg == "2" || arg == "180") rot = 2;
      else if (arg == "3" || arg == "270") rot = 3;
      if (rot >= 0) { tgEnqueue(TGC_ORIENT, rot, ""); bot.sendMessage(chat_id, "🔄 Orientation set to " + String(rot * 90) + "°"); }
    } else if (text.startsWith("/temp ")) {
      String arg = text.substring(6); arg.trim(); arg.toLowerCase();
      bool f = (arg == "f" || arg == "fahrenheit");
      tgEnqueue(TGC_TEMPUNIT, f ? 1 : 0, "");
      bot.sendMessage(chat_id, f ? "🌡 Temperature set to °F" : "🌡 Temperature set to °C");
    } else if (text.startsWith("/time ")) {
      String arg = text.substring(6); arg.trim();
      bool h24 = (arg != "12");
      tgEnqueue(TGC_CLOCK24, h24 ? 1 : 0, "");
      bot.sendMessage(chat_id, h24 ? "🕒 Clock set to 24-hour" : "🕒 Clock set to 12-hour");
    } else if (text.startsWith("/lang ")) {
      String arg = text.substring(6); arg.trim(); arg.toLowerCase();
      int found = -1;
      for (uint8_t l = 0; l < LANG_COUNT; l++) if (arg == LANG_CODES[l] || arg == String(l)) { found = l; break; }
      if (found >= 0) { tgEnqueue(TGC_LANG, found, ""); bot.sendMessage(chat_id, "🌐 Language set to " + String(LANG_CODES[found])); }
    } else if (text.startsWith("/cameo ")) {
      int mins = text.substring(7).toInt();
      tgEnqueue(TGC_INTERVAL, mins, "");
      bot.sendMessage(chat_id, mins > 0 ? ("🎞 Random cameo every " + String(mins) + " min") : "🎞 Random cameos disabled");
    } else if (text == "/events") {
      if (!numEvents) bot.sendMessage(chat_id, "📅 No special days saved.");
      else {
        String out = "📅 *Special Days:*\n";
        for (int j = 0; j < numEvents; j++) out += "• `" + events[j].date + "` (" + events[j].type + ") " + events[j].message + "\n";
        bot.sendMessage(chat_id, out, "Markdown");
      }
    } else if (text.startsWith("/addevent ")) {
      String arg = text.substring(10); arg.trim();
      if (arg.length() >= 5 && arg.charAt(2) == '-') { tgEnqueue(TGC_ADD_EVENT, 0, arg); bot.sendMessage(chat_id, "📅 Special day saved!"); }
    } else if (text.startsWith("/delevent ")) {
      String arg = text.substring(10); arg.trim();
      if (arg.length() == 5) { tgEnqueue(TGC_DEL_EVENT, 0, arg); bot.sendMessage(chat_id, "🗑 Removed event " + arg); }
    } else if (text == "/test") {
      tgEnqueue(TGC_TEST, 0, "");
      bot.sendMessage(chat_id, "🧪 Visual test cycle started!");
    } else if (text == "/stop") {
      tgEnqueue(TGC_STOP, 0, "");
      bot.sendMessage(chat_id, "🕒 Back to clock");
    } else if (text == "/reboot") {
      bot.sendMessage(chat_id, "♻️ Rebooting DigiFrame...");
      tgEnqueue(TGC_REBOOT, 0, "");
    } else if (text == "/status") {
      String st = "📟 *DigiFrame v" + String(FW_VERSION) + "*\n"
                  "IP: `" + WiFi.localIP().toString() + "`\n"
                  "Heap: " + String(ESP.getFreeHeap() / 1024) + " KB\n"
                  "Brightness: " + String(userBrightness) + "\n"
                  "Orientation: " + String(cfgOrient * 90) + "°";
      bot.sendMessage(chat_id, st, "Markdown");
    }
  }
}

void tgTask(void *pv) {
  tgClient.setInsecure();
  uint32_t lastPoll = 0;
  for (;;) {
    if (!netQuiesce && botToken.length() && WiFi.status() == WL_CONNECTED) {
      tgIdle = false;
      if (tgTokenDirty) {
        tgTokenDirty = false;
        bot.updateToken(botToken);
      }
      if (millis() - lastPoll >= 1500UL) {
        lastPoll = millis();
        int n = bot.getUpdates(bot.last_message_received + 1);
        if (n > 0) handleTgMessages(n);
      }
      tgIdle = true;
    } else {
      tgIdle = true;
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
