// DeepNovaOS 1.2 additions: PIN lock, Linux-style boot, TCP ping, hex viewer, pomodoro, Racer, Stack.
// Included from NovaOS.ino after nv_xdemos.h.
#pragma once

// ---------------------------------------------------------------- PIN lock
// The PIN is stored only as a salted hash (salt = chip MAC). It stops casual use of the device; it is not
// protection against someone who reflashes the board or reads the flash.
static uint32_t pinHashOf(const uint8_t d[4]) {
  uint64_t mac = ESP.getEfuseMac();
  const uint8_t *m = (const uint8_t *)&mac;
  uint32_t h = 2166136261u;
  for (int i = 0; i < 6; i++) h = (h ^ m[i]) * 16777619u;
  for (int i = 0; i < 4; i++) h = (h ^ (uint32_t)('0' + d[i])) * 16777619u;
  return h ? h : 1;
}

// left/right: digit, up/down: value, ok: next digit / confirm on the last one, hold: cancel (if allowed).
static bool pinEntry(const char *title, uint8_t d[4], bool cancelable) {
  int pos = 0;
  memset(d, 0, 4);
  blockHeld();
  for (;;) {
    nvFrame();
    if (in.back && cancelable) return false;
    if (in.left) pos = (pos + 3) % 4;
    if (in.right) pos = (pos + 1) % 4;
    if (in.up) d[pos] = (d[pos] + 1) % 10;
    if (in.down) d[pos] = (d[pos] + 9) % 10;
    if (in.ok) { if (pos < 3) pos++; else return true; }
    cls(); uiBar(title);
    for (int i = 0; i < 4; i++) {
      int x = 22 + i * 30;
      bool s = i == pos;
      sprite.fillRoundRect(x, 44, 26, 34, 4, s ? C_ACC : C_PANEL);
      tf(x + 13, 61, s ? C_BG : C_DIM, 2, lgfx::middle_center, "%c", s ? (char)('0' + d[i]) : (i < pos ? '*' : '-'));
    }
    uiHint(cancelable ? "up/dn digit  hold cancel" : "up/down digit  ok next");
    nvPresent();
  }
}

static void lockScreen() {
  uint8_t d[4];
  for (;;) {
    int fails = prefs.getInt("pinfail", 0);
    if (fails >= 3) {  // growing delay: 5 s, 10 s ... up to 60 s; the counter survives a power cycle
      uint32_t end = millis() + (uint32_t)min(60, (fails - 2) * 5) * 1000UL;
      while ((int32_t)(end - millis()) > 0) {
        nvFrame();
        cls(); uiBar("Locked");
        tf(SW / 2, 56, C_BAD, 1, lgfx::middle_center, "Wait %us", (unsigned)((end - millis()) / 1000 + 1));
        nvPresent();
      }
    }
    pinEntry("Locked", d, false);
    prefs.putInt("pinfail", fails + 1);  // count first, so cutting the power cannot skip the penalty
    if (pinHashOf(d) == cfg.pinHash) { prefs.putInt("pinfail", 0); blockHeld(); return; }
    toast("Wrong PIN", 700);
  }
}

// True when the lock is off or the user typed the right PIN.
static bool pinCheck(const char *title) {
  if (!cfg.lockOn) return true;
  uint8_t d[4];
  if (!pinEntry(title, d, true)) return false;
  if (pinHashOf(d) == cfg.pinHash) return true;
  toast("Wrong PIN");
  return false;
}

static void lockMenu() {
  if (cfg.lockOn) {
    if (!pinCheck("Current PIN")) return;
    std::vector<String> it = { "Turn off", "Change PIN" };
    int s = uiMenu("Lock", it);
    if (s < 0) return;
    if (s == 0) { cfg.lockOn = 0; cfg.pinHash = 0; toast("Lock off"); return; }
  }
  uint8_t a[4], b[4];
  if (!pinEntry("New PIN", a, true)) return;
  if (!pinEntry("Repeat PIN", b, true)) return;
  if (memcmp(a, b, 4)) { toast("PINs differ"); return; }
  cfg.pinHash = pinHashOf(a); cfg.lockOn = 1;
  prefs.putInt("pinfail", 0);
  toast("Lock on");
}
static void doLock() { if (cfg.lockOn) lockScreen(); else toast("Lock is off (Settings)"); }

// ---------------------------------------------------------------- Linux-style boot log (cfg.boot = 1)
static char blBuf[13][40];
static int blN = 0;
static void blDraw(bool cursor) {
  sprite.fillScreen(0);
  for (int i = 0; i < blN; i++) {
    const char *l = blBuf[i];
    txt(l, 2, 2 + i * 9, lgfx::color565(200, 200, 200));
    if (!strncmp(l, "[  OK  ]", 8)) txt("OK", 2 + 18, 2 + i * 9, lgfx::color565(60, 255, 120));
    else if (!strncmp(l, "[FAIL]", 6)) txt("FAIL", 2 + 6, 2 + i * 9, lgfx::color565(255, 60, 60));
    else if (!strncmp(l, "[ SKIP ]", 8)) txt("SKIP", 2 + 18, 2 + i * 9, lgfx::color565(255, 190, 0));
  }
  if (cursor && blN > 0) sprite.fillRect(2 + strlen(blBuf[blN - 1]) * 6, 2 + (blN - 1) * 9, 5, 8, lgfx::color565(200, 200, 200));
  nvPresent();
}
static void blLine(uint16_t ms, const char *f, ...) {
  char b[48]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
  if (blN == 13) { memmove(blBuf[0], blBuf[1], 12 * 40); blN = 12; }
  strlcpy(blBuf[blN++], b, 40);  // 26 characters fit on the 160 px wide screen
  blDraw(false);
  delay(ms);
}
static void bootLinux() {
  blN = 0;
  blLine(60, "NovaOS %s %s", NOVA_VER, ESP.getChipModel());
  blLine(60, "[%5.2f] cpu %uMHz x%u", millis() / 1000.0f, (unsigned)getCpuFrequencyMhz(), (unsigned)ESP.getChipCores());
  blLine(60, "[%5.2f] flash %uMB", millis() / 1000.0f, (unsigned)(ESP.getFlashChipSize() >> 20));
  blLine(60, "[%5.2f] psram %uK", millis() / 1000.0f, (unsigned)(ESP.getPsramSize() >> 10));
  blLine(80, "[%5.2f] heap %uK free", millis() / 1000.0f, (unsigned)(ESP.getFreeHeap() >> 10));
  blLine(90, "[  OK  ] Display ST7735");
  blLine(90, "[  OK  ] Input joystick");
  if (sdCard) blLine(110, "[  OK  ] Mount SD %.1fG", nvTotal() / 1e9);
  else if (sdReady) blLine(110, "[ SKIP ] No SD, using flash");
  else blLine(110, "[FAIL] No storage");
  blLine(90, "[  OK  ] Theme %s", THEME_NAMES[cfg.theme % 7]);
  if (cfg.autoWifi) blLine(90, "[  OK  ] WiFi autoconnect");
  else blLine(90, "[ SKIP ] WiFi autoconnect");
  blLine(90, cfg.lockOn ? "[  OK  ] PIN lock armed" : "[ SKIP ] PIN lock");
  blLine(120, "[  OK  ] Reached target UI");
  blLine(0, "nova login: ");
  const char *u = "root";
  for (int i = 0; u[i]; i++) {
    size_t n = strlen(blBuf[blN - 1]);
    if (n < 38) { blBuf[blN - 1][n] = u[i]; blBuf[blN - 1][n + 1] = 0; }
    blDraw(true); delay(90);
  }
  for (int i = 0; i < 4; i++) { blDraw(i & 1); delay(110); }
}

// ---------------------------------------------------------------- TCP ping
// Time to open a TCP connection (no raw ICMP on the Arduino stack). Default 1.1.1.1:443.
void appTcpPing() {
  if (!wifiUp()) { toast("No WiFi"); return; }
  String host = prefs.getString("tping", "1.1.1.1:443");
  if (!keyboard("host[:port]", host, 40)) return;
  host.trim();
  if (!host.length()) return;
  prefs.putString("tping", host);
  String h = host; int port = 443;
  int c = host.lastIndexOf(':');
  if (c > 0) { port = host.substring(c + 1).toInt(); h = host.substring(0, c); }
  if (port <= 0 || port > 65535) port = 443;
  const int HN = 40;
  static int16_t hist[HN];
  int cnt = 0, okc = 0, mn = 9999, mx = 0; uint32_t sum = 0;
  uint32_t t = millis() - 1000;
  blockHeld();
  while (nvFrame()) {
    if (in.ok) { cnt = okc = mx = 0; mn = 9999; sum = 0; }
    if (millis() - t >= 1000) {
      t = millis();
      WiFiClient cl;
      uint32_t s = millis();
      bool r = cl.connect(h.c_str(), (uint16_t)port, 1500);
      int ms = (int)(millis() - s);
      cl.stop();
      hist[cnt % HN] = r ? (int16_t)min(ms, 1500) : -1;
      cnt++;
      if (r) { okc++; sum += ms; mn = min(mn, ms); mx = max(mx, ms); }
    }
    cls(); uiBar("TCP ping");
    tf(4, 16, C_ACC, 1, lgfx::top_left, "%.22s:%d", h.c_str(), port);
    if (okc) tf(4, 28, C_TXT, 1, lgfx::top_left, "min %d avg %u max %d ms", mn, (unsigned)(sum / okc), mx);
    else txt(cnt ? "no answer" : "...", 4, 28, C_WARN);
    tf(4, 40, cnt && okc < cnt ? C_WARN : C_DIM, 1, lgfx::top_left, "sent %d  lost %d%%", cnt, cnt ? (cnt - okc) * 100 / cnt : 0);
    int n = min(cnt, HN), scale = max(100, mx);
    for (int i = 0; i < n; i++) {
      int v = hist[(cnt - n + i) % HN];
      int x = 4 + i * 3;
      if (v < 0) sprite.fillRect(x, 108, 2, 3, C_BAD);
      else sprite.fillRect(x, 108 - max(1, v * 52 / scale), 2, max(1, v * 52 / scale), C_OK);
    }
    uiHint("ok reset  hold exit");
    nvPresent();
  }
}

// ---------------------------------------------------------------- hex viewer
void appHexView() {
  if (!needSD()) return;
  String p = "/";
  if (!keyboard("File path", p, 60)) return;
  if (!nvSafePath(p)) { toast("Bad path"); return; }
  File f = VFS().open(p);
  if (!f || f.isDirectory()) { if (f) f.close(); toast("Not a file"); return; }
  const uint32_t size = f.size();
  static uint8_t buf[256];
  uint32_t off = 0; int n = 0; bool ascii = false, dirty = true;
  const int ROWS = 9;
  blockHeld();
  while (nvFrame()) {
    const int bpr = ascii ? 26 : 6, page = bpr * ROWS;
    uint32_t maxOff = size > (uint32_t)page ? size - page : 0;
    if (in.up && off >= (uint32_t)bpr) { off -= bpr; dirty = true; }
    if (in.down && off < maxOff) { off = min(maxOff, off + bpr); dirty = true; }
    if (in.left) { off = off > (uint32_t)page ? off - page : 0; dirty = true; }
    if (in.right) { off = min(maxOff, off + page); dirty = true; }
    if (in.ok) { ascii = !ascii; off -= off % (ascii ? 26 : 6); dirty = true; continue; }
    if (dirty) {
      f.seek(off);
      n = f.read(buf, min((uint32_t)sizeof buf, (uint32_t)page));
      if (n < 0) n = 0;
      dirty = false;
    }
    cls(); uiBar(ascii ? "Text" : "Hex");
    for (int r = 0; r < ROWS; r++) {
      int y = 15 + r * 12;
      if (r * bpr >= n) break;
      int len = min(bpr, n - r * bpr);
      if (ascii) {
        char l[27];
        for (int i = 0; i < len; i++) { uint8_t b = buf[r * bpr + i]; l[i] = (b >= 32 && b < 127) ? (char)b : '.'; }
        l[len] = 0;
        txt(l, 2, y, C_TXT);
      } else {
        char l[28]; int k = snprintf(l, sizeof l, "%05X ", (unsigned)(off + r * bpr));
        for (int i = 0; i < len && k < 26; i++) k += snprintf(l + k, sizeof l - k, "%02X ", buf[r * bpr + i]);
        txt(l, 2, y, C_TXT);
      }
    }
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%u%%", size ? (unsigned)((uint64_t)(off + n) * 100 / size) : 100u);
    uiHint("ok hex/text  <> page");
    nvPresent();
  }
  f.close();
}

// ---------------------------------------------------------------- pomodoro
void appPomodoro() {
  static const uint16_t LEN[3] = { 25 * 60, 5 * 60, 15 * 60 };  // work, short break, long break (seconds)
  static const char *NAME[3] = { "FOCUS", "BREAK", "LONG BREAK" };
  int ph = 0, done = 0;
  bool run = false;
  uint32_t left = LEN[0] * 1000UL, last = millis();
  blockHeld();
  while (nvFrame()) {
    uint32_t now = millis();
    uint32_t dt = now - last; last = now;
    if (run) {
      if (dt >= left) {
        left = 0;
      } else left -= dt;
    }
    if (run && left == 0) {
      if (ph == 0) { done++; ph = (done % 4 == 0) ? 2 : 1; } else ph = 0;
      left = LEN[ph] * 1000UL; run = false;
      for (int i = 0; i < 3; i++) { ledManual = true; ledManualVal = 255; delay(120); ledManual = false; delay(120); }
      toast(ph == 0 ? "Back to work" : "Take a break", 900);
      last = millis();
    }
    if (in.ok) run = !run;
    if (in.right || in.left) { ph = (ph + (in.right ? 1 : 2)) % 3; left = LEN[ph] * 1000UL; run = false; }
    uint32_t s = (left + 999) / 1000;
    cls(); uiBar("Pomodoro");
    uint16_t col = ph == 0 ? C_ACC : C_OK;
    txt(NAME[ph], SW / 2, 22, col, 1, lgfx::top_center);
    tf(SW / 2, 56, C_TXT, 3, lgfx::middle_center, "%02u:%02u", (unsigned)(s / 60), (unsigned)(s % 60));
    sprite.drawRect(20, 82, 120, 8, C_DIM);
    sprite.fillRect(21, 83, (int)((uint64_t)(LEN[ph] * 1000UL - left) * 118 / (LEN[ph] * 1000UL)), 6, col);
    for (int i = 0; i < 4; i++) sprite.fillCircle(56 + i * 16, 102, 4, i < done % 4 || (done && done % 4 == 0 && ph == 2) ? C_ACC : C_PANEL);
    tf(SW / 2, 112, C_DIM, 1, lgfx::top_center, "%s  <> phase", run ? "ok pause" : "ok start");
    nvPresent();
  }
}

// ---------------------------------------------------------------- Racer: dodge the cars
static int playRacer() {
  const int RX = 30, LW = 33, NL = 3, PY = 104, CH = 22, CW = 21, GAP = 58;
  float oy[3] = { -30, -90, -150 }; int ol[3];
  for (int i = 0; i < 3; i++) ol[i] = esp_random() % NL;
  int lane = 1, score = 0; float spd = 2.0f, scroll = 0;
  uint32_t t = millis(); blockHeld();
  while (nvFrame()) {
    if (in.left && lane > 0) lane--;
    if (in.right && lane < NL - 1) lane++;
    if (tick(t, 16)) {
      spd = min(6.0f, spd + 0.0007f);
      scroll += spd; if (scroll >= 16) scroll -= 16;
      for (int i = 0; i < 3; i++) {
        oy[i] += spd;
        if (oy[i] > SH) {
          // new car spawns above the highest one with a fixed gap, so three lanes can never be blocked at once
          float top = oy[0]; for (int j = 1; j < 3; j++) top = min(top, oy[j]);
          oy[i] = top - GAP - (int)(esp_random() % 40);
          ol[i] = esp_random() % NL; score++;
        }
        if (ol[i] == lane && oy[i] + CH > PY + 3 && oy[i] < PY + CH - 3) return score;
      }
    }
    cls(); uiBar("Racer");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    sprite.fillRect(RX - 2, 13, 3 * LW + 4, SH - 13, C_PANEL);
    sprite.fillRect(RX - 3, 13, 2, SH - 13, C_DIM); sprite.fillRect(RX + 3 * LW + 1, 13, 2, SH - 13, C_DIM);
    for (int l = 1; l < NL; l++) for (int y = -16 + (int)scroll; y < SH; y += 16) if (y > 12) sprite.fillRect(RX + l * LW - 1, y, 2, 8, C_DIM);
    for (int i = 0; i < 3; i++) {
      int x = RX + ol[i] * LW + (LW - CW) / 2, y = (int)oy[i];
      if (y > 12) { sprite.fillRoundRect(x, y, CW, CH, 4, C_BAD); sprite.fillRect(x + 3, y + 4, CW - 6, 5, C_BG); }
    }
    int px = RX + lane * LW + (LW - CW) / 2;
    sprite.fillRoundRect(px, PY, CW, CH, 4, C_OK); sprite.fillRect(px + 3, PY + 11, CW - 6, 5, C_BG);
    nvPresent();
  }
  return -1;
}
void appRacer() { runGame("Racer", playRacer); }

// ---------------------------------------------------------------- Stack: drop blocks, keep the overlap
static int playStack() {
  static int px[256], pw[256];
  int n = 1; px[0] = SW / 2 - 30; pw[0] = 60;
  int w = 60, dir = 1; float x = 0, v = 1.6f;
  static const uint16_t pal[6] = { 0xF81F, 0x07FF, 0x07E0, 0xFFE0, 0xFD20, 0xF800 };
  uint32_t t = millis(); blockHeld();
  while (nvFrame()) {
    if (tick(t, 16)) {
      x += v * dir;
      if (x < 0) { x = 0; dir = 1; }
      if (x + w > SW) { x = SW - w; dir = -1; }
    }
    if (in.ok) {
      int l = max((int)x, px[n - 1]), r = min((int)x + w, px[n - 1] + pw[n - 1]);
      if (r - l <= 0) return n - 1;
      if (abs((int)x - px[n - 1]) <= 2) { l = px[n - 1]; r = l + pw[n - 1]; }  // near-perfect drop keeps the width
      px[n] = l; pw[n] = r - l; w = r - l; n++;
      v = min(4.0f, 1.6f + n * 0.06f); ledPulse();
      if (n >= 255) return n - 1;
    }
    cls(); uiBar("Stack");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", n - 1);
    sprite.fillRect((int)x, 22, w, 7, C_ACC);
    for (int k = 0; k < n; k++) {
      int j = n - 1 - k, y = 31 + k * 7;
      if (y > SH) break;
      sprite.fillRect(px[j], y, pw[j], 6, pal[j % 6]);
    }
    nvPresent();
  }
  return -1;
}
void appStack() { runGame("Stack", playStack); }
