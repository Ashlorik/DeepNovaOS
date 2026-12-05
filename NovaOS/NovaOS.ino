// DeepNovaOS 1.5 - ESP32-S3, ST7735 160x128, SD, SSD1306, MPU6050.
#include <Preferences.h>
#include <SPI.h>
#include <FS.h>
#include <SD.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <time.h>
#include <sys/time.h>
#include <vector>
#include <algorithm>
#include <esp_heap_caps.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <U8g2lib.h>

#include "nv_core.h"
#include "nv_tools.h"
#include "nv_games.h"
#include "nv_chip8.h"
#include "nv_net.h"
#include "nv_web.h"
#include "nv_usb.h"
#include "nv_xgames.h"
#include "nv_xtools.h"
#include "nv_xdemos.h"
#include "nv_nova2.h"
#include "nv_motion.h"
#include "nv_arcade.h"

struct App { const char *name; void (*fn)(); };
struct Cat { const char *name; const App *apps; int n; };

static void runApp(const App &a) {
  curApp = a.name;
  blockHeld();
  a.fn();
  curApp = "Home";
  ledManual = false;
  blockHeld();
}

static void appMenu(const Cat &c) {
  int sel = 0;
  while (true) {
    std::vector<String> it;
    for (int i = 0; i < c.n; i++) it.push_back(c.apps[i].name);
    sel = uiMenu(c.name, it, sel);
    if (sel < 0) return;
    runApp(c.apps[sel]);
  }
}

// ---------------------------------------------------------------- settings
static void doMirror() { mirrorSet(!mirOn, 921600); toast(mirOn ? "Mirror ON" : "Mirror OFF"); }
static void doReboot() { toast("Rebooting"); delay(300); ESP.restart(); }
static void doRemount() { toast(sdRemount() ? (sdCard ? "SD card active" : "No SD") : "No SD card"); }
static void doShot() { screenshot(); toast("Saved to /nova/shots"); }

static void appUiStudio() {
  static const char *styles[] = { "Cards", "Outline", "Neon" };
  static const char *walls[] = { "Plain", "Grid", "Scanlines", "Stars" };
  int sel = 0;
  while (true) {
    std::vector<String> it;
    it.push_back(String("Home style: ") + styles[uiHomeStyle]);
    it.push_back(String("Wallpaper: ") + walls[uiWallpaper]);
    it.push_back(String("Home columns: ") + uiHomeCols);
    it.push_back(String("Tile size: ") + uiHomeScale + "%");
    it.push_back(String("Tile gap: ") + uiHomeGap + " px");
    it.push_back(String("Corner radius: ") + uiRadius + " px");
    it.push_back(String("Menu row: ") + uiMenuRow + " px");
    it.push_back(String("Show clock: ") + (uiShowClock ? "yes" : "no"));
    it.push_back(String("Show battery: ") + (uiShowBattery ? "yes" : "no"));
    it.push_back(String("Animations: ") + (uiAnimations ? "on" : "off"));
    it.push_back("Save appearance");
    sel = uiMenu("UI Studio", it, sel);
    if (sel < 0) { uiTuneSave(); return; }
    switch (sel) {
      case 0: uiHomeStyle = (uiHomeStyle + 1) % 3; break;
      case 1: uiWallpaper = (uiWallpaper + 1) % 4; break;
      case 2: uiHomeCols = uiHomeCols == 3 ? 2 : 3; break;
      case 3: uiHomeScale = uiHomeScale >= 100 ? 80 : uiHomeScale + 5; break;
      case 4: uiHomeGap = uiHomeGap >= 8 ? 2 : uiHomeGap + 1; break;
      case 5: uiRadius = uiRadius >= 8 ? 2 : uiRadius + 1; break;
      case 6: uiMenuRow = uiMenuRow >= 16 ? 10 : uiMenuRow + 1; break;
      case 7: uiShowClock = !uiShowClock; break;
      case 8: uiShowBattery = !uiShowBattery; break;
      case 9: uiAnimations = !uiAnimations; break;
      case 10: uiTuneSave(); toast("Appearance saved"); break;
    }
  }
}

static void appSettings() {
  static const uint8_t cpuV[3] = { 80, 160, 240 };
  static const uint8_t spiV[4] = { 20, 27, 40, 60 };
  static const uint8_t dimV[5] = { 0, 15, 30, 60, 120 };
  static const char *ledM[3] = { "off", "heartbeat", "on input" };
  static const char *ledP[4] = { "RGB 48", "GPIO39", "GPIO40", "all" };
  int sel = 0;
  while (true) {
    char b[14][32];
    snprintf(b[0], 32, "Brightness: %d%%", cfg.bright * 100 / 255);
    snprintf(b[1], 32, "Accent: %s", ACC_NAMES[cfg.accent % 6]);
    snprintf(b[2], 32, "CPU: %d MHz", cfg.cpu);
    snprintf(b[3], 32, "SPI: %d MHz (reboot)", cfg.spi);
    snprintf(b[4], 32, "LED: %s", ledM[cfg.ledMode % 3]);
    snprintf(b[5], 32, "LED pin: %s", ledP[cfg.ledPin % 4]);
    snprintf(b[6], 32, "LED invert: %s", cfg.ledInv ? "on" : "off");
    if (cfg.dim) snprintf(b[7], 32, "Dim after: %ds", cfg.dim); else snprintf(b[7], 32, "Dim after: never");
    snprintf(b[8], 32, "Timezone: UTC%+d", cfg.tz);
    snprintf(b[9], 32, "Joy invert: X%d Y%d", cfg.jx, cfg.jy);
    std::vector<String> it;
    for (int i = 0; i < 10; i++) it.push_back(b[i]);
    it.push_back("Set clock");
    it.push_back(String("Color invert: ") + (cfg.invert ? "on" : "off"));
    it.push_back(String("RGB order: ") + (cfg.rgb ? "BGR" : "RGB"));
    it.push_back("Joystick recalibrate");
    it.push_back(String("Theme: ") + THEME_NAMES[cfg.theme % 7]);
    it.push_back(String("Boot: ") + (cfg.boot ? "Linux log" : "Nova logo"));
    it.push_back(String("PIN lock: ") + (cfg.lockOn ? "on" : "off"));
    it.push_back(String("Auto WiFi+NTP: ") + (cfg.autoWifi ? "on" : "off"));
    it.push_back("Reset settings");
    it.push_back(String("Home orientation: ") + (uiPortrait ? "Portrait" : "Landscape"));
    sel = uiMenu("Settings", it, sel);
    if (sel < 0) { cfgSave(); return; }
    switch (sel) {
      case 0: cfg.bright = cfg.bright >= 240 ? 40 : cfg.bright + 40; if (cfg.bright > 255) cfg.bright = 255; lcd.setBrightness(cfg.bright); break;
      case 1: cfg.accent = (cfg.accent + 1) % 6; applyAccent(); break;
      case 2: { int i = 0; for (int k = 0; k < 3; k++) if (cpuV[k] == cfg.cpu) i = k; cfg.cpu = cpuV[(i + 1) % 3]; setCpuFrequencyMhz(cfg.cpu); break; }
      case 3: { int i = 0; for (int k = 0; k < 4; k++) if (spiV[k] == cfg.spi) i = k; cfg.spi = spiV[(i + 1) % 4]; break; }
      case 4: cfg.ledMode = (cfg.ledMode + 1) % 3; break;
      case 5: ledSet(0); cfg.ledPin = (cfg.ledPin + 1) % 4; ledApply(); break;
      case 6: cfg.ledInv = !cfg.ledInv; break;
      case 7: { int i = 0; for (int k = 0; k < 5; k++) if (dimV[k] == cfg.dim) i = k; cfg.dim = dimV[(i + 1) % 5]; break; }
      case 8: cfg.tz = cfg.tz >= 14 ? -12 : cfg.tz + 1; break;
      case 9: { int m = (cfg.jx ? 1 : 0) | (cfg.jy ? 2 : 0); m = (m + 1) & 3; cfg.jx = m & 1; cfg.jy = (m >> 1) & 1; break; }
      case 10: clockSetDialog(); break;
      case 11: cfg.invert = !cfg.invert; lcd.refreshColor(cfg.invert, cfg.rgb); break;
      case 12: cfg.rgb = !cfg.rgb; lcd.refreshColor(cfg.invert, cfg.rgb); break;
      case 13: joyCalib(); toast("Calibrated"); break;
      case 14: cfg.theme = (cfg.theme + 1) % 7; applyAccent(); break;
      case 15: cfg.boot = !cfg.boot; if (cfg.boot) bootLinux(); break;  // preview
      case 16: lockMenu(); break;
      case 17: cfg.autoWifi = !cfg.autoWifi; if (cfg.autoWifi && !prefs.getString("ssid", "").length()) toast("Save a network in WiFi"); break;
      case 18: if (pinCheck("PIN to reset") && confirm("Reset settings?")) { cfg = Cfg(); cfgSave(); applyAccent(); lcd.setBrightness(cfg.bright); setCpuFrequencyMhz(cfg.cpu); ledApply(); toast("Reset, reboot to apply SPI"); } break;
      case 19: uiPortrait = !uiPortrait; uiTuneSave(); toast(uiPortrait ? "Portrait on Home" : "Landscape on Home"); break;
    }
    cfgSave();
  }
}

// ---------------------------------------------------------------- app tables
static const App TOOLS[] = {
  { "Clock", appClock }, { "Stopwatch", appStopwatch }, { "Timer", appTimer }, { "Calculator", appCalc },
  { "DevCalc", appProgCalc }, { "Notes", appNotes }, { "Editor", appTextEdit }, { "Converter", appConverter },
  { "Counter", appCounter }, { "Random", appRandom }, { "Password gen", appPassGen }, { "Morse (LED)", appMorse },
  { "Flashlight", appTorch }, { "Color picker", appColor }, { "Pixel art", appPixelArt }, { "Graphs", appGraphs },
  { "Monitor", appMonitor }, { "Shell", appShell }, { "Logs", appLogs }, { "Base64", appBase64 },
  { "Find files", appFileSearch }, { "Reaction test", appReaction }, { "Hex view", appHexView }, { "Pomodoro", appPomodoro },
  { "Motion Lab", appMotionLab }, { "Motion 3D", appMotion3D }, { "Vibration", appVibration },
  { "Gestures", appGestures }, { "Motion Logger", appMotionLogger },
  { "Electronic Level", appMotionLevel }, { "G-Meter", appGMeter }, { "UI Studio", appUiStudio }
};
static const App GAMES[] = {
  { "Snake", appSnake }, { "Tetris", appTetris }, { "2048", appG2048 }, { "Breakout", appBreakout },
  { "Pong", appPong }, { "Flappy", appFlappy }, { "Lights Out", appLightsOut }, { "Simon", appSimon },
  { "Mines", appMines }, { "Sokoban", appSokoban }, { "Asteroids", appAsteroids }, { "Invaders", appInvaders },
  { "Frogger", appFrogger }, { "Dino", appDino }, { "Memory", appMemory }, { "Connect 4", appConnect4 },
  { "Maze", appMaze }, { "Tron", appTron }, { "Whack", appWhack }, { "Racer", appRacer },
  { "Stack", appStack }, { "CHIP-8", appChip8 }, { "Motion Maze", appMotionMaze },
  { "3D Dungeon", appDungeon3D }, { "Star Pilot 3D", appStarPilot3D },
  { "Neon Runner", appNeonRunner }, { "Gravity Lab", appGravityLab }
};
static const App DEMOS[] = {
  { "3D cube", demoCube }, { "Plasma", demoPlasma }, { "Matrix", demoMatrix }, { "Life", demoLife },
  { "Starfield", demoStars }, { "Fireworks", demoFireworks }, { "Tunnel", demoTunnel }, { "Fire", demoFire },
  { "Lava", demoLava }, { "Radar", demoRadar }, { "Spiro", demoSpiro }, { "Julia", demoFractal },
  { "Scroller", demoScroll }
};
static const App NET[] = {
  { "WiFi", appWifi }, { "Channels", appWifiScan }, { "NTP sync", appNtp }, { "TCP ping", appTcpPing }, { "Web files", appWebServer }
};
static const App FILES_[] = { { "Browser", appFiles }, { "USB drive", appUsbDrive } };
static const App SYS[] = {
  { "System info", appSysInfo }, { "Benchmark", appBench }, { "Display test", appDisplayTest },
  { "Screenshot", doShot }, { "Mirror to PC", doMirror }, { "Remount SD", doRemount }, { "Lock now", doLock }, { "Reboot", doReboot }
};
static const App SET_[] = { { "Settings", appSettings } };

#define N(a) (int)(sizeof(a) / sizeof((a)[0]))
static const Cat CATS[] = {
  { "Tools", TOOLS, N(TOOLS) }, { "Games", GAMES, N(GAMES) }, { "Demos", DEMOS, N(DEMOS) }, { "Network", NET, N(NET) },
  { "Files", FILES_, N(FILES_) }, { "System", SYS, N(SYS) }, { "Settings", SET_, N(SET_) }
};
static const int NCAT = N(CATS);

// ---------------------------------------------------------------- home
static void drawHome(int sel) {
  uiPaintWallpaper();
  sprite.fillRect(0, 0, SW, 14, C_PANEL);
  txt("DEEPNOVA", 4, 3, C_ACC);
  // Quantize the pulse to 6.25 Hz so it does not force a full TFT refresh on every loop pass.
  float pulse = uiAnimations ? (0.78f + 0.22f * sinf((float)(millis() / 160) * 0.52f)) : 1.0f;
  uint16_t focusColor = lgfx::color565((uint8_t)(accRGB[0] * pulse), (uint8_t)(accRGB[1] * pulse), (uint8_t)(accRGB[2] * pulse));
  struct tm tm;
  if (uiShowClock && localTm(tm)) tf(SW / 2, 3, C_TXT, 1, lgfx::top_center, "%02d:%02d", tm.tm_hour, tm.tm_min);
  int bp = battPct();
  if (uiShowBattery && bp >= 0) tf(SW - 3, 3, bp < 20 ? C_BAD : C_DIM, 1, lgfx::top_right, "%d%%", bp);
  if (wifiUp()) txt("W", SW - (uiShowBattery && bp >= 0 ? 34 : 10), 3, C_OK);
  const int cols = uiHomeCols == 2 ? 2 : 3;
  const int rows = (NCAT + cols - 1) / cols;
  const int gx = uiHomeGap, gy = uiHomeGap;
  const int tw = (SW - 12 - (cols - 1) * gx) / cols;
  const int th = min(28, (SH - 24 - (rows - 1) * gy) / rows) * uiHomeScale / 100;
  const int homeW = cols * tw + (cols - 1) * gx;
  const int homeX = (SW - homeW) / 2;
  for (int i = 0; i < NCAT; i++) {
    int x = homeX + (i % cols) * (tw + gx), y = 18 + (i / cols) * (th + gy);
    bool active = i == sel;
    uint16_t fill = (uiHomeStyle == 1) ? C_BG : C_PANEL;
    if (uiHomeStyle == 0) {
      sprite.fillRoundRect(x, y, tw, th, uiRadius, active ? focusColor : fill);
      if (!active) sprite.drawRoundRect(x, y, tw, th, uiRadius, C_DIM);
      txt(CATS[i].name, x + tw / 2, y + th / 2, active ? C_BG : C_TXT, 1, lgfx::middle_center);
    } else if (uiHomeStyle == 1) {
      sprite.drawRoundRect(x, y, tw, th, uiRadius, active ? focusColor : C_DIM);
      if (active) sprite.fillRect(x + 2, y + th - 3, tw - 4, 2, focusColor);
      txt(CATS[i].name, x + tw / 2, y + th / 2, active ? C_ACC : C_TXT, 1, lgfx::middle_center);
    } else {
      sprite.fillRoundRect(x, y, tw, th, uiRadius, fill);
      sprite.drawRoundRect(x, y, tw, th, uiRadius, active ? focusColor : C_ACC2);
      sprite.fillRect(x + 3, y + 3, 3, th - 6, active ? focusColor : C_ACC2);
      txt(CATS[i].name, x + tw / 2 + 2, y + th / 2, active ? C_ACC : C_TXT, 1, lgfx::middle_center);
    }
  }
  tf(SW / 2, SH - 2, C_DIM, 1, lgfx::bottom_center, "STICK MOVE  A:OPEN  B:BACK");
}

// Native portrait home: legacy apps still run in their original 160x128 landscape layout.
static void drawHomePortrait(int sel) {
  lcd.fillScreen(C_BG);
  if (uiWallpaper == 1) {
    for (int x = 0; x < 128; x += 10) lcd.drawFastVLine(x, 19, 141, C_PANEL);
    for (int y = 20; y < 160; y += 10) lcd.drawFastHLine(0, y, 128, C_PANEL);
  } else if (uiWallpaper == 2) {
    for (int y = 22; y < 160; y += 4) lcd.drawFastHLine(0, y, 128, C_PANEL);
  } else if (uiWallpaper == 3) {
    for (int i = 0; i < 20; ++i) lcd.drawPixel((i * 43 + 11) % 128, 20 + (i * 31 + 9) % 140, i % 4 ? C_PANEL : C_DIM);
  }
  lcd.fillRect(0, 0, 128, 19, C_PANEL);
  lcd.setTextColor(C_ACC, C_PANEL); lcd.setTextSize(1); lcd.setTextDatum(lgfx::top_left); lcd.drawString("DEEPNOVA", 4, 5);
  struct tm ptm;
  if (uiShowClock && localTm(ptm)) {
    char tb[8]; snprintf(tb, sizeof(tb), "%02d:%02d", ptm.tm_hour, ptm.tm_min);
    lcd.setTextColor(C_TXT, C_PANEL); lcd.setTextDatum(lgfx::top_center); lcd.drawString(tb, 64, 5);
  }
  int pb = battPct();
  if (uiShowBattery && pb >= 0) {
    char bb[8]; snprintf(bb, sizeof(bb), "%d%%", pb);
    lcd.setTextColor(pb < 20 ? C_BAD : C_DIM, C_PANEL); lcd.setTextDatum(lgfx::top_right); lcd.drawString(bb, 123, 5);
  } else {
    lcd.setTextColor(C_DIM, C_PANEL); lcd.setTextDatum(lgfx::top_right); lcd.drawString(NOVA_VER, 123, 5);
  }
  int gap = uiHomeGap, w = (124 - gap) / 2, h = (uiHomeScale * 30 / 100);
  h = constrain(h, 24, 30);
  for (int i = 0; i < NCAT; ++i) {
    int col = i & 1, row = i / 2;
    int x = 4 + col * (w + gap), y = 24 + row * (h + gap);
    bool active = i == sel;
    uint16_t fill = (uiHomeStyle == 1) ? C_BG : (active && uiHomeStyle == 0 ? C_ACC : C_PANEL);
    uint16_t edge = active ? C_ACC : (uiHomeStyle == 2 ? C_ACC2 : C_DIM);
    lcd.fillRoundRect(x, y, w, h, uiRadius, fill);
    lcd.drawRoundRect(x, y, w, h, uiRadius, edge);
    if (uiHomeStyle == 2) lcd.fillRect(x + 3, y + 3, 3, h - 6, active ? C_ACC : C_ACC2);
    lcd.setTextColor(active ? (uiHomeStyle == 0 ? C_BG : C_ACC) : C_TXT, fill);
    lcd.setTextDatum(lgfx::middle_center); lcd.setTextSize(1);
    lcd.drawString(CATS[i].name, x + w / 2, y + h / 2);
  }
  lcd.setTextColor(C_DIM, C_BG); lcd.setTextDatum(lgfx::bottom_center);
  lcd.drawString("STICK MOVE  A OPEN  B BACK", 64, 158);
}

// ---------------------------------------------------------------- setup / loop
static void bootScreen() {
  for (int i = 0; i <= 20; i++) {
    cls();
    txt("NOVA", SW / 2, 40, C_ACC, 3, lgfx::middle_center);
    txt("OS " NOVA_VER, SW / 2, 62, C_TXT, 1, lgfx::middle_center);
    sprite.drawRect(30, 84, 100, 6, C_DIM);
    sprite.fillRect(31, 85, i * 98 / 20, 4, C_ACC);
    tf(SW / 2, 100, C_DIM, 1, lgfx::top_center, "%u MHz  SPI %d MHz", (unsigned)getCpuFrequencyMhz(), cfg.spi);
    nvPresent();
    ledSet(i * 12);
    delay(25);
  }
  ledSet(0);
}

void setup() {
  cfgLoad();
  uiTuneLoad();
  setCpuFrequencyMhz(cfg.cpu);
  Serial.begin(115200);
  applyAccent();
  bA.begin(P_BTN_A); bB.begin(P_BTN_B); bX.begin(P_BTN_X); bY.begin(P_BTN_Y); bC.begin(P_JOY_BTN);
  analogReadResolution(12);
  joyCalib();
  SPI.begin(P_SCLK, P_MISO, P_MOSI, P_SD_CS);
  lcd.tune(cfg.spi * 1000000UL, cfg.offx, cfg.offy, cfg.invert, cfg.rgb);
  lcd.init();
  // Boot and lock screens retain the original landscape canvas.
  lcd.setRotation(1);
  uiAppliedPortrait = false;
  lcd.setBrightness(cfg.bright);
  sprite.setColorDepth(16);
  sprite.createSprite(SW, SH);
  sprite.setTextWrap(false);
  sdMount();
  mirrorInit();
  oledInit();
  ledApply();
  if (cfg.autoWifi) {  // non-blocking: the connection and SNTP finish while the boot screen runs
    String ss = prefs.getString("ssid", "");
    if (ss.length()) {
      WiFi.mode(WIFI_STA);
      WiFi.begin(ss.c_str(), prefs.getString("pass", "").c_str());
      configTime(0, 0, "pool.ntp.org", "time.google.com");
    }
  }
  if (cfg.boot) bootLinux(); else bootScreen();
  ledSet(0);
  lastAct = millis();
  if (cfg.lockOn) lockScreen();
  if (uiApplyOrientation()) pushHashOk = false;
}

void loop() {
  static int sel = 0;
  if (dnStreamActive) { dnStreamPoll(); delay(1); return; }
  nvFrame();
  if (uiApplyOrientation()) pushHashOk = false;
  if (uiPortrait) {
    if (in.left && (sel & 1)) sel--;
    if (in.right && !(sel & 1) && sel + 1 < NCAT) sel++;
    if (in.up) sel = max(0, sel - 2);
    if (in.down) sel = min(NCAT - 1, sel + 2);
    if (in.ok) {
      lcd.setRotation(1); uiAppliedPortrait = false; pushHashOk = false;
      const Cat &c = CATS[sel];
      if (c.n == 1) runApp(c.apps[0]); else { curApp = c.name; appMenu(c); curApp = "Home"; }
      if (uiApplyOrientation()) pushHashOk = false; blockHeld();
    }
    drawHomePortrait(sel);
    delay(12);
  } else {
    if (in.left) sel = (sel + NCAT - 1) % NCAT;
    if (in.right) sel = (sel + 1) % NCAT;
    const int homeCols = uiHomeCols == 2 ? 2 : 3;
    if (in.up) sel = sel >= homeCols ? sel - homeCols : sel;
    if (in.down) sel = sel + homeCols < NCAT ? sel + homeCols : sel;
    if (in.ok) {
      const Cat &c = CATS[sel];
      if (c.n == 1) runApp(c.apps[0]); else { curApp = c.name; appMenu(c); curApp = "Home"; }
      blockHeld();
    }
    drawHome(sel);
    nvPresent();
  }
}
