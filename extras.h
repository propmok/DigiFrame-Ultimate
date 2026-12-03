// --- BOX 1 OF 8 ---
/* DigiFrame — Cast, Card, Playable Arcade & Ambient modes */
#pragma once
#include <array>

extern std::array<volatile uint8_t, 16> bleEqBands;
extern volatile uint32_t bleEqLastAt;

/* ---- Shared state for extra modes ---- */
volatile uint32_t castLastAt = 0;

String    cardTitle      = "";
String    cardSub        = "";
String    cardIcon       = "star";        // star, heart, bolt, sun, moon, bell, check
uint16_t  cardColor      = 0x07FF;        // accent / icon color
uint16_t  cardBg         = 0x0000;        // background color
uint16_t  cardTextCol    = 0xFFFF;        // text color
bool      cardBorder     = true;          // outer border toggle
uint8_t   cardFrameStyle = 0;             // 0=none, 1=solid, 2=corner ticks, 3=neon glow
uint32_t  cardEndsAt     = 0;

// 0=Snake, 1=Pong, 2=Breakout, 3=Tetris, 4=Flappy, 5=Invaders, 6=Dino, 7=Life
uint8_t   arcadeGame     = 0;
uint32_t  arcadeLast     = 0;
int8_t    arcadeDirX     = 0;
int8_t    arcadeDirY     = 0;
bool      arcadeBtnA     = false;
bool      arcadeBtnB     = false;
uint32_t  arcadeInputAt  = 0;
bool      arcadeResetReq = false;

// 0=Matrix, 1=Starfield, 2=Plasma, 3=Fire, 4=Lava, 5=EQ, 6=Aurora, 7=Vinyl, 8=Radial, 9=BassMatrix, 10=Wave
uint8_t   ambientMode    = 0;
bool      ambientClk     = true;          // overlay minimal clock

void arcadeSetInput(const String &act) {
  arcadeInputAt = millis();
  if (act == "up")         { arcadeDirX = 0;  arcadeDirY = -1; }
  else if (act == "down")  { arcadeDirX = 0;  arcadeDirY = 1;  }
  else if (act == "left")  { arcadeDirX = -1; arcadeDirY = 0;  }
  else if (act == "right") { arcadeDirX = 1;  arcadeDirY = 0;  }
  else if (act == "stop")  { arcadeDirX = 0;  arcadeDirY = 0;  }
  else if (act == "a" || act == "fire" || act == "jump" || act == "rot") { arcadeBtnA = true; }
  else if (act == "b")     { arcadeBtnB = true; }
  else if (act == "reset") { arcadeResetReq = true; }
}

static inline bool arcadePlayerActive() {
  return arcadeInputAt > 0 && (millis() - arcadeInputAt) < 15000UL;
}

static inline uint16_t parseHex565(const String &hex, uint16_t fallback) {
  String s = hex;
  if (s.startsWith("#")) s = s.substring(1);
  if (s.length() != 6) return fallback;
  uint32_t v = strtoul(s.c_str(), nullptr, 16);
  uint8_t r = (v >> 16) & 0xFF, g = (v >> 8) & 0xFF, b = v & 0xFF;
  return dma ? dma->color565(r, g, b) : fallback;
}
// --- BOX 2 OF 8 ---
/* ==================== 1. CAST MODE (Live Pixel Canvas) ==================== */
bool castAlloc() {
  if (castBuf) return true;
  castBuf = (uint16_t *)heap_caps_malloc(PANEL_W * PANEL_H * 2, MALLOC_CAP_SPIRAM);
  if (!castBuf) castBuf = (uint16_t *)malloc(PANEL_W * PANEL_H * 2);
  if (castBuf) memset(castBuf, 0, PANEL_W * PANEL_H * 2);
  return castBuf != nullptr;
}

void startCast() {
  if (!castAlloc()) return;
  closeGif();
  cardReturnCast = false;
  memset(castBuf, 0, PANEL_W * PANEL_H * 2);
  castLastAt = millis();
  castDirty = true;
  mode = MODE_CAST;
  logLine("Mode -> CAST");
}

void castSetFrameHex(const String &hex) {
  if (!castAlloc()) return;
  size_t maxPx = min<size_t>(hex.length() / 6, PANEL_W * PANEL_H);
  for (size_t i = 0; i < maxPx; i++) {
    size_t idx = i * 6;
    uint8_t r = strtoul(hex.substring(idx, idx + 2).c_str(), nullptr, 16);
    uint8_t g = strtoul(hex.substring(idx + 2, idx + 4).c_str(), nullptr, 16);
    uint8_t b = strtoul(hex.substring(idx + 4, idx + 6).c_str(), nullptr, 16);
    castBuf[i] = dma->color565(r, g, b);
  }
  castLastAt = millis();
  castDirty = true;
  if (!(mode == MODE_CARD && cardReturnCast)) mode = MODE_CAST;
}

void castSetFrame565(const uint8_t *data, size_t len, bool fromBgTask = false) {
  if (!castAlloc() || len < PANEL_W * PANEL_H * 2) return;
  portENTER_CRITICAL(&castMux);
  memcpy(castBuf, data, PANEL_W * PANEL_H * 2);
  portEXIT_CRITICAL(&castMux);
  castLastAt = millis();
  castDirty = true;
  if (mode == MODE_CARD && cardReturnCast) return;
  if (fromBgTask) {
    if (mode != MODE_CAST) castPending = true;
  } else {
    if (mode != MODE_CAST) closeGif();
    mode = MODE_CAST;
  }
}

void castDrawPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
  if (!castAlloc()) return;
  if (x >= 0 && x < PANEL_W && y >= 0 && y < PANEL_H) {
    castBuf[y * PANEL_W + x] = dma->color565(r, g, b);
    castLastAt = millis();
    castDirty = true;
    if (!(mode == MODE_CARD && cardReturnCast)) mode = MODE_CAST;
  }
}

void runCast() {
  static uint32_t lastTickerScrollAt = 0;
  bool hasTicker = castTicker.length() > 0 && (castTickerEndsAt == 0 || (int32_t)(millis() - castTickerEndsAt) < 0);
  if (hasTicker && frameDue && (millis() - lastTickerScrollAt >= 45UL)) {
    lastTickerScrollAt = millis();
    castDirty = true;
  }
  if (!castDirty || !castBuf || !dma) return;
  uint16_t *src = castDrawBuf ? castDrawBuf : castBuf;
  portENTER_CRITICAL(&castMux);
  castDirty = false;
  if (castDrawBuf) {
    memcpy(castDrawBuf, castBuf, PANEL_W * PANEL_H * sizeof(uint16_t));
  }
  portEXIT_CRITICAL(&castMux);
  for (int y = 0; y < PANEL_H; y++) {
    uint16_t *row = src + y * PANEL_W;
    for (int x = 0; x < PANEL_W; x++) {
      dma->drawPixel(x, y, row[x]);
    }
  }
  if (hasTicker) {
    dma->fillRect(0, PANEL_H - 10, PANEL_W, 10, dma->color565(8, 10, 18));
    dma->drawFastHLine(0, PANEL_H - 10, PANEL_W, dma->color565(36, 46, 70));
    int tw = textWidth(castTicker, 1);
    int tx = 2;
    if (tw > PANEL_W - 4) {
      int span = tw + 18;
      tx = 2 - (int)((millis() / 55UL) % span);
    }
    drawText(tx, PANEL_H - 9, castTicker, 1, dma->color565(245, 250, 255));
    if (tw > PANEL_W - 4) drawText(tx + tw + 18, PANEL_H - 9, castTicker, 1, dma->color565(245, 250, 255));
    if (castMediaProg > 0) {
      int pw = constrain((PANEL_W * (int)castMediaProg) / 100, 1, PANEL_W);
      dma->drawFastHLine(0, PANEL_H - 1, pw, dma->color565(56, 225, 165));
    }
  }
  if (cfgCastNotif == 1 && notifActiveCount() > 0) {
    drawClockNotifBar(cfgNotifBar == 2 ? (PANEL_H - 9) : 0);
  }
  dma->flipDMABuffer();
}
// --- BOX 3 OF 8 ---
/* ==================== 2. CARD MODE (Status / Alert Card) ==================== */
void startCard(const String &title, const String &sub, const String &icon,
               const String &hexColor, uint32_t sec,
               const String &hexBg, const String &hexText,
               bool border, uint8_t frameStyle) {
  closeGif();
  cardReturnCast = false;
  cardNotifCount = 0;
  cardTitle      = utf8ToUpper(title.length() ? title : "INFO");
  cardSub        = utf8ToUpper(sub);
  cardIcon       = icon.length() ? icon : "star";
  cardColor      = parseHex565(hexColor, dma->color565(100, 220, 255));
  cardBg         = parseHex565(hexBg, 0);
  cardTextCol    = hexText.length() ? parseHex565(hexText, cardColor) : cardColor;
  cardBorder     = border;
  cardFrameStyle = frameStyle;
  cardEndsAt     = sec > 0 ? (millis() + sec * 1000UL) : 0xFFFFFFFFUL;
  mode           = MODE_CARD;
  logLine("Mode -> CARD: " + cardTitle);
}

void startCard(const String &title, const String &sub, const String &icon,
               const String &hexColor, uint32_t sec) {
  cardBadgeImg = nullptr;
  startCard(title, sub, icon, hexColor, sec, "#000000", "", true, 1);
}

static void drawCardBadge(int cx, int cy, uint16_t col, uint32_t f) {
  dma->drawCircle(cx, cy, 9, col);
  if (cardIcon == "heart") {
    dma->fillCircle(cx - 2, cy - 1, 2, col);
    dma->fillCircle(cx + 2, cy - 1, 2, col);
    dma->fillTriangle(cx - 4, cy, cx + 4, cy, cx, cy + 5, col);
  } else if (cardIcon == "bolt") {
    dma->fillTriangle(cx + 1, cy - 5, cx - 3, cy + 1, cx + 1, cy + 1, col);
    dma->fillTriangle(cx - 1, cy + 5, cx + 3, cy - 1, cx - 1, cy - 1, col);
  } else if (cardIcon == "check") {
    dma->drawLine(cx - 4, cy, cx - 1, cy + 3, col);
    dma->drawLine(cx - 1, cy + 3, cx + 5, cy - 3, col);
  } else if (cardIcon == "sun") {
    dma->fillCircle(cx, cy, 4, col);
    if ((f / 8) % 2) dma->drawCircle(cx, cy, 6, col);
  } else if (cardIcon == "moon") {
    dma->fillCircle(cx - 1, cy, 4, col);
    dma->fillCircle(cx + 2, cy - 1, 4, cardBg);
  } else if (cardIcon == "bell") {
    dma->fillCircle(cx, cy - 1, 3, col);
    dma->fillRect(cx - 4, cy, 9, 3, col);
    dma->fillCircle(cx, cy + 4, 1, col);
  } else {
    dma->drawLine(cx, cy - 5, cx, cy + 5, col);
    dma->drawLine(cx - 5, cy, cx + 5, cy, col);
    dma->drawLine(cx - 3, cy - 3, cx + 3, cy + 3, col);
    dma->drawLine(cx - 3, cy + 3, cx + 3, cy - 3, col);
  }
}

void runCard() {
  if (millis() >= cardEndsAt) {
    if (cardReturnCast) {
      cardReturnCast = false;
      castLastAt = millis();
      castDirty = true;
      mode = MODE_CAST;
    } else {
      mode = MODE_CLOCK;
    }
    applyNightBrightness();
    return;
  }
  if (!frameDue) return;
  dma->fillScreen(cardBg);
  if (cardBorder && cardFrameStyle > 0) {
    if (cardFrameStyle == 2) {
      int L = 8;
      dma->drawFastHLine(0, 0, L, cardColor); dma->drawFastVLine(0, 0, L, cardColor);
      dma->drawFastHLine(PANEL_W - L, 0, L, cardColor); dma->drawFastVLine(PANEL_W - 1, 0, L, cardColor);
      dma->drawFastHLine(0, PANEL_H - 1, L, cardColor); dma->drawFastVLine(0, PANEL_H - L, L, cardColor);
      dma->drawFastHLine(PANEL_W - L, PANEL_H - 1, L, cardColor); dma->drawFastVLine(PANEL_W - 1, PANEL_H - L, L, cardColor);
    } else if (cardFrameStyle == 3) {
      uint16_t dimCol = dma->color565(((cardColor >> 11) & 31) * 4, ((cardColor >> 5) & 63) * 2, (cardColor & 31) * 4);
      dma->drawRect(0, 0, PANEL_W, PANEL_H, cardColor);
      dma->drawRect(1, 1, PANEL_W - 2, PANEL_H - 2, dimCol);
    } else {
      dma->drawRect(0, 0, PANEL_W, PANEL_H, cardColor);
    }
  }
  int textBaseY = 30;
  if (cardNotifCount > 0) {
    if (cardBadgeImg) {
      const int bx = 3, by = 5;
      dma->drawRect(bx - 1, by - 1, 26, 26, cardColor);
      for (int py = 0; py < 24; py++) {
        for (int px = 0; px < 24; px++) {
          dma->drawPixel(bx + px, by + py, cardBadgeImg[py * 24 + px]);
        }
      }
    } else {
      drawCardBadge(15, 16, cardColor, frameNo);
    }
    String hdr = cardTitle;
    while (hdr.length() > 1 && textWidth(hdr, 1) > 30) hdr.remove(hdr.length() - 1);
    drawText(31, 7, hdr, 1, cardTextCol);
    char nbuf[10];
    if (cardNotifCount > 99) strcpy(nbuf, "99+");
    else snprintf(nbuf, sizeof(nbuf), "%u NEW", (unsigned)cardNotifCount);
    int nw = min(31, textWidth(nbuf, 1) + 3);
    dma->fillRoundRect(31, 18, nw, 10, 2, cardColor);
    drawText(33, 20, nbuf, 1, 0x0000);
    textBaseY = 24;
  } else {
    if (cardBadgeImg) {
      const int bx = (PANEL_W - 24) / 2;
      const int by = 4;
      dma->drawRect(bx - 1, by - 1, 26, 26, cardColor);
      for (int py = 0; py < 24; py++) {
        for (int px = 0; px < 24; px++) {
          dma->drawPixel(bx + px, by + py, cardBadgeImg[py * 24 + px]);
        }
      }
      textBaseY = 32;
    } else {
      drawCardBadge(32, 15, cardColor, frameNo);
    }
    int titleW = textWidth(cardTitle, 1);
    drawText(max(2, (PANEL_W - titleW) / 2), textBaseY, cardTitle, 1, cardTextCol);
  }
  if (cardSub.length()) {
    int tw = textWidth(cardSub, 1);
    int subY = textBaseY + 14;
    if (tw <= PANEL_W - 6) {
      drawText(max(2, (PANEL_W - tw) / 2), subY, cardSub, 1, C_TEMP);
    } else {
      int span = tw + 16;
      int ox = 3 - (int)((frameNo / 2) % span);
      drawText(ox, subY, cardSub, 1, C_TEMP);
      drawText(ox + span, subY, cardSub, 1, C_TEMP);
    }
  }
  panelPresent();
}
// --- BOX 4 OF 8 ---
/* ==================== 3. PLAYABLE ARCADE GAMES ==================== */
void startArcade(int game = -1) {
  closeGif();
  if (game >= 0) arcadeGame = (uint8_t)(game % 8);
  else           arcadeGame = (arcadeGame + 1) % 8;
  arcadeLast     = 0;
  arcadeDirX     = 0;
  arcadeDirY     = 0;
  arcadeBtnA     = false;
  arcadeBtnB     = false;
  arcadeResetReq = true;
  mode = MODE_ARCADE;
  logLine("Mode -> ARCADE #" + String(arcadeGame));
}

static void runArcadeSnake() {
  static std::array<int, 128> sx, sy;
  static int slen = 6, dx = 1, dy = 0, fx = 22, fy = 10;
  if (arcadeResetReq) {
    arcadeResetReq = false;
    slen = 6; dx = 1; dy = 0; fx = 22; fy = 10;
    for (int i = 0; i < slen; i++) { sx.at(i) = 10 - i; sy.at(i) = 16; }
  }
  if ((frameNo % 3) == 0) {
    int hx = sx.front(), hy = sy.front();
    if (arcadePlayerActive() && (arcadeDirX != 0 || arcadeDirY != 0)) {
      if (arcadeDirX == 1 && dx != -1)       { dx = 1;  dy = 0;  }
      else if (arcadeDirX == -1 && dx != 1)  { dx = -1; dy = 0;  }
      else if (arcadeDirY == 1 && dy != -1)  { dx = 0;  dy = 1;  }
      else if (arcadeDirY == -1 && dy != 1)  { dx = 0;  dy = -1; }
    } else if (!arcadePlayerActive()) {
      if (hx < fx && dx != -1)      { dx = 1;  dy = 0;  }
      else if (hx > fx && dx != 1)  { dx = -1; dy = 0;  }
      else if (hy < fy && dy != -1) { dx = 0;  dy = 1;  }
      else if (hy > fy && dy != 1)  { dx = 0;  dy = -1; }
    }
    int nx = (hx + dx + 32) % 32;
    int ny = (hy + dy + 32) % 32;
    bool hit = false;
    for (int i = 1; i < slen; i++) if (sx.at(i) == nx && sy.at(i) == ny) hit = true;
    if (hit && arcadePlayerActive()) { arcadeResetReq = true; return; }
    for (int i = slen - 1; i > 0; i--) { sx.at(i) = sx.at(i - 1); sy.at(i) = sy.at(i - 1); }
    sx.front() = nx; sy.front() = ny;
    if (nx == fx && ny == fy) {
      if (slen < 120) slen++;
      fx = (prng8(frameNo * 17 + 5) % 30) + 1;
      fy = (prng8(frameNo * 31 + 9) % 30) + 1;
    }
  }
  dma->fillScreen(0);
  dma->fillRect(fx * 2, fy * 2, 2, 2, dma->color565(255, 80, 100));
  for (int i = 0; i < slen; i++) {
    uint16_t col = (i == 0) ? dma->color565(180, 255, 140) : dma->color565(60, 210, 110);
    dma->fillRect(sx.at(i) * 2, sy.at(i) * 2, 2, 2, col);
  }
}

static void runArcadePong() {
  static float bx = 32, by = 32, vx = 1.4f, vy = 1.0f, p1 = 26, p2 = 26;
  if (arcadeResetReq) {
    arcadeResetReq = false;
    bx = 32; by = 32; vx = 1.4f; vy = 1.0f; p1 = 26; p2 = 26;
  }
  bx += vx; by += vy;
  if (by <= 2 || by >= PANEL_H - 3) vy = -vy;
  if (bx <= 5 && by >= p1 - 1 && by <= p1 + 13) { vx = fabsf(vx) * 1.03f; vy += ((by - (p1 + 6)) * 0.14f); }
  if (bx >= PANEL_W - 6 && by >= p2 - 1 && by <= p2 + 13) { vx = -fabsf(vx) * 1.03f; vy += ((by - (p2 + 6)) * 0.14f); }
  vx = constrain(vx, -2.6f, 2.6f);
  if (bx < 0 || bx > PANEL_W) { bx = 32; by = 32; vx = (vx > 0 ? -1.3f : 1.3f); vy = 0.9f; }
  if (arcadePlayerActive()) {
    p1 += arcadeDirY * 2.2f;
  } else {
    p1 += ((by - 6) - p1) * 0.22f;
  }
  p2 += ((by - 6) - p2) * 0.17f;
  p1 = constrain(p1, 2, PANEL_H - 14);
  p2 = constrain(p2, 2, PANEL_H - 14);

  dma->fillScreen(0);
  for (int y = 0; y < PANEL_H; y += 4) dma->drawFastVLine(32, y, 2, dma->color565(60, 60, 80));
  dma->fillRect(2, (int)p1, 2, 12, dma->color565(100, 220, 255));
  dma->fillRect(PANEL_W - 4, (int)p2, 2, 12, dma->color565(255, 130, 170));
  dma->fillRect((int)bx - 1, (int)by - 1, 3, 3, dma->color565(255, 240, 150));
}
// --- BOX 5 OF 8 ---
static void runArcadeBreakout() {
  static std::array<std::array<uint8_t, 16>, 5> bricks;
  static float bx = 32, by = 48, vx = 1.1f, vy = -1.3f, pad = 26;
  auto resetBricks = [&]() {
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < 16; c++) bricks.at(r).at(c) = 1;
  };
  if (arcadeResetReq) {
    arcadeResetReq = false;
    bx = 32; by = 48; vx = 1.1f; vy = -1.3f; pad = 26;
    resetBricks();
  }
  bx += vx; by += vy;
  if (bx <= 1 || bx >= PANEL_W - 2) vx = -vx;
  if (by <= 1) vy = fabsf(vy);
  if (by >= PANEL_H - 5 && bx >= pad - 1 && bx <= pad + 13) {
    vy = -fabsf(vy);
    vx += ((bx - (pad + 6)) * 0.12f);
    vx = constrain(vx, -2.2f, 2.2f);
  }
  if (by > PANEL_H) { bx = 32; by = 46; vy = -1.3f; }
  int br = ((int)by - 4) / 3, bc = (int)bx / 4;
  if (br >= 0 && br < 5 && bc >= 0 && bc < 16 && bricks.at(br).at(bc)) {
    bricks.at(br).at(bc) = 0;
    vy = -vy;
  }
  if (arcadePlayerActive()) {
    pad += arcadeDirX * 2.5f;
  } else {
    pad += ((bx - 6) - pad) * 0.25f;
  }
  pad = constrain(pad, 1, PANEL_W - 13);

  dma->fillScreen(0);
  std::array<uint16_t, 5> rowCols = {
    dma->color565(255, 90, 110), dma->color565(255, 170, 70),
    dma->color565(255, 230, 90), dma->color565(100, 230, 130),
    dma->color565(100, 190, 255)
  };
  int left = 0;
  for (int r = 0; r < 5; r++) {
    for (int c = 0; c < 16; c++) {
      if (bricks.at(r).at(c)) { left++; dma->fillRect(c * 4, 4 + r * 3, 3, 2, rowCols.at(r)); }
    }
  }
  if (!left) resetBricks();
  dma->fillRect((int)pad, PANEL_H - 4, 12, 2, dma->color565(220, 220, 255));
  dma->fillRect((int)bx, (int)by, 2, 2, dma->color565(255, 255, 255));
}

static void runArcadeTetris() {
  static std::array<std::array<uint8_t, 10>, 20> board;
  static int px = 3, py = 0, ptype = 0, prot = 0, score = 0;
  static const std::array<std::array<uint16_t, 4>, 7> SHAPES = {{
    {{0x0F00, 0x2222, 0x00F0, 0x4444}}, // I
    {{0x8E00, 0x6440, 0x0E20, 0x44C0}}, // J
    {{0x2E00, 0x4460, 0x0E80, 0xC440}}, // L
    {{0x6600, 0x6600, 0x6600, 0x6600}}, // O
    {{0x6C00, 0x4620, 0x06C0, 0x8C40}}, // S
    {{0x4E00, 0x4640, 0x0E40, 0x4C40}}, // T
    {{0xC600, 0x2640, 0x0C60, 0x4C80}}  // Z
  }};
  auto fits = [&](int nx, int ny, int nr) -> bool {
    uint16_t m = SHAPES.at(ptype).at(nr & 3);
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        if (m & (0x8000 >> (r * 4 + c))) {
          int bx = nx + c, by = ny + r;
          if (bx < 0 || bx >= 10 || by >= 20) return false;
          if (by >= 0 && board.at(by).at(bx)) return false;
        }
      }
    }
    return true;
  };
  auto spawn = [&]() {
    px = 3; py = 0; prot = 0;
    ptype = prng8(frameNo * 29 + score) % 7;
    if (!fits(px, py, prot)) {
      for (int r = 0; r < 20; r++) board.at(r).fill(0);
      score = 0;
    }
  };
  if (arcadeResetReq) {
    arcadeResetReq = false;
    for (int r = 0; r < 20; r++) board.at(r).fill(0);
    score = 0;
    spawn();
  }
  if (arcadeBtnA || arcadeDirY == -1) {
    arcadeBtnA = false;
    if (arcadeDirY == -1) arcadeDirY = 0;
    if (fits(px, py, prot + 1)) prot = (prot + 1) & 3;
  }
  if (arcadeDirX != 0 && (frameNo % 2) == 0) {
    if (fits(px + arcadeDirX, py, prot)) px += arcadeDirX;
    arcadeDirX = 0;
  }
  int dropDiv = (arcadeDirY == 1) ? 2 : 9;
  if ((frameNo % dropDiv) == 0) {
    if (!arcadePlayerActive() && (frameNo % 18) == 0) {
      int tx = (prng8(frameNo * 13) % 8);
      if (tx < px && fits(px - 1, py, prot)) px--;
      else if (tx > px && fits(px + 1, py, prot)) px++;
    }
    if (fits(px, py + 1, prot)) {
      py++;
    } else {
      uint16_t m = SHAPES.at(ptype).at(prot);
      for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
          if ((m & (0x8000 >> (r * 4 + c))) && py + r >= 0 && py + r < 20)
            board.at(py + r).at(px + c) = ptype + 1;
      for (int r = 19; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < 10; c++) if (!board.at(r).at(c)) full = false;
        if (full) {
          score += 10;
          for (int rr = r; rr > 0; rr--) board.at(rr) = board.at(rr - 1);
          board.at(0).fill(0);
          r++;
        }
      }
      spawn();
    }
  }
  const std::array<uint16_t, 8> COLS = {{
    0, dma->color565(0, 240, 240), dma->color565(60, 120, 255), dma->color565(255, 165, 0),
    dma->color565(255, 240, 40), dma->color565(60, 230, 90), dma->color565(190, 70, 255),
    dma->color565(255, 60, 80)
  }};
  dma->fillScreen(0);
  dma->drawRect(16, 1, 32, 62, dma->color565(70, 70, 100));
  for (int r = 0; r < 20; r++)
    for (int c = 0; c < 10; c++)
      if (board.at(r).at(c)) dma->fillRect(17 + c * 3, 2 + r * 3, 3, 3, COLS.at(board.at(r).at(c)));
  uint16_t m = SHAPES.at(ptype).at(prot);
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++)
      if (m & (0x8000 >> (r * 4 + c)))
        dma->fillRect(17 + (px + c) * 3, 2 + (py + r) * 3, 3, 3, COLS.at(ptype + 1));
}
// --- BOX 6 OF 8 ---
static void runArcadeFlappy() {
  static float by = 30, vy = 0;
  static int px = 64, gapY = 26;
  if (arcadeResetReq) {
    arcadeResetReq = false;
    by = 30; vy = 0; px = 64; gapY = 26;
  }
  if (arcadeBtnA || arcadeDirY == -1) {
    arcadeBtnA = false;
    arcadeDirY = 0;
    vy = -2.1f;
  } else if (!arcadePlayerActive() && by > gapY + 3) {
    vy = -1.8f;
  }
  vy += 0.22f;
  by += vy;
  px -= 1;
  if (px < -6) {
    px = 64;
    gapY = 14 + (prng8(frameNo * 19 + 7) % 34);
  }
  if (by < 1 || by > PANEL_H - 3 || (px < 15 && px + 6 > 11 && (by < gapY - 9 || by + 3 > gapY + 9))) {
    arcadeResetReq = true;
    return;
  }
  dma->fillScreen(0);
  uint16_t pipeCol = dma->color565(60, 210, 90);
  dma->fillRect(px, 0, 6, gapY - 9, pipeCol);
  dma->fillRect(px, gapY + 9, 6, PANEL_H - (gapY + 9), pipeCol);
  dma->fillRect(11, (int)by, 4, 3, dma->color565(255, 220, 40));
}

static void runArcadeInvaders() {
  static std::array<uint8_t, 24> aliens;
  static int px = 30, ax = 6, ay = 6, adir = 1, bx = -1, by = -1;
  if (arcadeResetReq) {
    arcadeResetReq = false;
    aliens.fill(1);
    px = 30; ax = 6; ay = 6; adir = 1; bx = -1; by = -1;
  }
  if (arcadePlayerActive()) {
    px = constrain(px + arcadeDirX * 2, 2, PANEL_W - 7);
  } else {
    px = 30 + (int)(sinf(frameNo * 0.08f) * 22);
  }
  if ((arcadeBtnA || arcadeDirY == -1 || !arcadePlayerActive()) && by < 0) {
    arcadeBtnA = false;
    if (arcadeDirY == -1) arcadeDirY = 0;
    bx = px + 2; by = PANEL_H - 7;
  }
  if (by >= 0) {
    by -= 3;
    for (int r = 0; r < 3; r++) {
      for (int c = 0; c < 8; c++) {
        int idx = r * 8 + c;
        if (!aliens.at(idx)) continue;
        int ex = ax + c * 6, ey = ay + r * 5;
        if (bx >= ex && bx <= ex + 4 && by >= ey && by <= ey + 3) {
          aliens.at(idx) = 0;
          by = -1;
        }
      }
    }
  }
  if ((frameNo % 6) == 0) {
    ax += adir;
    if (ax <= 2 || ax >= 14) { adir = -adir; ay += 2; }
    if (ay > 42) arcadeResetReq = true;
  }
  int alive = 0;
  dma->fillScreen(0);
  for (int r = 0; r < 3; r++) {
    uint16_t col = (r == 0) ? dma->color565(255, 80, 140) : (r == 1 ? dma->color565(120, 230, 255) : dma->color565(140, 255, 110));
    for (int c = 0; c < 8; c++) {
      if (aliens.at(r * 8 + c)) { alive++; dma->fillRect(ax + c * 6, ay + r * 5, 4, 3, col); }
    }
  }
  if (!alive) arcadeResetReq = true;
  if (by >= 0) dma->drawFastVLine(bx, by, 3, dma->color565(255, 255, 120));
  dma->fillRect(px, PANEL_H - 5, 5, 3, dma->color565(255, 255, 255));
  dma->drawPixel(px + 2, PANEL_H - 6, dma->color565(255, 255, 255));
}

static void runArcadeDino() {
  static float dy = 48, vy = 0;
  static int cx = 64, ch = 8;
  if (arcadeResetReq) {
    arcadeResetReq = false;
    dy = 48; vy = 0; cx = 64; ch = 8;
  }
  bool onGround = (dy >= 48.0f);
  if (onGround && (arcadeBtnA || arcadeDirY == -1 || (!arcadePlayerActive() && cx < 24))) {
    arcadeBtnA = false;
    arcadeDirY = 0;
    vy = -3.4f;
  }
  vy += 0.30f;
  dy += vy;
  if (dy >= 48.0f) { dy = 48.0f; vy = 0; }
  cx -= 2;
  if (cx < -4) { cx = 64; ch = 6 + (prng8(frameNo * 11) % 6); }
  if (cx < 14 && cx + 3 > 10 && dy + 6 > 54 - ch) {
    arcadeResetReq = true;
    return;
  }
  dma->fillScreen(0);
  dma->drawFastHLine(0, 54, PANEL_W, dma->color565(120, 120, 140));
  dma->fillRect(10, (int)dy, 4, 6, dma->color565(100, 230, 255));
  dma->fillRect(cx, 54 - ch, 3, ch, dma->color565(255, 100, 100));
}

static void runArcadeLife() {
  static std::array<std::array<uint8_t, 32>, 32> g, nxt;
  static uint16_t gen = 0;
  if (gen == 0 || (gen % 180) == 0 || arcadeResetReq) {
    arcadeResetReq = false;
    for (int y = 0; y < 32; y++)
      for (int x = 0; x < 32; x++) g.at(y).at(x) = (prng8(x * 37 + y * 91 + gen) & 1);
  }
  if ((frameNo % 3) == 0) {
    gen++;
    for (int y = 0; y < 32; y++) {
      for (int x = 0; x < 32; x++) {
        int n = 0;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++)
            if (dx || dy) n += g.at((y + dy + 32) & 31).at((x + dx + 32) & 31);
        nxt.at(y).at(x) = (n == 3 || (g.at(y).at(x) && n == 2)) ? 1 : 0;
      }
    }
    g = nxt;
  }
  dma->fillScreen(0);
  uint16_t col = dma->color565(120, 240, 200);
  for (int y = 0; y < 32; y++)
    for (int x = 0; x < 32; x++)
      if (g.at(y).at(x)) dma->fillRect(x * 2, y * 2, 2, 2, col);
}

void runArcade() {
  if (!frameDue) return;
  switch (arcadeGame) {
    case 0: runArcadeSnake(); break;
    case 1: runArcadePong(); break;
    case 2: runArcadeBreakout(); break;
    case 3: runArcadeTetris(); break;
    case 4: runArcadeFlappy(); break;
    case 5: runArcadeInvaders(); break;
    case 6: runArcadeDino(); break;
    default: runArcadeLife(); break;
  }
  panelPresent();
}
// --- BOX 7 OF 8 ---
/* ==================== 4. AMBIENT MODE (11 Visualizers) ==================== */
void startAmbient(int style = -1, bool showClock = true) {
  closeGif();
  if (style >= 0) ambientMode = (uint8_t)(style % 11);
  else            ambientMode = (ambientMode + 1) % 11;
  ambientClk = showClock;
  mode = MODE_AMBIENT;
  logLine("Mode -> AMBIENT #" + String(ambientMode));
}

static void drawAmbientClockOverlay() {
  if (!ambientClk) return;
  int hr = cfg24h ? tmNow.tm_hour : ((tmNow.tm_hour % 12) ? (tmNow.tm_hour % 12) : 12);
  String s = String(hr) + (tmNow.tm_min < 10 ? ":0" : ":") + String(tmNow.tm_min);
  int tw = textWidth(s, 1);
  int x = max(2, (PANEL_W - tw) / 2);
  int y = 28;
  uint16_t shadow = dma->color565(12, 12, 18);
  drawText(x - 1, y,     s, 1, shadow);
  drawText(x + 1, y,     s, 1, shadow);
  drawText(x,     y - 1, s, 1, shadow);
  drawText(x,     y + 1, s, 1, shadow);
  drawText(x,     y,     s, 1, dma->color565(255, 255, 255));
}

void runAmbient() {
  if (!frameDue) return;
  uint32_t f = frameNo;
  if (ambientMode == 0) {
    // 0: Matrix
    dma->fillScreen(0);
    for (int x = 0; x < PANEL_W; x += 2) {
      int head = ((int)(f * (1 + (x % 3))) + prng8(x * 19)) % (PANEL_H + 20);
      for (int t = 0; t < 14; t++) {
        int y = head - t;
        if (y >= 0 && y < PANEL_H) {
          uint8_t g = (t == 0) ? 255 : (uint8_t)(220 - t * 15);
          dma->drawPixel(x, y, dma->color565(t == 0 ? 180 : 0, g, t == 0 ? 180 : 20));
        }
      }
    }
  } else if (ambientMode == 1) {
    // 1: Starfield
    dma->fillScreen(0);
    for (int i = 0; i < 42; i++) {
      float ang = (prng8(i * 23 + 1) / 255.0f) * 6.28318f;
      float r = fmodf((f * 0.6f) + (prng8(i * 41) % 32), 32.0f);
      int x = 32 + (int)(cosf(ang) * r);
      int y = 32 + (int)(sinf(ang) * r);
      uint8_t b = (uint8_t)(80 + r * 5.4f);
      if (x >= 0 && x < PANEL_W && y >= 0 && y < PANEL_H)
        dma->drawPixel(x, y, dma->color565(b, b, 255));
    }
  } else if (ambientMode == 2) {
    // 2: Plasma
    for (int y = 0; y < PANEL_H; y += 2) {
      for (int x = 0; x < PANEL_W; x += 2) {
        uint8_t v = (uint8_t)(sinf((x + f) * 0.11f) * 63 + cosf((y - f) * 0.13f) * 63 + 128);
        uint16_t c = dma->color565(v, (uint8_t)(255 - v), (uint8_t)(128 + (v >> 1)));
        dma->fillRect(x, y, 2, 2, c);
      }
    }
  } else if (ambientMode == 3) {
    // 3: Fire
    dma->fillScreen(0);
    for (int x = 0; x < PANEL_W; x++) {
      int h = 14 + (prng8(x * 13 + (f / 2)) % 28);
      for (int y = 0; y < h; y++) {
        uint8_t r = 255;
        uint8_t g = (uint8_t)max(0, 220 - y * 7);
        dma->drawPixel(x, PANEL_H - 1 - y, dma->color565(r, g, 0));
      }
    }
  } else if (ambientMode == 4) {
    // 4: Lava Lamp
    dma->fillScreen(0);
    for (int b = 0; b < 5; b++) {
      int cx = 32 + (int)(sinf(f * 0.04f + b * 1.3f) * 18);
      int cy = 32 + (int)(cosf(f * 0.03f + b * 1.9f) * 18);
      dma->fillCircle(cx, cy, 9 + (b % 3) * 2,
                      dma->color565(255, 60 + b * 35, 150 - b * 20));
    }
// --- BOX 8 OF 8 ---
  } else if (ambientMode == 5) {
    // 5: Neon Equalizer (syncs to live Android BLE audio stream when active, else standalone beat sim)
    static std::array<uint8_t, 16> eqPeak = {0};
    bool liveEq = (bleEqLastAt != 0 && (millis() - bleEqLastAt) < 1500UL);
    dma->fillScreen(0);
    for (int b = 0; b < 16; b++) {
      int h = liveEq
        ? (int)bleEqBands[b]
        : (6 + (int)((sinf(f * 0.16f + b * 0.7f) + 1.0f) * 20.0f) + (prng8(b * 17 + (f / 3)) % 10));
      h = constrain(h, liveEq ? 1 : 4, PANEL_H - 4);
      if (h >= eqPeak.at(b)) eqPeak.at(b) = (uint8_t)h;
      else if (eqPeak.at(b) > 1 && (f % 2) == 0) eqPeak.at(b)--;

      for (int y = 0; y < h; y++) {
        uint16_t col = (y > 42) ? dma->color565(255, 60, 120)
                     : (y > 24) ? dma->color565(180, 90, 255)
                                : dma->color565(60, 220, 255);
        dma->fillRect(b * 4, PANEL_H - 1 - y, 3, 1, col);
      }
      int py = PANEL_H - 1 - eqPeak.at(b);
      if (py >= 0 && py < PANEL_H) {
        dma->fillRect(b * 4, py, 3, 1, dma->color565(255, 255, 255));
      }
    }
  } else if (ambientMode == 6) {
    // 6: Aurora
    dma->fillScreen(0);
    for (int x = 0; x < PANEL_W; x++) {
      int w1 = 22 + (int)(sinf(x * 0.10f + f * 0.05f) * 10);
      int w2 = 36 + (int)(cosf(x * 0.08f - f * 0.04f) * 10);
      for (int y = w1 - 8; y <= w1 + 8; y++)
        if (y >= 0 && y < PANEL_H)
          dma->drawPixel(x, y, dma->color565(20, 220 - abs(y - w1) * 22, 140));
      for (int y = w2 - 6; y <= w2 + 6; y++)
        if (y >= 0 && y < PANEL_H)
          dma->drawPixel(x, y, dma->color565(130, 50, 220 - abs(y - w2) * 26));
    }
  } else {
    // 7..10 Audio-Reactive Advanced Visualizers
    bool liveEq = (bleEqLastAt != 0 && (millis() - bleEqLastAt) < 1500UL);
    int bass = 0;
    int bands[16];
    for (int b = 0; b < 16; b++) {
      bands[b] = liveEq ? (int)bleEqBands[b]
                        : (5 + (int)((sinf(f * 0.14f + b * 0.65f) + 1.0f) * 16.0f));
      if (b < 4) bass += bands[b];
    }
    bass /= 4;
    if (ambientMode == 7) {
      // 7: Spinning 8-Bit Vinyl Turntable
      static float vinylAng = 0.0f;
      vinylAng += 0.08f + (bass * 0.006f);
      dma->fillScreen(dma->color565(8, 10, 16));
      const int cx = 31, cy = 32;
      dma->fillCircle(cx, cy, 27, dma->color565(20, 22, 28));
      dma->drawCircle(cx, cy, 27, dma->color565(70, 80, 100));
      dma->drawCircle(cx, cy, 22, dma->color565(38, 42, 54));
      dma->drawCircle(cx, cy, 17, dma->color565(42, 46, 58));
      for (int k = 0; k < 3; k++) {
        float a = vinylAng + k * 2.094f;
        int sx = cx + (int)(cosf(a) * 18.0f), sy = cy + (int)(sinf(a) * 18.0f);
        dma->drawPixel(sx, sy, dma->color565(180, 210, 255));
        int ix = cx + (int)(cosf(a + 0.5f) * 13.0f), iy = cy + (int)(sinf(a + 0.5f) * 13.0f);
        dma->drawPixel(ix, iy, dma->color565(120, 140, 175));
      }
      uint8_t glow = (uint8_t)constrain(120 + bass * 5, 120, 255);
      dma->fillCircle(cx, cy, 9, dma->color565(glow, 70, 95));
      dma->fillCircle(cx, cy, 2, dma->color565(245, 245, 250));
      // Tonearm
      dma->drawLine(58, 7, 56, 26, dma->color565(190, 200, 220));
      dma->drawLine(56, 26, 46, 36, dma->color565(235, 200, 90));
    } else if (ambientMode == 8) {
      // 8: Radial Beat Spectrum Ring
      dma->fillScreen(0);
      const int cx = 31, cy = 31;
      for (int b = 0; b < 16; b++) {
        float a = (b / 16.0f) * 6.28318f + f * 0.025f;
        int len = 10 + (constrain(bands[b], 0, 24) * 20) / 24;
        int x1 = cx + (int)(cosf(a) * 9.0f),  y1 = cy + (int)(sinf(a) * 9.0f);
        int x2 = cx + (int)(cosf(a) * len),   y2 = cy + (int)(sinf(a) * len);
        uint16_t col = dma->color565(60 + b * 12, 235 - b * 9, 255 - (b * 6));
        dma->drawLine(x1, y1, x2, y2, col);
        dma->drawPixel(x2, y2, dma->color565(255, 255, 255));
      }
      dma->drawCircle(cx, cy, 8 + min(3, bass / 8), dma->color565(80, 220, 255));
    } else if (ambientMode == 9) {
      // 9: Bass-Reactive Cyber Matrix
      dma->fillScreen(0);
      int speed = 1 + (bass / 7);
      for (int x = 0; x < PANEL_W; x += 2) {
        int band = bands[(x / 4) % 16];
        int head = ((int)(f * speed * (1 + (x % 3))) + prng8(x * 19)) % (PANEL_H + 18);
        int tailLen = 8 + min(12, band / 2);
        for (int t = 0; t < tailLen; t++) {
          int y = head - t;
          if (y >= 0 && y < PANEL_H) {
            uint8_t g = (t == 0) ? 255 : (uint8_t)max(20, 230 - t * 14);
            uint8_t bl = (band > 16) ? 140 : 35;
            dma->drawPixel(x, y, dma->color565(t == 0 ? 220 : 0, g, t == 0 ? 255 : bl));
          }
        }
      }
    } else {
      // 10: Live Waveform Oscilloscope
      dma->fillScreen(0);
      dma->drawFastHLine(0, 32, PANEL_W, dma->color565(18, 30, 44));
      int px = 0, py = 32;
      for (int x = 0; x < PANEL_W; x++) {
        int bi = (x * 15) / (PANEL_W - 1);
        float sgn = ((x % 8) < 4) ? 1.0f : -1.0f;
        float wave = sinf(x * 0.22f + f * 0.35f) * (2.0f + bands[bi] * 0.85f * sgn);
        int y = constrain(32 + (int)wave, 2, PANEL_H - 3);
        uint16_t col = dma->color565(40 + x * 3, 240 - x * 2, 255);
        if (x > 0) dma->drawLine(px, py, x, y, col);
        px = x; py = y;
      }
    }
  }
  drawAmbientClockOverlay();
  panelPresent();
}
