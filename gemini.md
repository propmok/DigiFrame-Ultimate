# Project: DigiFrame (Arduino Nano ESP32-S3 Edition)
- **Main Sketch:** `DigiFrame.ino` (or `DigiFrame-nano.ino` inside matching folder)
- **Forked From:** `manoharc07/DigiFrame` (64×64 HUB75 RGB LED Matrix Smart Clock)
- **IDE:** Arduino IDE 2

## Target Hardware & Arduino IDE Settings
- **Board:** Arduino Nano ESP32 (`arduino:esp32:nano_nora`)
- **MCU:** ESP32-S3R8 (Dual-core Xtensa LX7 @ 240 MHz, 16 MB Flash, 8 MB OPI PSRAM)
- **Tools -> Pin Numbering:** `"By GPIO number (legacy)"` (CRITICAL: all pin numbers in `config.h` are raw ESP32-S3 GPIO numbers, NOT Arduino `D2`–`D13` pin aliases)
- **Tools -> Partition Scheme:** `"With FAT partition (default)"`
- **Tools -> USB Mode:** `"Normal mode (TinyUSB)"`
- **Filesystem:** `FFat` (`#include <FFat.h>` + `#define LittleFS FFat` so all modules transparently read/write to the FAT partition)

## Exact HUB75E 64×64 Pinout (`config.h` — Raw ESP32-S3 GPIOs)
Do **NOT** revert these to the upstream `manoharc07/DigiFrame` defaults (several upstream GPIOs are not broken out on the Nano ESP32). Keep these exact mappings:
- **R1_PIN:** `4`
- **G1_PIN:** `1`
- **B1_PIN:** `3`
- **R2_PIN:** `7`
- **G2_PIN:** `47`
- **B2_PIN:** `48`
- **A_PIN:** `18`
- **B_PIN:** `8`
- **C_PIN:** `9`
- **D_PIN:** `10`
- **E_PIN:** `17`
- **LAT_PIN:** `38`
- **OE_PIN:** `2`
- **CLK_PIN:** `21`
- **Panel Specs:** 64×64 (`1/32` scan), `PANEL_COLOR_DEPTH = 8`, `PANEL_I2S_HZ = HZ_16M`, `PANEL_MIN_REFRESH = 100`, `PANEL_LATCH_BLANKING = 2`

## Architecture & Active Custom Features
- **Dual-Core FreeRTOS Layout:**
  - **Core 1 (`loop()`):** HUB75 DMA panel rendering (`CapturePanel`), GIF playback, WebServer (HTTP port 80), HTTPS server (`esp_https_server` port 443), NimBLE Bluetooth (`ble_bridge.h`), MQTT client (`mqtt_ha.h`), and WiFi manager.
  - **Core 0 (`tgTask` & `weatherTask`):** Telegram bot polling, Open-Meteo weather/AQI fetches, NOAA Aurora Kp alerts, ISS pass alerts, Twitch/YouTube/RSS alerts, and ESPN live sports scores.
- **Custom Additions Over Upstream:**
  - **Self-Signed HTTPS (`tls_cert.h`):** Generates and stores `/tls_cert.der` and `/tls_key.der` on FFat so browser tab/screen casting (`getDisplayMedia()` at `/cast`) works over `https://`.
  - **Always-On NimBLE (`ble_bridge.h`):** Runs concurrently with WiFi and HTTPS.
  - **PSRAM Allocation (`initPsramGlobals()`):** Allocates `AnimatedGIF` and the 80-line ring-buffer `logBuf` in OPI PSRAM (`MALLOC_CAP_SPIRAM`) to keep internal SRAM free for TLS/BLE.

## Coding Rules for Gemini CLI
1. **Preserve Pinout & Storage:** Never overwrite the `PIN` definitions in `config.h` or replace `#include <FFat.h>` / `#define LittleFS FFat` with `LittleFS.h`.
2. **Memory Safety:** Allocate any new large buffers (JSON documents, image/frame buffers, logs) in PSRAM (`heap_caps_malloc(..., MALLOC_CAP_SPIRAM)`) rather than internal SRAM.
3. **Thread Safety:** Core-0 tasks (`tgTask`, `weatherTask`) must never touch `dma` or `FFat` directly; enqueue UI/panel actions via `tgEnqueue()` or volatile flags.
4. **Secrets:** Never commit real `WIFI_SSID`, `WIFI_PASS`, `BOT_TOKEN`, or `ALLOWED_CHAT_ID` values into `config.h`.
