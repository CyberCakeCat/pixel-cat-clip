// Pixel cat hair clip, the simple version + "WE SURVIVED ANOTHER APOCALYPSE" screen
// No sleep tracker, no Wi-Fi: you pick the mood with the buttons.
//
// Board:   LilyGO T-Display-S3 (ESP32-S3, 1.9" 170 x 320 screen)
// Library: "GFX Library for Arduino" by Moon On Our Nation (Arduino_GFX)
// Arduino IDE: Tools > Board > esp32 > LilyGo T-Display-S3
//
// Screens: slept well, so-so, rough night, WE SURVIVED ANOTHER APOCALYPSE (Doto-style dots)
// Right button (KEY):  tap = next screen, hold 2 s = sleep, tap again = wake up
// Left button (BOOT):  tap = previous screen, hold 2 s = turn the picture upside down (and back)
// When the picture is upside down the buttons swap: the one on your right is always "next".
//
// Solder & Sugar (iot.ai.me), November 2026

#include <Arduino_GFX_Library.h>
#include "driver/rtc_io.h"

// ---------- things you can change ----------
#define BRIGHTNESS        150   // screen brightness 0..255, lower lasts longer
#define AUTO_SLEEP_MIN    180   // sleep by itself after this many minutes, 0 = never
#define HOLD_TO_SLEEP_MS  2000  // how long to hold the right button to sleep
#define HOLD_TO_FLIP_MS   2000  // how long to hold the left button to flip the picture

// ---------- T-Display-S3 pins ----------
#define PIN_POWER_ON 15   // must be HIGH for the screen to work on battery
#define PIN_BL       38   // backlight
#define BTN_LEFT      0   // BOOT button
#define BTN_RIGHT    14   // KEY button

Arduino_DataBus *bus = new Arduino_ESP32LCD8(
    7 /* DC */, 6 /* CS */, 8 /* WR */, 9 /* RD */,
    39, 40, 41, 42, 45, 46, 47, 48 /* D0..D7 */);
Arduino_GFX *gfx = new Arduino_ST7789(
    bus, 5 /* RST */, 1 /* landscape */, true /* IPS */, 170, 320,
    35, 0, 35, 0 /* offsets */);

// ---------- the pixel grid: 64 x 34 cells, 5 x 5 px each = 320 x 170 ----------
static const int GW = 64, GH = 34, CELL = 5;
static uint16_t G[GH][GW];   // what we want on screen
static uint16_t P[GH][GW];   // what is on screen now
static bool firstFrame = true;

static uint16_t rgb(uint32_t hex) {
  return ((hex >> 8) & 0xF800) | ((hex >> 5) & 0x07E0) | ((hex >> 3) & 0x001F);
}

// colours (same as the reel)
static uint16_t C_INK, C_HEAD, C_SPOT, C_INNER, C_MUZZLE, C_NOSE, C_BLUSH, C_TEAR,
    C_COFFEE, C_HEART, C_CLOUD, C_STEAM, BG_GOOD, BG_OK, BG_BAD;

static void initColours() {
  C_INK = rgb(0x1d1838);   C_HEAD = rgb(0xf9cf98);  C_SPOT = rgb(0xe3954d);
  C_INNER = rgb(0xf7a8bf); C_MUZZLE = rgb(0xfff4e2); C_NOSE = rgb(0xef7f9f);
  C_BLUSH = rgb(0xf7a0be); C_TEAR = rgb(0x78c3f0);  C_COFFEE = rgb(0x96603c);
  C_HEART = rgb(0xef5a82); C_CLOUD = rgb(0xa6a6c4); C_STEAM = rgb(0x8a84a8);
  BG_GOOD = rgb(0xcdf2d2); BG_OK = rgb(0xffecaa);   BG_BAD = rgb(0xf7d6e6);
}

static int rnd(float v) { return (int)floorf(v + 0.5f); }

static void setc(float x, float y, uint16_t c) {
  int xi = rnd(x), yi = rnd(y);
  if (xi >= 0 && yi >= 0 && xi < GW && yi < GH) G[yi][xi] = c;
}

static void rectc(int x, int y, int w, int h, uint16_t c) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) setc(x + i, y + j, c);
}

static void linec(float fx0, float fy0, float fx1, float fy1, uint16_t c) {
  int x0 = rnd(fx0), y0 = rnd(fy0), x1 = rnd(fx1), y1 = rnd(fy1);
  int dx = abs(x1 - x0), dy = -abs(y1 - y0);
  int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (;;) {
    setc(x0, y0, c);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
  }
}

// filled ellipse with a 1-cell outline
static bool inBlob(float cx, float cy, float rx, float ry, int x, int y) {
  float u = (x + 0.5f - cx) / rx, v = (y + 0.5f - cy) / ry;
  return u * u + v * v < 1.0f;
}
static void blob(float cx, float cy, float rx, float ry, uint16_t fill, uint16_t ink) {
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      if (!inBlob(cx, cy, rx, ry, x, y)) continue;
      bool edge = !inBlob(cx, cy, rx, ry, x + 1, y) || !inBlob(cx, cy, rx, ry, x - 1, y) ||
                  !inBlob(cx, cy, rx, ry, x, y + 1) || !inBlob(cx, cy, rx, ry, x, y - 1);
      G[y][x] = edge ? ink : fill;
    }
}

// filled triangle, optional outline
static float triD(float px, float py, float ax, float ay, float bx, float by) {
  return (px - bx) * (ay - by) - (ax - bx) * (py - by);
}
static bool inTri(const float t[6], int x, int y) {
  float px = x + 0.5f, py = y + 0.5f;
  float d1 = triD(px, py, t[0], t[1], t[2], t[3]);
  float d2 = triD(px, py, t[2], t[3], t[4], t[5]);
  float d3 = triD(px, py, t[4], t[5], t[0], t[1]);
  bool neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0;
  return !(neg && pos);
}
static void tri(float ax, float ay, float bx, float by, float cx, float cy,
                uint16_t fill, bool outline, uint16_t ink) {
  const float t[6] = {ax, ay, bx, by, cx, cy};
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      if (!inTri(t, x, y)) continue;
      bool edge = !inTri(t, x + 1, y) || !inTri(t, x - 1, y) || !inTri(t, x, y + 1) || !inTri(t, x, y - 1);
      G[y][x] = (edge && outline) ? ink : fill;
    }
}

static void heart(int x, int y, uint16_t c) {
  rectc(x, y, 2, 1, c); rectc(x + 3, y, 2, 1, c); rectc(x, y + 1, 5, 2, c);
  rectc(x + 1, y + 3, 3, 1, c); setc(x + 2, y + 4, c);
}

// mood: 0 = slept well, 1 = so-so, 2 = rough night; t = seconds (for the little animations)
static void drawCat(int mood, float t) {
  uint16_t bg = mood == 0 ? BG_GOOD : (mood == 1 ? BG_OK : BG_BAD);
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) G[y][x] = bg;

  int bob = ((int)floorf(t * 2.2f) % 2) ? 1 : 0;
  float cy = 17 + bob;

  // ears
  tri(18, cy - 3, 21, cy - 16, 29, cy - 8, C_HEAD, true, C_INK);
  tri(46, cy - 3, 43, cy - 16, 35, cy - 8, C_HEAD, true, C_INK);
  tri(20.5f, cy - 6, 22, cy - 13, 26.5f, cy - 8, C_INNER, false, 0);
  tri(43.5f, cy - 6, 42, cy - 13, 37.5f, cy - 8, C_INNER, false, 0);
  // head
  blob(32, cy, 14.2f, 10.6f, C_HEAD, C_INK);
  // tabby stripes
  rectc(29, cy - 10, 1, 3, C_SPOT); rectc(31, cy - 10, 2, 4, C_SPOT); rectc(34, cy - 10, 1, 3, C_SPOT);
  rectc(18, cy - 2, 3, 1, C_SPOT); rectc(18, cy, 2, 1, C_SPOT);
  rectc(43, cy - 2, 3, 1, C_SPOT); rectc(44, cy, 2, 1, C_SPOT);
  // muzzle and nose
  blob(32, cy + 4, 5.2f, 3.2f, C_MUZZLE, C_MUZZLE);
  rectc(31, cy + 2, 2, 1, C_NOSE);
  // whiskers
  linec(23, cy + 3, 15, cy + 2, C_INK); linec(23, cy + 5, 15, cy + 6, C_INK);
  linec(41, cy + 3, 49, cy + 2, C_INK); linec(41, cy + 5, 49, cy + 6, C_INK);

  const int ex[2] = {26, 38};
  float ey = cy - 1;

  if (mood == 0) {                       // slept well
    bool blink = fmodf(t, 3.2f) < 0.15f;
    for (int i = 0; i < 2; i++) {
      int x = ex[i];
      if (blink) linec(x - 2, ey + 1, x + 2, ey + 1, C_INK);
      else { linec(x - 2, ey + 1, x, ey - 1, C_INK); linec(x, ey - 1, x + 2, ey + 1, C_INK); }
    }
    rectc(21, cy + 1, 3, 1, C_BLUSH); rectc(40, cy + 1, 3, 1, C_BLUSH);
    setc(32, cy + 3, C_INK);
    linec(29, cy + 4, 30, cy + 5, C_INK); linec(30, cy + 5, 31, cy + 5, C_INK);
    setc(32, cy + 4, C_INK);
    linec(33, cy + 5, 34, cy + 5, C_INK); linec(34, cy + 5, 35, cy + 4, C_INK);
    for (int i = 0; i < 2; i++) {
      float k = fmodf(t * 0.55f + i * 0.5f, 1.0f);
      heart(i ? 55 : 4, rnd(27 - k * 22), C_HEART);
    }
  } else if (mood == 1) {                // so-so
    for (int i = 0; i < 2; i++) linec(ex[i] - 2, ey, ex[i] + 2, ey, C_INK);
    setc(32, cy + 3, C_INK); linec(30, cy + 5, 34, cy + 5, C_INK);
    // coffee cup
    rectc(54, 25, 6, 6, C_COFFEE);
    setc(60, 26, C_COFFEE); setc(61, 27, C_COFFEE); setc(61, 28, C_COFFEE); setc(60, 29, C_COFFEE);
    rectc(53, 31, 8, 1, C_INK);
    for (int i = 0; i < 2; i++) {
      float k = fmodf(t * 1.4f + i * 0.5f, 1.0f);
      if (k < 0.8f) {
        setc(55 + i * 3 + ((int)floorf(k * 6) % 2), 23 - k * 6, C_STEAM);
        setc(55 + i * 3 + ((int)floorf(k * 6 + 1) % 2), 22 - k * 6, C_STEAM);
      }
    }
  } else {                               // rough night
    for (int i = 0; i < 2; i++) {
      int x = ex[i];
      linec(x - 2, ey - 2, x + 2, ey + 2, C_INK); linec(x + 2, ey - 2, x - 2, ey + 2, C_INK);
    }
    for (int j = 0; j < 2; j++) {
      int x = ex[j];
      rectc(x - 1, ey + 3, 2, 2, C_TEAR);
      float k = fmodf(t * 1.2f + j * 0.45f, 1.0f);
      rectc(x - 1 + (j ? 3 : -3), rnd(ey + 5 + k * 10), 2, 2, C_TEAR);
    }
    int w = (int)floorf(t * 4) % 2;
    for (int i = 0; i < 7; i++) setc(29 + i, cy + 5 + ((i + w) % 2), C_INK);
    int cx = rnd(5 + sinf(t) * 1.5f);
    rectc(cx, 4, 9, 3, C_CLOUD); rectc(cx + 2, 2, 5, 2, C_CLOUD);
    for (int i = 0; i < 3; i++) {
      float k = fmodf(t * 2 + i * 0.33f, 1.0f);
      rectc(cx + 1 + i * 3, rnd(8 + k * 8), 1, 2, C_TEAR);
    }
  }
}


// ---------- "WE SURVIVED ANOTHER APOCALYPSE" screen ----------
// Letters are the 5 x 7 dot grid of the Doto font (one bit per dot, top row first).
struct Glyph { char c; uint8_t rows[7]; };
static const Glyph GLYPHS[] = {
  {'A', {0x04, 0x0A, 0x11, 0x11, 0x1F, 0x11, 0x11}},
  {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
  {'D', {0x1E, 0x09, 0x09, 0x09, 0x09, 0x09, 0x1E}},
  {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
  {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
  {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
  {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
  {'N', {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}},
  {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
  {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
  {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
  {'S', {0x0E, 0x11, 0x10, 0x0E, 0x01, 0x11, 0x0E}},
  {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
  {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
  {'V', {0x11, 0x11, 0x11, 0x0A, 0x0A, 0x0A, 0x04}},
  {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}},
  {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
};

static const uint8_t *glyphRows(char c) {
  for (unsigned i = 0; i < sizeof(GLYPHS) / sizeof(GLYPHS[0]); i++)
    if (GLYPHS[i].c == c) return GLYPHS[i].rows;
  return nullptr;
}

// width of a line in dots: letters are 5 dots + 1 gap, a space is 3 dots
static int lineDots(const char *t) {
  int x = 0;
  for (; *t; t++) x += (*t == ' ') ? 3 : 6;
  return x - 1;
}

struct TextRow { const char *text; int px, py, dw, dh; bool accent; };
static const TextRow ROWS[3] = {
  {"WE SURVIVED", 4, 4, 3, 3, false},
  {"ANOTHER",     4, 4, 3, 3, false},
  {"APOCALYPSE",  5, 5, 4, 4, true},   // bigger dots, red
};
static const int ROW_GAP[2] = {8, 12};

static const int SPARKS[4][2] = {{22, 40}, {290, 40}, {52, 72}, {262, 72}};

static void sparkle(int cx, int cy, uint16_t c) {
  const int p = 3;
  const int d[5][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (int i = 0; i < 5; i++) gfx->fillRect(cx + d[i][0] * p, cy + d[i][1] * p, p, p, c);
}

static void drawSurvivedText() {
  uint16_t bg = rgb(0xd9c6ff), ink = rgb(0x1d1838), red = rgb(0xe0262f);
  gfx->fillScreen(bg);
  int total = 0;
  for (int k = 0; k < 3; k++) total += 7 * ROWS[k].py;
  total += ROW_GAP[0] + ROW_GAP[1];
  int y0 = (170 - total) / 2;
  for (int k = 0; k < 3; k++) {
    const TextRow &r = ROWS[k];
    int w = lineDots(r.text);
    int x0 = (320 - ((w - 1) * r.px + r.dw)) / 2;
    int x = 0;
    for (const char *t = r.text; *t; t++) {
      if (*t == ' ') { x += 3; continue; }
      const uint8_t *g = glyphRows(*t);
      if (g) {
        for (int j = 0; j < 7; j++) {
          uint16_t c = r.accent ? red : ink;
          for (int i = 0; i < 5; i++)
            if (g[j] & (0x10 >> i))
              gfx->fillRect(x0 + (x + i) * r.px, y0 + j * r.py, r.dw, r.dh, c);
        }
      }
      x += 6;
    }
    y0 += 7 * r.py + (k < 2 ? ROW_GAP[k] : 0);
  }
}

// the text is drawn once; only the four sparkles twinkle
static void drawSurvived(float t, bool fresh) {
  static int lastPhase = -1;
  if (fresh) { drawSurvivedText(); lastPhase = -1; }
  int phase = (int)floorf(t * 1.6f) % 4;
  if (phase == lastPhase) return;
  lastPhase = phase;
  uint16_t on = rgb(0xffb84d), dim = rgb(0xeed7ff);
  for (int i = 0; i < 4; i++) sparkle(SPARKS[i][0], SPARKS[i][1], i == phase ? dim : on);
}

// only redraw the cells that changed, so it stays smooth
static void pushToScreen() {
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++)
      if (firstFrame || G[y][x] != P[y][x]) {
        gfx->fillRect(x * CELL, y * CELL, CELL, CELL, G[y][x]);
        P[y][x] = G[y][x];
      }
  firstFrame = false;
}

// ---------- backlight (works on both 2.x and 3.x ESP32 cores) ----------
static void backlightInit() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_BL, 10000, 8);
#else
  ledcSetup(0, 10000, 8);
  ledcAttachPin(PIN_BL, 0);
#endif
}
static void backlight(uint8_t v) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_BL, v);
#else
  ledcWrite(0, v);
#endif
}

// ---------- state ----------
RTC_DATA_ATTR int savedFace = 0;   // remembered while asleep
RTC_DATA_ATTR bool savedFlip = false;
static bool flipped = false;
static const int NUM_SCREENS = 4;   // 3 cats + the WE SURVIVED screen
static int face = 0;
static int shownFace = -1;
static unsigned long lastTouch = 0;
static unsigned long startMs = 0;

static void applyRotation() {
  gfx->setRotation(flipped ? 3 : 1);   // 1 = landscape, 3 = the same turned 180°
}

static void flipPicture() {
  flipped = !flipped;
  savedFlip = flipped;
  applyRotation();
  firstFrame = true;   // repaint everything the new way up
  shownFace = -1;
}

static void step(int dir) {
  face = (face + NUM_SCREENS + dir) % NUM_SCREENS;
}

static void goToSleep() {
  savedFace = face;
  for (int b = BRIGHTNESS; b > 0; b -= 10) { backlight(b); delay(15); }
  backlight(0);
  gfx->displayOff();
  while (digitalRead(BTN_RIGHT) == LOW) delay(10);   // let go first, or it wakes up at once
  delay(50);
  digitalWrite(PIN_POWER_ON, LOW);
  rtc_gpio_pullup_en((gpio_num_t)BTN_RIGHT);
  rtc_gpio_pulldown_dis((gpio_num_t)BTN_RIGHT);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)BTN_RIGHT, 0);
  esp_deep_sleep_start();
}

void setup() {
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);

  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) {
    rtc_gpio_deinit((gpio_num_t)BTN_RIGHT);
  }
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);

  initColours();
  gfx->begin();
  flipped = savedFlip;
  applyRotation();
  gfx->fillScreen(0x0000);
  backlightInit();
  backlight(BRIGHTNESS);

  face = savedFace % NUM_SCREENS;
  while (digitalRead(BTN_RIGHT) == LOW) delay(10);   // the wake-up press doesn't count as "next"
  lastTouch = startMs = millis();
}

void loop() {
  static bool leftWas = false, rightWas = false, longDone = false;
  static unsigned long rightDownAt = 0, leftDownAt = 0;
  static bool leftLong = false;

  bool left = digitalRead(BTN_LEFT) == LOW;
  bool right = digitalRead(BTN_RIGHT) == LOW;
  unsigned long now = millis();

  if (left && !leftWas) { leftDownAt = now; leftLong = false; }
  if (left && !leftLong && now - leftDownAt > HOLD_TO_FLIP_MS) { leftLong = true; flipPicture(); lastTouch = now; }
  if (!left && leftWas && !leftLong) { step(flipped ? 1 : -1); lastTouch = now; }   // previous (next when flipped)

  if (right && !rightWas) { rightDownAt = now; longDone = false; }
  if (right && !longDone && now - rightDownAt > HOLD_TO_SLEEP_MS) { longDone = true; goToSleep(); }
  if (!right && rightWas && !longDone) { step(flipped ? -1 : 1); lastTouch = now; }   // next (previous when flipped)

  leftWas = left;
  rightWas = right;

  if (AUTO_SLEEP_MIN > 0 && now - lastTouch > (unsigned long)AUTO_SLEEP_MIN * 60000UL) goToSleep();

  float t = (now - startMs) / 1000.0f;
  bool fresh = face != shownFace;
  if (face == 3) {
    drawSurvived(t, fresh);
  } else {
    if (fresh && shownFace == 3) firstFrame = true;   // coming back from the text: repaint the whole cat
    drawCat(face, t);
    pushToScreen();
  }
  shownFace = face;
  delay(40);   // about 25 frames a second, also debounces the buttons
}
