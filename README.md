# Digiframe-Ultimate — Arduino Nano ESP32 Edition

<p align="center">
  <img src="assets/digiframe_hero.jpg" alt="Digiframe-Ultimate 64x64 HUB75 Smart LED Matrix" width="320" />
</p>

A heavily expanded **64×64 HUB75 RGB LED Matrix** smart clock, ambient display, live audio visualizer, and wireless screen/media casting system built for the **Arduino Nano ESP32 (ESP32-S3R8)**.

Includes **custom ESP32-S3 firmware**, a standalone **Windows System Tray Companion (`DigiFrameTray.exe`)**, a **native Android Phone Companion APK**, and an **Android TV / Google TV / Fire TV Cast APK**.

---

## Attribution

- **Upstream Author:** This project is forked from and inspired by **[manoharc07/DigiFrame](https://github.com/manoharc07/DigiFrame)** by **[@manoharc07](https://github.com/manoharc07)**, who created the foundational 64×64 HUB75 smart-clock firmware architecture—including NTP clock rendering, animated weather icons and living weather scenes, GIF playback with random cameos, special-day celebrations, web dashboard, Telegram bot integration, Web Bluetooth provisioning, and Home Assistant MQTT discovery.
- **AI Development & Co-Engineering:** Built and expanded alongside **Antigravity (Google DeepMind agentic AI coding assistant)**, which assisted with the Arduino Nano ESP32 hardware/FFat/PSRAM port, self-signed HTTPS & UDP streaming protocols, Windows system-tray companion (`DigiFramePC`), native Android Phone & TV companion apps (`DigiFrameApp`), custom icon artwork, and the printable user guide booklet.

---

## License

This repository follows the licensing terms of the upstream project **[manoharc07/DigiFrame](https://github.com/manoharc07/DigiFrame)**:

- **PolyForm Noncommercial License 1.0.0** (Source-Available, Noncommercial)
- **Permitted:** Free for personal, hobby/DIY, educational, and research use, with attribution to the upstream project.
- **Not Permitted Without Commercial License:** Commercial use—including selling hardware preloaded with this firmware, selling the firmware/apps, or bundling them into a commercial product or service—requires a commercial license arranged with the upstream author (`@manoharc07`).

See the upstream repository for the complete license terms: https://github.com/manoharc07/DigiFrame.

---

## What Changed & Was Added vs. Upstream `manoharc07/DigiFrame`

### 1. Hardware Port (`Arduino Nano ESP32`) & Storage Architecture
Upstream `manoharc07/DigiFrame` targets generic ESP32-S3 N16R8 dev boards using `LittleFS` and different GPIO mappings. This edition adapts the hardware layer for the **Arduino Nano ESP32 (`arduino:esp32:nano_nora`)**:

- **Remapped HUB75E Pinout (`config.h`, Raw ESP32-S3 GPIOs):** Several upstream GPIOs are not broken out on the Arduino Nano ESP32, so all 14 matrix pins were remapped to Nano-exposed GPIOs using **Pin Numbering: By GPIO number (legacy)**:
  - `R1=4`, `G1=1`, `B1=3`, `R2=7`, `G2=47`, `B2=48`
  - `A=18`, `B=8`, `C=9`, `D=10`, `E=17`
  - `LAT=38`, `OE=2`, `CLK=21`
  - Configured for 64×64 (`1/32` scan), 8-bit color depth, 16 MHz I2S clock, and high refresh rate (`PANEL_MIN_REFRESH = 400`).
- **FAT Filesystem (`FFat`) Compatibility:** Replaced `LittleFS` storage with `FFat` (`#include <FFat.h>` + `#define LittleFS FFat`) and a matching custom partition scheme (`partitions.csv`) so uploads, GIFs, TLS keys, and configs persist cleanly on the Nano ESP32.
- **OPI PSRAM Offloading (`DigiFrame.ino`):** `initPsramGlobals()` allocates `AnimatedGIF` and the 80-line ring-buffer `logBuf` in external 8 MB OPI PSRAM (`MALLOC_CAP_SPIRAM`) to keep internal SRAM available for Wi-Fi, BLE, and TLS.
- **PlatformIO Hybrid Arduino + ESP-IDF Build (`pio_espidf/`):** Added a reproducible `pio_espidf/` build alongside Arduino IDE 2 (`DigiFrame.ino`) support.
- **Optional Hardware Add-On Hooks (`hw_addons.h`, `config.h`):** Added non-invasive compile-time support (all `-1` / disabled by default for future expansion) for a hardware button (`HW_BTN_PIN` — toggle ambient/clock or start/stop Pomodoro), analog LDR (`HW_LDR_PIN`), and I2C BH1750 lux sensor (`HW_BH1750_SDA`/`SCL`) for automatic room-brightness scaling (`HW_LUX_AUTO_DIM`).

### 2. New Firmware Capabilities & Network Protocols
- **Self-Signed LAN HTTPS Server (`tls_cert.h`, port 443):** Automatically generates and caches `/tls_cert.der` and `/tls_key.der` on `FFat`. Enables browser `getDisplayMedia()` screen/tab casting at `/cast` (which browsers block over plain `http://`) and binary null-byte-safe RGB565 frame uploads via `POST https://<ip>/api/cast`.
- **Always-On NimBLE Bridge (`ble_bridge.h`):** Runs concurrently with Wi-Fi and HTTPS (`NimBLE-Arduino`), exposing BLE control and command bridging without toggling Wi-Fi off.
- **High-FPS Wi-Fi Streaming (`DigiFrame.ino`, `extras.h`):**
  - **UDP Port `4210` (`EQ:`):** Real-time 16-band audio spectrum packets streamed from PC or Android.
  - **UDP Port `4211` (`DF` strips) + HTTPS `/api/cast`:** 64×64 RGB565 (8,192 bytes) live screen, album-art, and PC-monitor casting with partial-frame timeout flushing in `loopUdpCast()`.
- **8 Playable Mini-Arcade Games (`extras.h`):** Snake, Pong, Breakout, Tetris, Flappy, Space Invaders, Dino Run, and Conway's Game of Life — playable interactively via web/phone D-pad controls (`up/down/left/right/a/b/reset`) or autonomous AI demo mode.
- **11 Ambient Visualizers (`extras.h`):** Matrix, Starfield, Plasma, Fire, Lava, Live 16-Band EQ, Aurora, Vinyl Record, Radial Spectrum, Bass Matrix, and Wave (with optional clock overlay).
- **Rich Live Feeds & Alerts (`weather.h`, `notif.h`, `scene.h`, `control.h`):**
  - Open-Meteo weather + 12-hour temperature sparkline + Air Quality Index (AQI).
  - **City Search / Manual Location:** Type and save a city name instead of relying only on IP geolocation.
  - NOAA Aurora Kp index storm alerts, ISS overhead pass alerts, rocket launch & overhead flight trackers, and Twitch/YouTube/RSS alerts (including Twitch live GIF alerts).
  - **Streamlined Feeds:** Removed upstream ESPN live sports score feeds to keep firmware memory and background polling lean for casting, games, and ambient modes.
  - Custom Status Cards (`startCard`), Sticky Notes & Streak tracker (`ctlSetSticky`), Pomodoro/Countdown timers, GIF Playlists, notification badge bar, DND/evening schedules, JSON config backup/restore, and web/GitHub OTA updates (`updater.h`).

### 3. Windows PC Tray Companion (`DigiFramePC/`)
Built from `digiframe_tray.py` & `pc_studio.py`, packaged as a standalone single-file executable (`DigiFrameTray.exe`):
- Lives in the Windows system tray by the clock with auto-discovery of the DigiFrame on your LAN.
- **Live Audio EQ:** Captures Windows WASAPI loopback audio (`pyaudiowpatch`) and streams 16-band spectrum data over UDP `4210`.
- **Media Sync & Album Art:** Reads Windows Media (`WinRT` SMTC) track info, pixelates album art to 64×64 RGB565 over HTTPS `/api/cast`, and scrolls track/artist tickers.
- **Toast Notification Mirroring:** Forwards Windows notifications to the DigiFrame banner/card.
- **Monitor & Window Screen Casting:** Select a specific display monitor or open application window (`Fit`, `Crop Square`, or `Stretch` aspect modes) and cast live to the frame.
- **PC Monitor & Layout Studio (`pc_studio.py`):** Live system telemetry (CPU, GPU/RAM, Disk, Network, Clock, Media) rendered directly on the 64×64 panel, complete with an interactive drag-and-place **PC Studio** visual layout editor.
- Includes brightness, Pomodoro/timer presets, custom messages, celebrations, and optional **Start with Windows** toggle.

### 4. Native Android Phone & TV Apps (`DigiFrameApp/`)
Kotlin + Jetpack Compose multi-module Android project:
- **Phone Companion (`DigiFrameApp/app/`):**
  - Real-time audio EQ visualizer streaming, `MediaSession` Now Playing + pixelated album art push, and `NotificationListenerService` notification mirroring + clock status-bar badges.
  - `MediaProjection` live phone screen casting to the matrix.
  - Built-in pixel-art editor, image/GIF cropper & uploader, custom clock/ambient layout editor, arcade controller, Pomodoro/timer controls, location/city picker, Wi-Fi/BLE management, Home Screen Widget (`DigiFrameWidgetProvider`), and Quick Settings Tile (`DigiFrameQuickTileService`).
- **Android TV / Google TV / Fire TV Cast App (`DigiFrameApp/tv/`):**
  - Remote-friendly TV interface (`TvMainActivity`) and foreground capture service (`TvCastService`) with automatic Wi-Fi discovery (`TvDiscover`) so streaming boxes (e.g., Onn 4K / Google TV / Fire TV) can cast their screen directly to DigiFrame.

### 5. End-User Documentation
- [`DigiFrame_User_Guide.pdf`](DigiFrame_User_Guide.pdf) — Printable 12-page (3-sheet double-sided half-fold) instruction booklet covering setup, Wi-Fi provisioning, web portal, PC tray, phone app, TV cast, and troubleshooting. *(Print at 100% / Actual Size, double-sided, flip on short edge, then fold in half.)*

---

## Repository Structure

```text
Digiframe-Ultimate/
├── DigiFrame.ino            # Main dual-core ESP32-S3 sketch + UDP EQ/Cast loops
├── config.h                 # Default config, Nano ESP32 HUB75 GPIOs, optional HW pins
├── tls_cert.h               # Self-signed TLS cert generator + ESP-IDF HTTPS port 443 server
├── ble_bridge.h             # Always-on NimBLE service
├── control.h / web_portal.h # REST API, configuration persistence, and web dashboard
├── extras.h                 # Cast buffer, Cards, 8 Arcade games, 11 Ambient visualizers
├── scene.h / weather.h      # Clock faces, sparklines, Open-Meteo, AQI, Aurora & ISS/space feeds
├── notif.h / events_store.h # Notification badges, Twitch/YT/RSS alerts, events & celebrations
├── hw_addons.h              # Optional button + LDR/BH1750 ambient lux auto-dim hooks
├── gif_player.h / capture.h # PSRAM AnimatedGIF player & framebuffer capture
├── updater.h / wifi_manager.h / mqtt_ha.h / telegram.h
├── pio_espidf/              # PlatformIO Arduino + ESP-IDF build project
├── FLASHING.md              # Arduino Nano ESP32, PlatformIO & OTA flashing guide
├── DigiFramePC/             # Windows system tray app (digiframe_tray.py, pc_studio.py, DigiFrameTray.exe)
├── DigiFrameApp/            # Android Gradle project (app = Phone companion, tv = Android/Fire TV cast)
├── assets/                  # Project artwork and README media
└── DigiFrame_User_Guide.pdf # Double-sided foldable user setup & feature booklet
```

---

## Building & Setup

### Firmware (Arduino IDE 2)
See **[FLASHING.md](FLASHING.md)** for full instructions (Arduino IDE 2, `arduino-cli`, PlatformIO `pio_espidf/`, Wi-Fi OTA updates, and first-boot setup). Quick summary:
1. Install the **ESP32 (`esp32:esp32`)** / **Arduino ESP32** board package and select **Board:** `Arduino Nano ESP32` (`nano_nora`).
2. Required Arduino IDE **Tools** settings:
   - **Pin Numbering:** `By GPIO number (legacy)` *(critical for the HUB75 pinout in `config.h`)*
   - **Partition Scheme:** `With FAT partition (default)`
   - **USB Mode:** `Normal mode (TinyUSB)`
   - **Programmer:** `Esptool` / `ESP32` *(use **Sketch -> Upload Using Programmer** when flashing over ESP32 serial/esptool)*
3. Keep placeholder credentials (`YOUR_WIFI_SSID`, `YOUR_WIFI_PASSWORD`, `YOUR_BOT_TOKEN`, `YOUR_CHAT_ID`) out of Git commits; configure Wi-Fi via the captive portal (`DigiFrame` AP at `http://192.168.4.1`) or the companion apps after flashing.

### Windows PC Companion (`DigiFramePC/`)
- **End users:** Run `DigiFramePC/DigiFrameTray.exe` directly (self-contained single executable; no `.py` files required alongside it).
- **Developers:** Built with Python 3.12 (`pystray`, `pillow`, `pyaudiowpatch`, `numpy`, `requests`, `psutil`, `mss`, `urllib3`, `winrt-*`, PyInstaller `--onefile --windowed`).

### Android Phone & TV APKs (`DigiFrameApp/`)
- **Phone Companion:** `Digiframe.apk` *(built from Gradle `:app`, raw build output `app-debug.apk`)*
- **Android TV / Google TV / Fire TV Cast:** `digiframe-TV.apk` *(built from Gradle `:tv`, raw build output `tv-debug.apk`)*
