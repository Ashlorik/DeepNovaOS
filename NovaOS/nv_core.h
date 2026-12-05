// NovaOS core: pins, display, config, input, UI toolkit, LED, mirror, OLED.
#pragma once
#include <math.h>

#define P_SCLK 12
#define P_MOSI 11
#define P_MISO 14
#define P_TFT_CS 13
#define P_TFT_DC 9
#define P_TFT_RST 10
#define P_TFT_BL 15
#define P_SD_CS 21
#define P_JOY_X 4
#define P_JOY_Y 5
#define P_JOY_BTN 3
// Four action buttons (active-low, INPUT_PULLUP). The analog stick is the D-pad.
#define P_BTN_A 16
#define P_BTN_B 6
#define P_BTN_X 7
#define P_BTN_Y 2
#define P_OLED_SCL 41
#define P_OLED_SDA 42
#define P_BATT 8
#define P_AIN 1
#define P_SIGOUT 47
#define SW 160
#define SH 128
#define NOVA_VER "1.6"

using Dat = lgfx::textdatum_t;

// ---------------------------------------------------------------- display
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7735S _p;
  lgfx::Bus_SPI _b;
  lgfx::Light_PWM _l;
public:
  void tune(uint32_t hz, int ox, int oy, bool inv, bool rgb) {
    auto b = _b.config(); b.freq_write = hz; _b.config(b);
    auto c = _p.config(); c.offset_x = ox; c.offset_y = oy; c.invert = inv; c.rgb_order = rgb; _p.config(c);
  }
  void refreshColor(bool inv, bool rgb) {
    auto c = _p.config(); c.invert = inv; c.rgb_order = rgb; _p.config(c);
    startWrite(); writeCommand(inv ? 0x21 : 0x20); endWrite();
    setRotation(getRotation());
  }
  LGFX() {
    {
      auto c = _b.config();
      c.spi_host = SPI2_HOST; c.spi_mode = 0; c.freq_write = 40000000; c.freq_read = 16000000;
      c.spi_3wire = false; c.use_lock = true; c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = P_SCLK; c.pin_mosi = P_MOSI; c.pin_miso = P_MISO; c.pin_dc = P_TFT_DC;
      _b.config(c); _p.setBus(&_b);
    }
    {
      auto c = _p.config();
      c.pin_cs = P_TFT_CS; c.pin_rst = P_TFT_RST; c.pin_busy = -1;
      c.panel_width = 128; c.panel_height = 160; c.memory_width = 128; c.memory_height = 160;
      c.offset_x = 0; c.offset_y = 0; c.offset_rotation = 0;
      c.readable = false; c.invert = true; c.rgb_order = false; c.dlen_16bit = false; c.bus_shared = true;
      _p.config(c);
    }
    {
      auto c = _l.config();
      c.pin_bl = P_TFT_BL; c.invert = false; c.freq = 12000; c.pwm_channel = 7;
      _l.config(c); _p.setLight(&_l);
    }
    setPanel(&_p);
  }
};
LGFX lcd;
LGFX_Sprite sprite(&lcd);

// ---------------------------------------------------------------- config
struct Cfg {
  uint8_t bright = 200, accent = 0, cpu = 240, spi = 40, dim = 30;
  uint8_t ledMode = 1, ledPin = 0, ledInv = 0, invert = 1, rgb = 0, jx = 0, jy = 0;
  int8_t tz = 3, offx = 0, offy = 0;
  uint8_t theme = 0, boot = 0, lockOn = 0, autoWifi = 0;  // added in 1.2; the changed size resets old saved settings once
  uint32_t pinHash = 0;
} cfg;
Preferences prefs;
// Values come from NVS; a damaged blob must not produce out-of-range indexes or frequencies.
static void cfgSanitize() {
  Cfg d;
  if (cfg.cpu != 80 && cfg.cpu != 160 && cfg.cpu != 240) cfg.cpu = d.cpu;
  if (cfg.spi != 20 && cfg.spi != 27 && cfg.spi != 40 && cfg.spi != 60) cfg.spi = d.spi;
  if (cfg.accent >= 6) cfg.accent = d.accent;
  if (cfg.ledMode >= 3) cfg.ledMode = d.ledMode;
  if (cfg.ledPin >= 4) cfg.ledPin = d.ledPin;
  if (cfg.dim != 0 && cfg.dim != 15 && cfg.dim != 30 && cfg.dim != 60 && cfg.dim != 120) cfg.dim = d.dim;
  if (cfg.bright < 10) cfg.bright = d.bright;
  if (cfg.tz < -12 || cfg.tz > 14) cfg.tz = d.tz;
  cfg.ledInv = cfg.ledInv ? 1 : 0; cfg.invert = cfg.invert ? 1 : 0; cfg.rgb = cfg.rgb ? 1 : 0;
  cfg.jx = cfg.jx ? 1 : 0; cfg.jy = cfg.jy ? 1 : 0;
  if (cfg.theme >= 7) cfg.theme = 0;
  if (cfg.boot >= 2) cfg.boot = 0;
  cfg.lockOn = cfg.lockOn ? 1 : 0; cfg.autoWifi = cfg.autoWifi ? 1 : 0;
  if (!cfg.pinHash) cfg.lockOn = 0;  // lock without a stored PIN would lock the user out
  if (cfg.offx < -16 || cfg.offx > 16) cfg.offx = 0;
  if (cfg.offy < -16 || cfg.offy > 16) cfg.offy = 0;
}
void cfgLoad() {
  prefs.begin("nova", false);
  if (prefs.getBytesLength("cfg") == sizeof(Cfg)) prefs.getBytes("cfg", &cfg, sizeof(Cfg));
  cfgSanitize();
}
void cfgSave() { prefs.putBytes("cfg", &cfg, sizeof(Cfg)); }

// Live UI tuning values are stored separately so the original Cfg blob remains backward compatible.
static bool uiPortrait = false;
static uint8_t uiHomeScale = 100; // 80..100 percent
static uint8_t uiHomeGap = 4;     // pixels
static uint8_t uiMenuRow = 12;    // pixels
// Appearance profile: all values are stored separately from the legacy Cfg blob.
static uint8_t uiHomeStyle = 0;   // 0 cards, 1 outline, 2 neon
static uint8_t uiWallpaper = 1;   // 0 plain, 1 grid, 2 scanlines, 3 stars
static uint8_t uiHomeCols = 3;    // landscape only: 2 or 3
static uint8_t uiRadius = 5;      // tile corner radius
static bool uiShowClock = true, uiShowBattery = true, uiAnimations = true;
static bool uiAppliedPortrait = false;
static void uiTuneLoad() {
  Preferences p; p.begin("novaui", true);
  uiPortrait = p.getBool("portrait", false);
  uiHomeScale = constrain(p.getUChar("home", 100), 80, 100);
  uiHomeGap = constrain(p.getUChar("gap", 4), 2, 8);
  uiMenuRow = constrain(p.getUChar("row", 12), 10, 16);
  uiHomeStyle = constrain(p.getUChar("style", 0), 0, 2);
  uiWallpaper = constrain(p.getUChar("wall", 1), 0, 3);
  uiHomeCols = p.getUChar("cols", 3) == 2 ? 2 : 3;
  uiRadius = constrain(p.getUChar("radius", 5), 2, 8);
  uiShowClock = p.getBool("clock", true); uiShowBattery = p.getBool("battery", true);
  uiAnimations = p.getBool("anim", true);
  p.end();
}
static void uiTuneSave() {
  Preferences p; p.begin("novaui", false);
  p.putBool("portrait", uiPortrait); p.putUChar("home", uiHomeScale);
  p.putUChar("gap", uiHomeGap); p.putUChar("row", uiMenuRow);
  p.putUChar("style", uiHomeStyle); p.putUChar("wall", uiWallpaper);
  p.putUChar("cols", uiHomeCols); p.putUChar("radius", uiRadius);
  p.putBool("clock", uiShowClock); p.putBool("battery", uiShowBattery);
  p.putBool("anim", uiAnimations); p.end();
}
static bool uiApplyOrientation() {
  if (uiAppliedPortrait != uiPortrait) {
    lcd.setRotation(uiPortrait ? 0 : 1);
    uiAppliedPortrait = uiPortrait;
    return true;
  }
  return false;
}

uint16_t C_BG, C_PANEL, C_TXT, C_DIM, C_ACC, C_ACC2, C_OK, C_WARN, C_BAD;
uint8_t accRGB[3] = { 255, 40, 106 };
const char *ACC_NAMES[6] = { "Capri", "Cyan", "Green", "Amber", "Blue", "Violet" };
// theme: background, panel, dim text, main text (RGB)
const char *THEME_NAMES[7] = { "Midnight", "Matrix", "Cyberpunk", "Ocean", "Terminal", "Light", "Mono" };
static const uint8_t THEMES[7][12] = {
  { 8, 6, 18,   26, 22, 48,   140, 135, 170,  255, 255, 255 },
  { 0, 10, 2,   4, 32, 12,    80, 170, 100,   200, 255, 210 },
  { 12, 10, 0,  44, 36, 4,    175, 150, 50,   255, 245, 200 },
  { 2, 10, 22,  8, 34, 60,    120, 160, 195,  230, 245, 255 },
  { 12, 6, 0,   38, 20, 0,    175, 110, 40,   255, 190, 90 },
  { 236, 236, 242, 204, 204, 218, 90, 90, 112, 20, 20, 30 },
  { 10, 10, 10, 36, 36, 36,   150, 150, 150,  240, 240, 240 }
};
void applyAccent() {
  static const uint8_t a[6][6] = {
    {255, 40, 106, 0, 229, 255}, {0, 200, 255, 255, 70, 200}, {50, 255, 120, 255, 200, 0},
    {255, 176, 0, 255, 80, 40}, {80, 140, 255, 120, 255, 200}, {180, 100, 255, 255, 100, 160}
  };
  const uint8_t *p = a[cfg.accent % 6];
  accRGB[0] = p[0]; accRGB[1] = p[1]; accRGB[2] = p[2];
  C_ACC = lgfx::color565(p[0], p[1], p[2]);
  C_ACC2 = lgfx::color565(p[3], p[4], p[5]);
  const uint8_t *t = THEMES[cfg.theme % 7];
  C_BG = lgfx::color565(t[0], t[1], t[2]);
  C_PANEL = lgfx::color565(t[3], t[4], t[5]);
  C_DIM = lgfx::color565(t[6], t[7], t[8]);
  C_TXT = lgfx::color565(t[9], t[10], t[11]);
  C_OK = lgfx::color565(60, 255, 120);
  C_WARN = lgfx::color565(255, 190, 0);
  C_BAD = lgfx::color565(255, 60, 60);
}

// ---------------------------------------------------------------- sd
// sdReady: some storage is mounted. sdCard: it is the SD card; otherwise files live in the internal flash (LittleFS,
// the "spiffs" partition, about 1.5 MB), so every app works without a card.
bool sdReady = false, sdCard = false;
// Set while the USB host owns the card (MSC). Firmware must not touch the FAT then, or it gets corrupted.
volatile bool sdHostOwned = false;
static fs::FS &VFS() { return sdCard ? (fs::FS &)SD : (fs::FS &)LittleFS; }
static uint64_t nvTotal() { return sdCard ? (uint64_t)SD.cardSize() : (uint64_t)LittleFS.totalBytes(); }
static uint64_t nvUsed() { return sdCard ? (uint64_t)SD.usedBytes() : (uint64_t)LittleFS.usedBytes(); }
static void nvDirs() { VFS().mkdir("/nova"); VFS().mkdir("/nova/notes"); VFS().mkdir("/nova/chip8"); VFS().mkdir("/nova/shots"); }
bool sdMount() {
  if (sdReady) return true;
  sdCard = SD.begin(P_SD_CS, SPI, 25000000);
  if (!sdCard && !LittleFS.begin(true)) return false;  // no card: fall back to internal flash (formats it on first use)
  sdReady = true;
  nvDirs();
  return true;
}
// Switch from internal flash to a card that was inserted after boot. Not allowed while the PC owns the card.
bool sdRemount() {
  sdMount();
  if (sdCard) return true;
  if (!SD.begin(P_SD_CS, SPI, 25000000)) return false;
  sdCard = true; nvDirs();
  return true;
}
// A path must be absolute, short, free of "..", backslashes and control characters.
inline bool nvSafePath(const String &p) {
  if (p.length() < 1 || p.length() > 200 || p[0] != '/' || p.indexOf("..") >= 0) return false;
  for (size_t i = 0; i < p.length(); i++) { uint8_t c = p[i]; if (c < 32 || c == 127 || c == '\\') return false; }
  return true;
}
// A single file name typed on the device or sent by a browser: no separators, no "..", bounded length.
inline String nvCleanName(String n) {
  n.replace("/", ""); n.replace("\\", ""); n.replace("..", ""); n.trim();
  if (n.length() > 63) n = n.substring(0, 63);
  return n;
}

// ---------------------------------------------------------------- input
struct Btn {
  uint8_t pin; bool st = HIGH, last = HIGH; uint32_t ch = 0;
  void begin(uint8_t p) { pin = p; pinMode(p, INPUT_PULLUP); }
  void poll() { bool r = digitalRead(pin); if (r != last) { last = r; ch = millis(); } if (millis() - ch > 20) st = r; }
  bool held() const { return st == LOW; }
};
Btn bA, bB, bX, bY, bC;
struct In {
  bool up, down, left, right, ok, back, any;
  bool hU, hD, hL, hR, hC;
  bool a, b, x, y;             // one-frame press events
  bool hA, hB, hX, hY;         // held states for games/apps
  int tx, ty;
} in;
int joyCX = 2048, joyCY = 2048;
uint32_t lastAct = 0;
static bool pushHashOk = false;  // nvPresent skips the SPI push while the frame hash is unchanged
static uint32_t pushHash = 0;
static bool dHeld[4];
static uint32_t dNext[4];
static bool clkWas = false, clkLong = false;
static uint32_t clkAt = 0;

static bool repEdge(int i, bool h) {
  uint32_t n = millis();
  if (!h) { dHeld[i] = false; return false; }
  if (!dHeld[i]) { dHeld[i] = true; dNext[i] = n + 300; return true; }
  if (n >= dNext[i]) { dNext[i] = n + 110; return true; }
  return false;
}
// Called on every app/menu entry. Also forces the next frame to be pushed, because apps such as the
// image viewer draw straight to the panel and leave the sprite hash stale.
void blockHeld() { pushHashOk = false; for (int i = 0; i < 4; i++) { dHeld[i] = true; dNext[i] = millis() + 300; } }

static int tilt(int pin, int c, bool inv) {
  int d = analogRead(pin) - c;
  if (inv) d = -d;
  if (abs(d) < 550) return 0;
  d = d > 0 ? d - 550 : d + 550;
  return constrain((long)d * 1000 / 1500, -1000, 1000);
}
void joyCalib() {
  long sx = 0, sy = 0;
  for (int i = 0; i < 16; i++) { sx += analogRead(P_JOY_X); sy += analogRead(P_JOY_Y); delay(2); }
  joyCX = sx / 16; joyCY = sy / 16;
}
void ledPulse();
void inputPoll() {
  bA.poll(); bB.poll(); bX.poll(); bY.poll(); bC.poll();

  // Analog stick replaces the old four-way digital navigation buttons.
  in.tx = tilt(P_JOY_X, joyCX, cfg.jx);
  in.ty = tilt(P_JOY_Y, joyCY, cfg.jy);
  in.hU = in.ty < 0;
  in.hD = in.ty > 0;
  in.hL = in.tx < 0;
  in.hR = in.tx > 0;
  in.up = repEdge(0, in.hU); in.down = repEdge(1, in.hD);
  in.left = repEdge(2, in.hL); in.right = repEdge(3, in.hR);

  // A/B/X/Y are edge-triggered actions; held states are also exposed to games.
  static bool wasA = false, wasB = false, wasX = false, wasY = false;
  in.hA = bA.held(); in.hB = bB.held(); in.hX = bX.held(); in.hY = bY.held();
  in.a = in.hA && !wasA; in.b = in.hB && !wasB;
  in.x = in.hX && !wasX; in.y = in.hY && !wasY;
  wasA = in.hA; wasB = in.hB; wasX = in.hX; wasY = in.hY;

  // Keep the stick-click shortcut: short click = confirm, long click = back.
  in.hC = bC.held();
  bool stickOk = false, stickBack = false;
  if (in.hC && !clkWas) { clkAt = millis(); clkLong = false; }
  else if (in.hC && !clkLong && millis() - clkAt >= 450) { clkLong = true; stickBack = true; }
  else if (!in.hC && clkWas && !clkLong) stickOk = true;
  clkWas = in.hC;

  in.ok = in.a || stickOk;
  in.back = in.b || stickBack;
  in.any = in.hU || in.hD || in.hL || in.hR || in.hA || in.hB || in.hX || in.hY || in.hC;
  if (in.any) lastAct = millis();
  if (in.up || in.down || in.left || in.right || in.a || in.b || in.x || in.y || stickOk || stickBack) ledPulse();
}

// ---------------------------------------------------------------- time, battery
bool timeValid() { return time(nullptr) > 1700000000; }
bool localTm(struct tm &tm) {
  if (!timeValid()) return false;
  time_t t = time(nullptr) + cfg.tz * 3600;
  gmtime_r(&t, &tm);
  return true;
}
void setLocalTime(int Y, int M, int D, int h, int m, int s) {
  struct tm tm = {};
  tm.tm_year = Y - 1900; tm.tm_mon = M - 1; tm.tm_mday = D; tm.tm_hour = h; tm.tm_min = m; tm.tm_sec = s;
  time_t t = mktime(&tm) - cfg.tz * 3600;
  struct timeval tv = { t, 0 };
  settimeofday(&tv, nullptr);
}
// Called from the UI task and the OLED task. The flag keeps two cores from sampling the ADC at once.
int battPct() {
  static volatile uint32_t t = 0; static volatile int p = -1; static volatile bool busy = false;
  if ((!t || millis() - t > 3000) && !busy) {
    busy = true;
    t = millis();
    long s = 0;
    for (int i = 0; i < 8; i++) s += analogReadMilliVolts(P_BATT);
    int mv = s / 8 * 2;
    p = (mv < 2900 || mv > 4400) ? -1 : constrain((mv - 3300) * 100 / 850, 0, 100);
    busy = false;
  }
  return p;
}

// ---------------------------------------------------------------- led
// cfg.ledPin: 0 = RGB WS2812 on GPIO48, 1 = GPIO39, 2 = GPIO40, 3 = all
#define P_RGB_LED 48
static const uint8_t LEDP[2] = { 39, 40 };
static bool ledAtt[2] = { false, false };
static bool rgbOn = false;
static uint32_t rgbLast = 0xFFFFFFFF;
static void rgbSet(uint8_t r, uint8_t g, uint8_t b) {
  uint32_t k = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  if (k == rgbLast) return;
  rgbLast = k;
  rgbLedWrite(P_RGB_LED, r, g, b);
}
bool ledManual = false;
uint8_t ledManualVal = 0;
static uint32_t ledPulseUntil = 0;
void ledPulse() { ledPulseUntil = millis() + 60; }
void ledApply() {
  for (int i = 0; i < 2; i++) {
    bool want = cfg.ledPin == 3 || cfg.ledPin == i + 1;
    if (want && !ledAtt[i]) { ledcAttach(LEDP[i], 4000, 8); ledAtt[i] = true; }
    if (!want && ledAtt[i]) { ledcDetach(LEDP[i]); pinMode(LEDP[i], INPUT); ledAtt[i] = false; }
  }
  bool rgb = cfg.ledPin == 0 || cfg.ledPin == 3;
  if (!rgb && rgbOn) rgbSet(0, 0, 0);
  rgbOn = rgb;
}
void ledSet(uint8_t v) {
  uint8_t w = cfg.ledInv ? 255 - v : v;
  for (int i = 0; i < 2; i++) if (ledAtt[i]) ledcWrite(LEDP[i], w);
  if (rgbOn) rgbSet(accRGB[0] * (v / 3) / 255, accRGB[1] * (v / 3) / 255, accRGB[2] * (v / 3) / 255);
}
void ledTick() {
  static uint32_t t = 0;
  if (millis() - t < 15) return;
  t = millis();
  uint8_t v = 0;
  if (ledManual) v = ledManualVal;
  else if (cfg.ledMode == 1) {
    uint32_t p = millis() % 1500;
    v = p < 110 ? 220 : (p >= 220 && p < 330) ? 130 : 0;
  } else if (cfg.ledMode == 2) v = millis() < ledPulseUntil ? 255 : 0;
  ledSet(v);
}

// ---------------------------------------------------------------- log, mirror
volatile bool mirOn = false;
static volatile bool mirReady = false, mirForce = true;
static uint8_t *mirSnap = nullptr, *mirPrev = nullptr;
static TaskHandle_t mirTask = nullptr, oledTaskH = nullptr;
void logf(const char *f, ...) {
  if (mirOn) return;
  char b[128]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
  Serial.print(b);
}
static void mirrorTask(void *) {
  static uint8_t pkt[4 + SW * 2];
  uint32_t lastFull = 0;
  for (;;) {
    if (!mirOn || !mirReady) { vTaskDelay(2); continue; }
    bool full = mirForce || millis() - lastFull > 3000;
    if (full) { lastFull = millis(); mirForce = false; }
    for (int y = 0; y < SH; y++) {
      const uint8_t *r = mirSnap + y * SW * 2;
      uint8_t *p = mirPrev + y * SW * 2;
      if (!full && !memcmp(r, p, SW * 2)) continue;
      memcpy(p, r, SW * 2);
      pkt[0] = 0xAA; pkt[1] = 0x55; pkt[2] = y;
      uint8_t x = y;
      for (int i = 0; i < SW * 2; i++) { pkt[3 + i] = r[i]; x ^= r[i]; }
      pkt[3 + SW * 2] = x;
      const uint8_t *q = pkt; size_t n = sizeof pkt;
      while (n) { size_t w = Serial.write(q, n); q += w; n -= w; if (!w) vTaskDelay(1); }
    }
    mirReady = false;
  }
}
void mirrorInit() {
  mirSnap = (uint8_t *)heap_caps_malloc(SW * SH * 2, MALLOC_CAP_SPIRAM);
  mirPrev = (uint8_t *)heap_caps_malloc(SW * SH * 2, MALLOC_CAP_SPIRAM);
  if (!mirSnap) mirSnap = (uint8_t *)malloc(SW * SH * 2);
  if (!mirPrev) mirPrev = (uint8_t *)malloc(SW * SH * 2);
  if (!mirSnap || !mirPrev) return;  // mirror stays unavailable, mirrorSet() refuses to enable it
  xTaskCreatePinnedToCore(mirrorTask, "mirror", 4096, nullptr, 1, &mirTask, 0);
}
void mirrorSet(bool on, uint32_t baud) {
  if (on == mirOn) return;
  if (on) {
    if (!mirSnap || !mirPrev) return;
    Serial.flush(); Serial.updateBaudRate(baud);
    mirForce = true; mirReady = false; mirOn = true;
  } else {
    mirOn = false; delay(30); Serial.flush(); Serial.updateBaudRate(115200);
  }
}


// ---------------------------------------------------------------- DeepNova Display Stream (DNFR v1)
// Host sends 160x128 RGB565 rows. A complete frame is committed atomically to the panel.
// Packet: D3 4E | seq:u16 LE | row:u8 | payload_len:u16 LE | payload | crc16:u16 LE.
// row=0xFE commits a frame; row=0xFF exits stream mode. CRC-16/CCITT-FALSE covers
// seq..payload. The stream intentionally owns USB CDC while active.
static volatile bool dnStreamActive = false;
static uint8_t *dnStreamFrame = nullptr;
static bool dnStreamRows[SH];
static uint32_t dnStreamFrames = 0, dnStreamBadPackets = 0;
static uint16_t dnCrc16(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  while (len--) { crc ^= (uint16_t)(*data++) << 8; for (uint8_t i=0;i<8;i++) crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1; }
  return crc;
}
static bool dnStreamInit() {
  if (!dnStreamFrame) {
    dnStreamFrame = (uint8_t *)heap_caps_malloc(SW * SH * 2, MALLOC_CAP_SPIRAM);
    if (!dnStreamFrame) dnStreamFrame = (uint8_t *)malloc(SW * SH * 2);
  }
  return dnStreamFrame != nullptr;
}
static void dnStreamStart() {
  if (mirOn) mirrorSet(false, 115200);
  if (!dnStreamInit()) { Serial.println("DN_STREAM;ERR;NO_FRAME_BUFFER"); return; }
  memset(dnStreamRows, 0, sizeof(dnStreamRows));
  dnStreamFrames = 0; dnStreamBadPackets = 0;
  lcd.setRotation(1); uiAppliedPortrait = false; pushHashOk = false;
  Serial.flush(); Serial.updateBaudRate(115200);
  dnStreamActive = true;
  Serial.println("DN_STREAM;READY;160;128;RGB565;1");
}
static void dnStreamStop() {
  dnStreamActive = false;
  Serial.flush(); Serial.updateBaudRate(115200);
  pushHashOk = false;
  Serial.printf("DN_STREAM;STOPPED;frames=%lu;bad=%lu\n", (unsigned long)dnStreamFrames, (unsigned long)dnStreamBadPackets);
}
static void dnStreamPoll() {
  static uint8_t state = 0, hdr[5], payload[SW * 2], crcBytes[2];
  static uint16_t got = 0, expected = 0;
  static uint8_t hpos = 0, cpos = 0;
  while (Serial.available() > 0) {
    uint8_t b = (uint8_t)Serial.read();
    if (state == 0) { if (b == 0xD3) state = 1; }
    else if (state == 1) { if (b == 0x4E) { state = 2; hpos = 0; } else state = (b == 0xD3) ? 1 : 0; }
    else if (state == 2) {
      hdr[hpos++] = b;
      if (hpos == sizeof(hdr)) {
        expected = (uint16_t)hdr[3] | ((uint16_t)hdr[4] << 8);
        if (expected > sizeof(payload) || (hdr[2] == 0xFE && expected != 0) || (hdr[2] == 0xFF && expected != 0)) { state = 0; dnStreamBadPackets++; }
        else { got = 0; cpos = 0; state = expected ? 3 : 4; }
      }
    }
    else if (state == 3) { payload[got++] = b; if (got == expected) state = 4; }
    else if (state == 4) {
      crcBytes[cpos++] = b;
      if (cpos == 2) {
        uint8_t check[5 + SW * 2]; memcpy(check, hdr, 5); if (expected) memcpy(check + 5, payload, expected);
        uint16_t actual = dnCrc16(check, 5 + expected);
        uint16_t received = (uint16_t)crcBytes[0] | ((uint16_t)crcBytes[1] << 8);
        uint8_t row = hdr[2];
        if (actual == received) {
          if (row == 0xFF) { state = 0; dnStreamStop(); return; }
          if (row == 0xFE) {
            bool complete = true; for (int y=0;y<SH;y++) if (!dnStreamRows[y]) { complete = false; break; }
            if (complete) { lcd.pushImage(0, 0, SW, SH, (uint16_t *)dnStreamFrame); dnStreamFrames++; }
            memset(dnStreamRows, 0, sizeof(dnStreamRows));
          } else if (row < SH && expected == SW * 2) {
            memcpy(dnStreamFrame + (size_t)row * SW * 2, payload, expected); dnStreamRows[row] = true;
          } else dnStreamBadPackets++;
        } else dnStreamBadPackets++;
        state = 0;
      }
    }
  }
}

// ---------------------------------------------------------------- shared I2C bus mutex (OLED + MPU6050)
SemaphoreHandle_t motionI2cMutex = nullptr;

// ---------------------------------------------------------------- oled (second display, own task)
U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, P_OLED_SCL, P_OLED_SDA);
volatile bool oledPause = false;
const char *curApp = "Home";
static void oledTask(void *) {
  if (motionI2cMutex) xSemaphoreTake(motionI2cMutex, portMAX_DELAY);
  u8g2.begin();
  if (motionI2cMutex) xSemaphoreGive(motionI2cMutex);
  for (;;) {
    if (!oledPause && (!motionI2cMutex || xSemaphoreTake(motionI2cMutex, pdMS_TO_TICKS(40)) == pdTRUE)) {
      char l1[28], l2[28], l3[28];
      snprintf(l1, sizeof l1, "CPU %uMHz  heap %uk", (unsigned)getCpuFrequencyMhz(), (unsigned)(ESP.getFreeHeap() / 1024));
      snprintf(l2, sizeof l2, "psram %uk  sd %s", (unsigned)(ESP.getFreePsram() / 1024), !sdReady ? "--" : sdCard ? "ok" : "flash");
      uint32_t s = millis() / 1000;
      int b = battPct();
      if (b >= 0) snprintf(l3, sizeof l3, "up %02u:%02u:%02u  bat %d%%", (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(s % 60), b);
      else snprintf(l3, sizeof l3, "up %02u:%02u:%02u", (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(s % 60));
      u8g2.firstPage();
      do {
        u8g2.setFont(u8g2_font_6x10_tf);
        u8g2.drawStr(0, 9, "NOVA OS " NOVA_VER);
        u8g2.drawHLine(0, 12, 128);
        u8g2.setFont(u8g2_font_helvB12_tr);
        u8g2.drawStr(0, 29, curApp);
        u8g2.setFont(u8g2_font_5x7_tf);
        u8g2.drawStr(0, 41, l1); u8g2.drawStr(0, 51, l2); u8g2.drawStr(0, 61, l3);
      } while (u8g2.nextPage());
      if (motionI2cMutex) xSemaphoreGive(motionI2cMutex);
    }
    vTaskDelay(600);
  }
}
// 6 KB: snprintf with several %u plus the u8g2 page loop is too close to 4 KB.
void oledInit() {
  if (!motionI2cMutex) motionI2cMutex = xSemaphoreCreateMutex();
  Wire.begin(P_OLED_SDA, P_OLED_SCL, 400000);
  xTaskCreatePinnedToCore(oledTask, "oled", 6144, nullptr, 1, &oledTaskH, 0);
}
void oledHold(bool h) { oledPause = h; if (h) delay(120); }

// ---------------------------------------------------------------- draw helpers
void cls() { sprite.fillScreen(C_BG); }
static void uiPaintWallpaper() {
  sprite.fillScreen(C_BG);
  if (uiWallpaper == 1) {
    for (int x = 0; x < SW; x += 10) sprite.drawFastVLine(x, 14, SH - 14, C_PANEL);
    for (int y = 14; y < SH; y += 10) sprite.drawFastHLine(0, y, SW, C_PANEL);
  } else if (uiWallpaper == 2) {
    for (int y = 16; y < SH; y += 4) sprite.drawFastHLine(0, y, SW, C_PANEL);
  } else if (uiWallpaper == 3) {
    // Deterministic sparse starfield; no random calls or heap allocations in the render loop.
    for (int i = 0; i < 24; ++i) {
      int x = (i * 47 + 13) % SW, y = 16 + (i * 29 + 7) % (SH - 16);
      sprite.drawPixel(x, y, (i % 4) ? C_PANEL : C_DIM);
    }
  }
}
void txt(const char *s, int x, int y, uint16_t c, int sz = 1, Dat d = lgfx::top_left) {
  sprite.setTextDatum(d); sprite.setTextSize(sz); sprite.setTextColor(c); sprite.drawString(s, x, y);
}
void tf(int x, int y, uint16_t c, int sz, Dat d, const char *f, ...) {
  char b[96]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
  txt(b, x, y, c, sz, d);
}
void screenshot();
static void uiStudioReply() {
  Serial.printf("NOVA_UI;bright=%u;accent=%u;theme=%u;offx=%d;offy=%d;invert=%u;rgb=%u;portrait=%u;home=%u;gap=%u;row=%u;style=%u;wall=%u;cols=%u;radius=%u;clock=%u;battery=%u;anim=%u\n",
    cfg.bright, cfg.accent, cfg.theme, cfg.offx, cfg.offy, cfg.invert, cfg.rgb,
    uiPortrait ? 1 : 0, uiHomeScale, uiHomeGap, uiMenuRow, uiHomeStyle, uiWallpaper,
    uiHomeCols, uiRadius, uiShowClock, uiShowBattery, uiAnimations);
}
static void uiStudioSet(const char *key, int value) {
  if (!strcmp(key, "bright")) { cfg.bright = constrain(value, 10, 255); lcd.setBrightness(cfg.bright); }
  else if (!strcmp(key, "accent")) { cfg.accent = constrain(value, 0, 5); applyAccent(); }
  else if (!strcmp(key, "theme")) { cfg.theme = constrain(value, 0, 6); applyAccent(); }
  else if (!strcmp(key, "offx")) { cfg.offx = constrain(value, -16, 16); lcd.tune(cfg.spi * 1000000UL, cfg.offx, cfg.offy, cfg.invert, cfg.rgb); lcd.setRotation(lcd.getRotation()); }
  else if (!strcmp(key, "offy")) { cfg.offy = constrain(value, -16, 16); lcd.tune(cfg.spi * 1000000UL, cfg.offx, cfg.offy, cfg.invert, cfg.rgb); lcd.setRotation(lcd.getRotation()); }
  else if (!strcmp(key, "invert")) { cfg.invert = value ? 1 : 0; lcd.refreshColor(cfg.invert, cfg.rgb); }
  else if (!strcmp(key, "rgb")) { cfg.rgb = value ? 1 : 0; lcd.refreshColor(cfg.invert, cfg.rgb); }
  else if (!strcmp(key, "portrait")) { uiPortrait = value != 0; uiTuneSave(); }
  else if (!strcmp(key, "home")) { uiHomeScale = constrain(value, 80, 100); uiTuneSave(); }
  else if (!strcmp(key, "gap")) { uiHomeGap = constrain(value, 2, 8); uiTuneSave(); }
  else if (!strcmp(key, "row")) { uiMenuRow = constrain(value, 10, 16); uiTuneSave(); }
  else if (!strcmp(key, "style")) { uiHomeStyle = constrain(value, 0, 2); uiTuneSave(); }
  else if (!strcmp(key, "wall")) { uiWallpaper = constrain(value, 0, 3); uiTuneSave(); }
  else if (!strcmp(key, "cols")) { uiHomeCols = value == 2 ? 2 : 3; uiTuneSave(); }
  else if (!strcmp(key, "radius")) { uiRadius = constrain(value, 2, 8); uiTuneSave(); }
  else if (!strcmp(key, "clock")) { uiShowClock = value != 0; uiTuneSave(); }
  else if (!strcmp(key, "battery")) { uiShowBattery = value != 0; uiTuneSave(); }
  else if (!strcmp(key, "anim")) { uiAnimations = value != 0; uiTuneSave(); }
  else return;
  uiStudioReply();
}
void serialCmd(char *s) {
  if (!strcmp(s, "DN_STREAM 1")) { if (!mirOn) dnStreamStart(); return; }
  if (!strcmp(s, "DN_STREAM 0")) { if (dnStreamActive) dnStreamStop(); return; }
  if (!strncmp(s, "NOVA_UI?", 8)) { if (!mirOn) uiStudioReply(); return; }
  if (!strncmp(s, "NOVA_UI ", 8)) {
    if (mirOn) return;
    char *key = s + 8; char *sp = strchr(key, ' ');
    if (sp) { *sp++ = 0; uiStudioSet(key, atoi(sp)); }
    else if (!strcmp(key, "save")) { cfgSave(); uiTuneSave(); uiStudioReply(); }
    else uiStudioReply();
    return;
  }
  if (!strncmp(s, "mirror on", 9)) { uint32_t b = atoi(s + 9); mirrorSet(true, b >= 115200 ? b : 921600); }
  else if (!strcmp(s, "mirror off")) mirrorSet(false, 0);
  else if (!strcmp(s, "shot")) screenshot();
  else if (!strcmp(s, "reboot")) ESP.restart();
  else if (!strcmp(s, "info")) {
    logf("NovaOS %s cpu=%uMHz heap=%u minheap=%u psram=%u sd=%d\n", NOVA_VER, (unsigned)getCpuFrequencyMhz(), (unsigned)ESP.getFreeHeap(),
         (unsigned)ESP.getMinFreeHeap(), (unsigned)ESP.getFreePsram(), (int)sdReady);
    logf("stack free (bytes): loop=%u oled=%u mirror=%u\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr),
         oledTaskH ? (unsigned)uxTaskGetStackHighWaterMark(oledTaskH) : 0u, mirTask ? (unsigned)uxTaskGetStackHighWaterMark(mirTask) : 0u);
  }
}
void serialPoll() {
  if (dnStreamActive) { dnStreamPoll(); return; }
  static char buf[48]; static int n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { buf[n] = 0; if (n) serialCmd(buf); n = 0; }
    else if (n < 47) buf[n++] = c;
  }
}
static bool dimmed = false;
bool nvFrame() {
  inputPoll(); serialPoll(); ledTick();
  if (cfg.dim && !dimmed && millis() - lastAct > cfg.dim * 1000UL) { dimmed = true; lcd.setBrightness(6); }
  else if (dimmed && millis() - lastAct < 500) { dimmed = false; lcd.setBrightness(cfg.bright); }
  static bool fired = false; static uint32_t combo = 0;
  if (in.hU && in.hD) { if (!combo) combo = millis(); else if (!fired && millis() - combo > 800) { fired = true; screenshot(); } }
  else { combo = 0; fired = false; }
  return !in.back;
}
void nvPresent() {
  bool push = true;
  if (!mirOn) {
    // FNV-style hash over the 40 KB frame (~0.1 ms). Any single changed word changes the hash, so a static
    // screen (menus, viewers) costs no SPI transfer and the loop sleeps longer.
    const uint32_t *w = (const uint32_t *)sprite.getBuffer();
    uint32_t h = 2166136261u;
    for (int i = 0; i < SW * SH / 2; i++) h = (h ^ w[i]) * 16777619u;
    if (pushHashOk && h == pushHash) push = false;
    pushHash = h; pushHashOk = true;
  } else pushHashOk = false;
  if (push) {
    sprite.pushSprite(0, 0);
    if (mirOn && !mirReady) { memcpy(mirSnap, sprite.getBuffer(), SW * SH * 2); __sync_synchronize(); mirReady = true; }
  }
  delay(push ? 1 : 10);
}

void screenshot() {
  if (sdHostOwned) return;  // USB host owns the card
  if (!sdMount()) return;
  char p[40];
  for (int i = 0; i < 1000; i++) { snprintf(p, sizeof p, "/nova/shots/s%03d.bmp", i); if (!VFS().exists(p)) break; }
  File f = VFS().open(p, FILE_WRITE);
  if (!f) return;
  uint8_t h[54] = { 'B', 'M' };
  uint32_t sz = 54 + SW * SH * 3;
  memcpy(h + 2, &sz, 4); h[10] = 54; h[14] = 40;
  int32_t w = SW, hh = SH; memcpy(h + 18, &w, 4); memcpy(h + 22, &hh, 4);
  h[26] = 1; h[28] = 24;
  uint32_t isz = SW * SH * 3; memcpy(h + 34, &isz, 4);
  f.write(h, 54);
  static uint8_t row[SW * 3];
  for (int y = SH - 1; y >= 0; y--) {
    for (int x = 0; x < SW; x++) {
      auto c = sprite.readPixelRGB(x, y);
      row[x * 3] = c.b; row[x * 3 + 1] = c.g; row[x * 3 + 2] = c.r;
    }
    f.write(row, sizeof row);
  }
  f.close();
  logf("[shot] %s\n", p);
}

// ---------------------------------------------------------------- ui toolkit
void uiBar(const char *title) {
  sprite.fillRect(0, 0, SW, 12, C_PANEL);
  sprite.drawFastHLine(0, 12, SW, C_ACC);
  txt(title, 4, 2, C_TXT);
  char r[24] = ""; struct tm tm;
  if (localTm(tm)) snprintf(r, sizeof r, "%02d:%02d", tm.tm_hour, tm.tm_min);
  int b = battPct();
  if (b >= 0) { char t[8]; snprintf(t, sizeof t, "%s%d%%", r[0] ? " " : "", b); strlcat(r, t, sizeof r); }
  if (r[0]) txt(r, SW - 3, 2, C_DIM, 1, lgfx::top_right);
  int rx = SW - 3 - strlen(r) * 6 - 5;
  if (WiFi.status() == WL_CONNECTED) { sprite.fillCircle(rx, 6, 2, C_OK); rx -= 7; }
  if (sdReady) sprite.fillCircle(rx, 6, 2, C_ACC2);
}
void uiHint(const char *s) { txt(s, SW / 2, SH - 2, C_DIM, 1, lgfx::bottom_center); }
void toast(const char *s, int ms = 900) {
  int w = strlen(s) * 6 + 12;
  sprite.fillRoundRect((SW - w) / 2, SH / 2 - 10, w, 20, 4, C_PANEL);
  sprite.drawRoundRect((SW - w) / 2, SH / 2 - 10, w, 20, 4, C_ACC);
  txt(s, SW / 2, SH / 2, C_TXT, 1, lgfx::middle_center);
  nvPresent();
  delay(ms);
}
bool needSD() { if (sdMount()) return true; toast("No storage"); return false; }

int uiMenu(const char *title, const std::vector<String> &it, int sel = 0) {
  int n = it.size();
  if (!n) return -1;
  const int rows = max(5, (SH - 20) / uiMenuRow);
  int top = 0;
  if (sel < 0 || sel >= n) sel = 0;
  int lastSel = -1, lastTop = -1; uint32_t lastDraw = 0;
  blockHeld();
  while (nvFrame()) {
    if (in.up) sel = (sel + n - 1) % n;
    if (in.down) sel = (sel + 1) % n;
    if (in.ok) return sel;
    if (sel < top) top = sel;
    if (sel >= top + rows) top = sel - rows + 1;
    // The menu is static: redraw on change and twice a second (clock, battery), not at ~100 fps.
    if (sel == lastSel && top == lastTop && millis() - lastDraw < 500) { delay(8); continue; }
    lastSel = sel; lastTop = top; lastDraw = millis();
    cls(); uiBar(title);
    for (int i = 0; i < rows && top + i < n; i++) {
      int y = 14 + i * uiMenuRow; bool s = top + i == sel;
      if (s) {
        if (uiHomeStyle == 0) sprite.fillRoundRect(1, y, SW - 5, uiMenuRow, uiRadius, C_PANEL);
        else if (uiHomeStyle == 1) sprite.drawFastHLine(4, y + uiMenuRow - 1, SW - 10, C_ACC);
        else { sprite.drawRoundRect(1, y, SW - 5, uiMenuRow, uiRadius, C_ACC); sprite.fillRect(2, y + 2, 2, uiMenuRow - 4, C_ACC); }
        if (uiHomeStyle != 1) sprite.fillRect(2, y + 2, 2, uiMenuRow - 4, C_ACC);
      }
      txt(it[top + i].c_str(), 7, y + max(1, (uiMenuRow - 8) / 2), s ? C_TXT : C_DIM);
    }
    if (n > rows) { int area = SH - 20; int bh = area * rows / n; sprite.fillRect(SW - 2, 14 + (area - bh) * top / (n - rows), 2, bh, C_ACC); }
    uiHint("STICK MOVE  A:OK  B:BACK");
    nvPresent();
  }
  return -1;
}

bool confirm(const char *msg) {
  bool yes = false;
  blockHeld();
  while (nvFrame()) {
    if (in.left || in.right) yes = !yes;
    if (in.ok) return yes;
    cls(); uiBar("Confirm");
    txt(msg, SW / 2, 40, C_TXT, 1, lgfx::middle_center);
    for (int i = 0; i < 2; i++) {
      bool s = (i == 0) == yes;
      sprite.fillRoundRect(20 + i * 70, 62, 50, 22, 4, s ? C_ACC : C_PANEL);
      txt(i ? "No" : "Yes", 45 + i * 70, 73, s ? C_BG : C_DIM, 1, lgfx::middle_center);
    }
    nvPresent();
  }
  return false;
}

bool keyboard(const char *title, String &s, int maxLen = 32) {
  static const char *pg[3][4] = {
    { "1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm._@" },
    { "1234567890", "QWERTYUIOP", "ASDFGHJKL_", "ZXCVBNM,:/" },
    { "!@#$%^&*()", "-_=+[]{}\\|", ";:'\",.<>/?", "~`#%&*+=:;" }
  };
  static const char *spec[4] = { "Aa", "DEL", "SPC", "OK" };
  int page = 0, cx = 0, cy = 0;
  String v = s;
  blockHeld();
  while (nvFrame()) {
    if (in.left) cx = (cx + (cy == 4 ? 3 : 9)) % (cy == 4 ? 4 : 10);
    if (in.right) cx = (cx + 1) % (cy == 4 ? 4 : 10);
    // cx*3+1 reached 10 for the last special key, one past the 10-char row (appended a NUL byte).
    if (in.up) { if (cy == 4) cx = min(cx * 3 + 1, 9); cy = (cy + 4) % 5; if (cy == 4) cx = min(cx / 3, 3); }
    if (in.down) { cy = (cy + 1) % 5; if (cy == 4) cx = min(cx / 3, 3); }
    if (in.ok) {
      if (cy < 4) { if ((int)v.length() < maxLen) v += pg[page][cy][cx]; }
      else if (cx == 0) page = (page + 1) % 3;
      else if (cx == 1) { if (v.length()) v.remove(v.length() - 1); }
      else if (cx == 2) { if ((int)v.length() < maxLen) v += ' '; }
      else { s = v; return true; }
    }
    cls(); uiBar(title);
    sprite.drawRect(2, 15, SW - 4, 13, C_ACC);
    String shown = v.length() > 24 ? v.substring(v.length() - 24) : v;
    txt((shown + "_").c_str(), 5, 18, C_TXT);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) {
      bool sel = cy == r && cx == c;
      int x = c * 16, y = 32 + r * 16;
      if (sel) sprite.fillRoundRect(x + 1, y, 14, 14, 3, C_ACC);
      char t[2] = { pg[page][r][c], 0 };
      txt(t, x + 8, y + 7, sel ? C_BG : C_TXT, 1, lgfx::middle_center);
    }
    for (int c = 0; c < 4; c++) {
      bool sel = cy == 4 && cx == c;
      sprite.fillRoundRect(c * 40 + 1, 96, 38, 14, 3, sel ? C_ACC : C_PANEL);
      txt(spec[c], c * 40 + 20, 103, sel ? C_BG : C_DIM, 1, lgfx::middle_center);
    }
    uiHint("hold: cancel");
    nvPresent();
  }
  return false;
}
