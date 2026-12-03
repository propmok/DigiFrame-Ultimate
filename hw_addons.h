/* DigiFrame — optional future hardware add-ons (Button, LDR, BH1750); all disabled (-1) by default */
#pragma once
#include <Wire.h>

void ctlStop();
void startAmbient(int style, bool showClock);
void ctlStartPomodoro(int workSec, int breakSec, bool loopOn);
void ctlStartTimer(int sec);

static bool hwBtnState = true;
static bool hwBtnPrevRaw = true;
static uint32_t hwBtnEdgeMs = 0;
static uint32_t hwBtnDownAt = 0;
static bool hwBtnLongHandled = false;
static uint32_t hwLuxLastMs = 0;
static float hwLuxEma = 0.5f;
static bool hwBh1750Ready = false;

void hwAddonsInit() {
#if HW_BTN_PIN >= 0
  pinMode(HW_BTN_PIN, INPUT_PULLUP);
  hwBtnState = digitalRead(HW_BTN_PIN);
  hwBtnPrevRaw = hwBtnState;
#endif
#if HW_LDR_PIN >= 0
  analogReadResolution(12);
#endif
#if (HW_BH1750_SDA >= 0) && (HW_BH1750_SCL >= 0)
  Wire.begin(HW_BH1750_SDA, HW_BH1750_SCL);
  Wire.beginTransmission(0x23);
  Wire.write(0x10); // Continuous High-Res Mode (1 lx)
  hwBh1750Ready = (Wire.endTransmission() == 0);
#endif
}

static float hwReadNormalizedLux() {
#if (HW_BH1750_SDA >= 0) && (HW_BH1750_SCL >= 0)
  if (hwBh1750Ready && Wire.requestFrom(0x23, 2) == 2) {
    uint16_t raw = ((uint16_t)Wire.read() << 8) | Wire.read();
    float lux = raw / 1.2f;
    return constrain(lux / 400.0f, 0.05f, 1.0f);
  }
#endif
#if HW_LDR_PIN >= 0
  int raw = analogRead(HW_LDR_PIN);
  return constrain((float)raw / 4095.0f, 0.05f, 1.0f);
#endif
  return 1.0f;
}

void hwAddonsTick(uint32_t ms) {
#if HW_BTN_PIN >= 0
  bool raw = digitalRead(HW_BTN_PIN);
  if (raw != hwBtnPrevRaw) {
    hwBtnPrevRaw = raw;
    hwBtnEdgeMs = ms;
  }
  if ((ms - hwBtnEdgeMs) >= HW_BTN_DEBOUNCE_MS && raw != hwBtnState) {
    hwBtnState = raw;
    if (!hwBtnState) {
      hwBtnDownAt = ms;
      hwBtnLongHandled = false;
    } else if (!hwBtnLongHandled) {
      if (mode == MODE_CARD || mode == MODE_MSG || mode == MODE_ARCADE || mode == MODE_AMBIENT) {
        ctlStop();
      } else {
        startAmbient(6, true);
      }
    }
  }
  if (!hwBtnState && !hwBtnLongHandled && (ms - hwBtnDownAt) >= 1200UL) {
    hwBtnLongHandled = true;
    if (timerEndMs > ms) ctlStartTimer(0);
    else ctlStartPomodoro(1500, 300, true);
  }
#endif

#if HW_LUX_AUTO_DIM && ((HW_LDR_PIN >= 0) || ((HW_BH1750_SDA >= 0) && (HW_BH1750_SCL >= 0)))
  if (ms - hwLuxLastMs >= 2000UL && dma) {
    hwLuxLastMs = ms;
    bool nightActive = cfgNightDim && !nightBrightnessOverride && tmNow.tm_year > 120 &&
                       isHourInRange(tmNow.tm_hour, cfgNightStartHr, cfgNightEndHr);
    if (!nightActive) {
      float norm = hwReadNormalizedLux();
      hwLuxEma = hwLuxEma * 0.75f + norm * 0.25f;
      uint8_t scaled = (uint8_t)constrain((int)roundf(14.0f + hwLuxEma * (userBrightness - 14.0f)), 10, 255);
      dma->setBrightness8(scaled);
    }
  }
#else
  (void)ms;
#endif
}
