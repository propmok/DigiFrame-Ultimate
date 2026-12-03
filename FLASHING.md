# Flashing Digiframe-Ultimate (Arduino Nano ESP32)

This guide covers building and flashing **Digiframe-Ultimate** onto an **Arduino Nano ESP32 (`nano_nora`, ESP32-S3R8, 16 MB Flash, 8 MB OPI PSRAM)** wired to a **64×64 HUB75 RGB LED Matrix**.

> **Important vs. Upstream `manoharc07/DigiFrame`:**  
> Upstream targets generic ESP32-S3 dev boards (`esp32:esp32:esp32s3`, `LittleFS`, `CDCOnBoot=cdc`). This fork is ported specifically to the **Arduino Nano ESP32** (`nano_nora`), uses raw ESP32-S3 GPIO numbering (`PinNumbers=byGPIONumber`), stores files/configs/TLS certs on **`FFat`** (`#define LittleFS FFat`), and supports both **Arduino IDE 2** and **PlatformIO ESP-IDF (`pio_espidf/`)**.

---

## Pre-Flash Check: Wiring & Secrets

1. **Keep placeholders out of Git (`config.h`):** Keep `WIFI_SSID`, `WIFI_PASS`, `BOT_TOKEN`, and `ALLOWED_CHAT_ID` as placeholders in `config.h`. Configure your real Wi-Fi and keys cleanly at runtime from the setup hotspot, web dashboard, or companion apps (stored on `FFat` in `/config.json`).
2. **HUB75E 64×64 Pinout (`config.h` — Raw ESP32-S3 GPIOs):**  
   `R1=4`, `G1=1`, `B1=3`, `R2=7`, `G2=47`, `B2=48`, `A=18`, `B=8`, `C=9`, `D=10`, `E=17`, `LAT=38`, `OE=2`, `CLK=21`.  
   Optional hardware add-on pins (`HW_BTN_PIN`, `HW_LDR_PIN`, `HW_BH1750_SDA`, `HW_BH1750_SCL`) are all `-1` (disabled) by default in `config.h`.

---

## Option 0: Wi-Fi OTA Update (Fastest Once Running)

If DigiFrame is already online on your network, you don't need a USB cable:

1. Open the dashboard at `http://digiframe.local` (or the IP printed on the panel at boot).
2. Go to **Settings → Firmware (OTA)**.
3. Upload the latest app binary:
   - PlatformIO build output: `pio_espidf/.pio/build/arduino_nano_esp32/firmware.bin`
   - *(Or an exported Arduino `.bin` — **not** a `.merged.bin` or `.factory.bin` image, which the OTA endpoint rejects on purpose.)*
4. The frame displays update progress and reboots cleanly while preserving stored GIFs, `/config.json`, Wi-Fi credentials, and `/tls_cert.der` + `/tls_key.der` on `FFat`.

---

## Option A: Arduino IDE 2 / `arduino-cli` (USB Cable)

### Required Arduino IDE Tools Settings
Select **Board:** `Arduino Nano ESP32`, then set every option below before compiling or flashing:

| Setting | Required Value |
| :--- | :--- |
| **Pin Numbering** | **`By GPIO number (legacy)`** *(critical — without this, `config.h` pin numbers won't match HUB75 GPIOs)* |
| **Partition Scheme** | `With FAT partition (default)` |
| **USB Mode** | `Normal mode (TinyUSB)` |
| **Programmer** | `Esptool` / `ESP32` |

- To flash over ESP32 serial with the `Esptool` / `ESP32` programmer selected, use **Sketch → Upload Using Programmer** (hold `BOOT`/enter bootloader mode if no COM port appears).

### Command-Line Build (`arduino-cli`)
From the repository root:

```powershell
arduino-cli compile --fqbn "esp32:esp32:nano_nora:USBMode=default,PartitionScheme=default,DebugLevel=none,PinNumbers=byGPIONumber" .
```

*(Note: `build/esp32.esp32.nano_nora/` contains an earlier Arduino CLI compile snapshot; the latest compiled binary with all features and HTTPS/UDP fixes is in `pio_espidf/.pio/build/arduino_nano_esp32/firmware.bin`.)*

---

## Option B: PlatformIO Hybrid Arduino + ESP-IDF (`pio_espidf/`)

The `pio_espidf/` project compiles Arduino + ESP-IDF together with dual-core FreeRTOS, self-signed HTTPS (`esp_https_server` on port 443), always-on NimBLE in PSRAM, `qio_opi` OPI PSRAM, and the 4 MB OTA partition table in `pio_espidf/partitions.csv`:

```powershell
platformio run -d pio_espidf
```

Outputs in `pio_espidf/.pio/build/arduino_nano_esp32/`:
- **`firmware.bin`** — App-only image for Wi-Fi OTA updates (`/api/ota`) or `0x10000` app flashes.
- **`firmware.factory.bin`** — Combined full-flash image (`bootloader.bin`, `partitions.bin`, `boot_app0.bin`, `nora_recovery.ino.bin`, and `firmware.bin`) for flashing a fresh board from `0x0`.

*(If building on a different PC, check `lib_extra_dirs` inside `pio_espidf/platformio.ini` so it points to your local Arduino `libraries` folder.)*

---

## First Boot & Wi-Fi Setup

If DigiFrame cannot connect to any saved Wi-Fi network, it starts a setup hotspot and displays a QR code on the 64×64 LED panel:

1. Scan the QR code with your phone camera, **or** join Wi-Fi **`DigiFrame`** manually with password **`digiframe123`**.
2. When the captive portal opens (or browse to **`http://192.168.4.1`**), select your **2.4 GHz Wi-Fi** network and tap **Save & connect**.
3. Once connected to home Wi-Fi:
   - Web Dashboard: `http://digiframe.local` (or the IP shown on screen at boot)
   - LAN Browser Tab Caster: `https://digiframe.local/cast` (accept the self-signed certificate prompt once)
   - Windows PC Companion: run `DigiFramePC/DigiFrameTray.exe`
   - Android Apps: install `Digiframe.apk` (phone) or `digiframe-TV.apk` (Android TV / Google TV / Fire TV)
