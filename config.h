/* DigiFrame — user config + pin map (compile-time DEFAULTS; runtime overrides live in /config.json on LittleFS) */
#pragma once

/**********************  1. USER CONFIG  ******************************/
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// Create a bot with @BotFather on Telegram, paste the token here.
#define BOT_TOKEN "YOUR_BOT_TOKEN"
// Send /start to your bot, then visit
// https://telegram.org<TOKEN>/getUpdates to find your chat id.
// Only THIS chat id can control the frame (security!).
#define ALLOWED_CHAT_ID "YOUR_CHAT_ID"

#define TZ_OFFSET_SEC 19800 // default UTC+5:30 (override at runtime)
/* A POSIX time-zone rule, e.g. "CET-1CEST,M3.5.0,M10.5.0/3" (Berlin/Paris)
   — with one set, summer time switches by itself and TZ_OFFSET_SEC is
   ignored. "" = the fixed offset above. Runtime-editable (`tzRule`). */
#define TZ_RULE ""
#define LATITUDE "12.97"    // default location — set your own from the dashboard
#define LONGITUDE "77.59"

#define DAY_BRIGHTNESS 100  // 0-255
#define NIGHT_BRIGHTNESS 3  // midnight sleep glow — very dim (1 = dimmest visible)
#define CELEBRATE_BRIGHTNESS 140  // brightness during a special-day celebration
#define NIGHT_START_HR 0 // 00:00
#define NIGHT_END_HR 7   // 07:00
#define MSG_MINUTES 10   // how long /msg scrolls

/* ---- setup hotspot: started when WiFi can't connect. The panel shows a
   QR code that joins this network; a captive portal then opens the
   config page (http://192.168.4.1) to set the real WiFi. ---- */
#define AP_SSID "DigiFrame"
#define AP_PASS "digiframe123" // >= 8 chars (WPA2)
#define WIFI_FAIL_PORTAL_MIN 5 // runtime outage (min) before portal reopens

/* ---- saved networks (/wifi.json, most recently connected first). The
   frame remembers this many and joins whichever is in range. The newest
   one also carries the BSSID + channel it last associated on, so a normal
   boot skips the scan entirely (WIFI_FAST_MS); only if that fails does it
   scan and try every visible saved network, strongest first. ---- */
#define WIFI_SAVED_MAX     5
#define WIFI_FAST_MS       5000   // budget for the no-scan fast reconnect
#define WIFI_ROAM_AFTER_MS 30000  // runtime outage before looking for another saved network

/* ---- cloud dashboard. NOT currently used by the firmware: the setup QR
   now encodes a WIFI: hotspot-join payload, because an https:// page cannot
   call this device's http:// LAN API (browser mixed-content rules). Reaching
   the frame from a cloud page requires an outbound relay connection from the
   device — reserved here for that work. Setup and LAN control both go
   through the on-device dashboard (hotspot -> http://192.168.4.1, or
   http://digiframe.local once on your network). ---- */
#define CLOUD_SITE_URL "https://pages.dev"

/* ---- firmware version + one-click update (updater.h) ------------------
   FW_VERSION is what the dashboard shows and what the update check compares
   against. The single source of truth is the **git tag**: the release
   workflow rewrites this line from ${GITHUB_REF_NAME} before it compiles, so
   a tagged build always reports its own tag and this checked-in value is only
   what a local build calls itself. Keep it plain "major.minor.patch". */
#define FW_VERSION           "1.2.0"
#define UPDATE_REPO          "manoharc07/DigiFrame"
#define UPDATE_ASSET_SUFFIX  "-update.bin"
#define UPDATE_CHUNK         4096               // download -> Update.write block

/* ---- Home Assistant integration over MQTT (all overridable at runtime from
   the dashboard). Off by default so non-HA users are unaffected. Point
   MQTT_HOST at your broker (e.g. the Mosquitto add-on) and enable it. The
   clock announces itself to Home Assistant via MQTT discovery. ---- */
#define MQTT_ENABLE false
#define MQTT_HOST ""          // broker IP/hostname, e.g. "192.168.1.10"
#define MQTT_PORT 1883
#define MQTT_USER ""
#define MQTT_PASS ""

/* ---- render loop / core-1 pacing ---- */
#define RENDER_FPS      15   // content frame rate (see FRAME_MS in globals.h)
#define NET_SERVICE_MS   2   // how often loop() polls the WebServer + WiFi manager
#define WIFI_TICK_MS   250   // wifiManagerTick() housekeeping cadence
#define GIF_MIN_FRAME_MS 20  // floor for a GIF's own frame delay
#define SERIAL_TX_TIMEOUT_MS 10  // applied after setup()

/* ---- live scores from the ESPN public API (espn_api.h) ---- */
#define ESPN_ENABLE        1
#define ESPN_LIVE_MS       15000UL      // live tick while a followed match is on
#define ESPN_DISCOVER_MS   600000UL     // 10 min: look for the next fixture
#define ESPN_PREGAME_MS    60000UL      // 1 min once kickoff is close
#define ESPN_CATALOGUE_H   168          // hours between team-catalogue refreshes
#define ESPN_MIN_GAP_MS    1200UL       // hard floor between any two requests
#define ESPN_HTTP_TIMEOUT  8000         // per-request timeout
#define ESPN_BALLS_MS      60000UL      // 1 min: refresh the last-six-balls strip
#define ESPN_SCAN_MS       300000UL     // 5 min: re-scan a league for a live match
#define ESPN_SCAN_MAX      8            // events inspected per scan, newest first
#define ESPN_IDENT_MAX     48
#define NUM_SPORTS_MAX     8            // compile-time bound on SPORTS
#define ESPN_USER_AGENT    "ESP32HTTPClient"

/* ---- development endpoints ---- */
#define DEV_ENDPOINTS 1

/**********************  2. PIN MAP (Arduino Nano ESP32)  ***************/
#define R1_PIN 4
#define G1_PIN 1
#define B1_PIN 3
#define R2_PIN 7
#define G2_PIN 47
#define B2_PIN 48
#define A_PIN 18
#define B_PIN 8
#define C_PIN 9
#define D_PIN 10
#define E_PIN 17
#define LAT_PIN 38
#define OE_PIN 2
#define CLK_PIN 21

/* Panel options — Driver: 0 SHIFTREG (generic), 1 FM6124, 2 FM6126A, 3 ICN2038S, 4 MBI5124, 5 DP3246 */
#define PANEL_DRIVER         0
#define PANEL_CLKPHASE       false  // flip if the image is shifted by a column
#define PANEL_LATCH_BLANKING 2      // 1-4; helps ghosting on some P2.5 panels
#define PANEL_TRIAL_MS (10UL * 60000UL)

#define PANEL_W 64
#define PANEL_H 64
#define PANEL_ORIENT 0
#define TEMP_FAHRENHEIT 0
#define CLOCK_24H 0
#define DEFAULT_LANG 0

#define PANEL_COLOR_DEPTH 8
#define PANEL_I2S_HZ       HUB75_I2S_CFG::HZ_16M
#define PANEL_MIN_REFRESH  100   // Hz floor the library must reach
