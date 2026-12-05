// NovaOS tools: clock, stopwatch, timer, calculator, notes, files, viewers, misc utilities.
#pragma once

String fmtSize(uint64_t b) {
  char s[16];
  if (b < 1024) snprintf(s, sizeof s, "%uB", (unsigned)b);
  else if (b < 1048576) snprintf(s, sizeof s, "%.1fK", b / 1024.0);
  else if (b < 1073741824ULL) snprintf(s, sizeof s, "%.1fM", b / 1048576.0);
  else snprintf(s, sizeof s, "%.2fG", b / 1073741824.0);
  return s;
}
bool hasExt(const String &p, const char *e) { String l = p; l.toLowerCase(); return l.endsWith(e); }

// ---------------------------------------------------------------- clock
void appClock() {
  while (nvFrame()) {
    cls(); uiBar("Clock");
    struct tm tm; bool ok = localTm(tm);
    uint32_t u = millis() / 1000;
    int h = ok ? tm.tm_hour : u / 3600 % 24, m = ok ? tm.tm_min : u / 60 % 60, s = ok ? tm.tm_sec : u % 60;
    const int cx = 48, cy = 72, R = 44;
    sprite.drawCircle(cx, cy, R, C_ACC);
    for (int i = 0; i < 12; i++) {
      float a = i * PI / 6; int r1 = R - (i % 3 ? 3 : 7);
      sprite.drawLine(cx + sinf(a) * r1, cy - cosf(a) * r1, cx + sinf(a) * (R - 1), cy - cosf(a) * (R - 1), C_DIM);
    }
    float ah = (h % 12 + m / 60.0f) * PI / 6, am = (m + s / 60.0f) * PI / 30, as = s * PI / 30;
    sprite.drawWideLine(cx, cy, cx + sinf(ah) * 24, cy - cosf(ah) * 24, 2, C_TXT);
    sprite.drawLine(cx, cy, cx + sinf(am) * 36, cy - cosf(am) * 36, C_TXT);
    sprite.drawLine(cx, cy, cx + sinf(as) * 40, cy - cosf(as) * 40, C_ACC);
    sprite.fillCircle(cx, cy, 2, C_ACC);
    tf(104, 40, C_TXT, 2, lgfx::top_center, "%02d:%02d", h, m);
    tf(104, 64, C_ACC2, 1, lgfx::top_center, ":%02d", s);
    if (ok) {
      static const char *mn[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
      static const char *dn[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
      tf(104, 80, C_DIM, 1, lgfx::top_center, "%s %d %s", dn[tm.tm_wday], tm.tm_mday, mn[tm.tm_mon]);
      tf(104, 92, C_DIM, 1, lgfx::top_center, "%d", tm.tm_year + 1900);
    } else {
      txt("not set", 104, 80, C_WARN, 1, lgfx::top_center);
      txt("Settings>Clock", 104, 92, C_DIM, 1, lgfx::top_center);
    }
    nvPresent();
  }
}

void clockSetDialog() {
  struct tm tm; bool ok = localTm(tm);
  int v[6] = { ok ? tm.tm_year + 1900 : 2026, ok ? tm.tm_mon + 1 : 1, ok ? tm.tm_mday : 1, ok ? tm.tm_hour : 12, ok ? tm.tm_min : 0, 0 };
  int lo[6] = { 2024, 1, 1, 0, 0, 0 }, hi[6] = { 2099, 12, 31, 23, 59, 59 };
  const char *nm[6] = { "Year", "Month", "Day", "Hour", "Min", "Sec" };
  int f = 0;
  blockHeld();
  while (nvFrame()) {
    if (in.left) f = (f + 5) % 6;
    if (in.right) f = (f + 1) % 6;
    if (in.up) v[f] = v[f] >= hi[f] ? lo[f] : v[f] + 1;
    if (in.down) v[f] = v[f] <= lo[f] ? hi[f] : v[f] - 1;
    if (in.ok) { setLocalTime(v[0], v[1], v[2], v[3], v[4], v[5]); toast("Time set"); return; }
    cls(); uiBar("Set clock");
    for (int i = 0; i < 6; i++) {
      int x = 8 + (i % 3) * 50, y = 30 + (i / 3) * 40;
      txt(nm[i], x, y, C_DIM);
      tf(x, y + 12, i == f ? C_ACC : C_TXT, 2, lgfx::top_left, i ? "%02d" : "%d", v[i]);
      if (i == f) sprite.drawFastHLine(x, y + 30, i ? 24 : 48, C_ACC);
    }
    uiHint("ok save  hold cancel");
    nvPresent();
  }
}

// ---------------------------------------------------------------- stopwatch / timer
void appStopwatch() {
  bool run = false; uint32_t acc = 0, st = 0; uint32_t laps[6] = {}; int nl = 0;
  while (nvFrame()) {
    if (in.ok) { if (run) acc += millis() - st; else st = millis(); run = !run; }
    uint32_t t = acc + (run ? millis() - st : 0);
    if (in.left && run && nl < 6) laps[nl++] = t;
    if (in.right) { run = false; acc = 0; nl = 0; }
    cls(); uiBar("Stopwatch");
    tf(SW / 2, 26, C_TXT, 2, lgfx::top_center, "%02u:%02u.%02u", (unsigned)(t / 60000), (unsigned)(t / 1000 % 60), (unsigned)(t / 10 % 100));
    for (int i = 0; i < nl; i++) tf(30, 54 + i * 10, C_DIM, 1, lgfx::top_left, "#%d  %02u:%02u.%02u", i + 1, (unsigned)(laps[i] / 60000), (unsigned)(laps[i] / 1000 % 60), (unsigned)(laps[i] / 10 % 100));
    uiHint("ok start  <lap  >reset");
    nvPresent();
  }
}

void appTimer() {
  int sec = 300; bool run = false; uint32_t end = 0; int left = 0;
  while (nvFrame()) {
    if (!run) {
      if (in.up) sec += sec >= 600 ? 60 : 10;
      if (in.down && sec > 10) sec -= sec > 600 ? 60 : 10;
      if (in.left) sec = 60;
      if (in.right) sec = 1500;
      if (in.ok) { run = true; end = millis() + sec * 1000UL; }
      left = sec;
    } else {
      if (in.ok) run = false;
      int32_t r = (int32_t)(end - millis());
      left = r > 0 ? (r + 999) / 1000 : 0;
      if (r <= 0) {
        bool stop = false;
        while (nvFrame() && !stop) {
          bool f = (millis() / 250) & 1;
          ledManual = true; ledManualVal = f ? 255 : 0;
          sprite.fillScreen(f ? C_ACC : C_BG);
          txt("TIME UP", SW / 2, SH / 2, f ? C_BG : C_ACC, 2, lgfx::middle_center);
          nvPresent();
          if (in.ok) stop = true;
        }
        ledManual = false; run = false; left = sec;
      }
    }
    cls(); uiBar("Timer");
    tf(SW / 2, 34, run ? C_ACC : C_TXT, 3, lgfx::top_center, "%02d:%02d", left / 60, left % 60);
    sprite.drawRect(10, 80, SW - 20, 8, C_DIM);
    if (run) sprite.fillRect(11, 81, (SW - 22) * left / max(sec, 1), 6, C_ACC);
    uiHint(run ? "ok pause" : "^v set  <1m  >25m  ok go");
    nvPresent();
  }
}

// ---------------------------------------------------------------- calculator
void appCalc() {
  static const char K[5][4] = { { '7', '8', '9', '/' }, { '4', '5', '6', '*' }, { '1', '2', '3', '-' }, { '0', '.', '=', '+' }, { 'C', 'N', '%', '<' } };
  int cx = 0, cy = 3; String e = "0"; double acc = 0; char op = 0; bool fresh = true;
  auto val = [&]() { return e.toDouble(); };
  auto apply = [&]() {
    double b = val();
    switch (op) { case '+': acc += b; break; case '-': acc -= b; break; case '*': acc *= b; break; case '/': acc = b == 0 ? NAN : acc / b; break; default: acc = b; }
  };
  auto show = [&](double v) { char s[24]; if (isnan(v) || isinf(v)) strcpy(s, "Error"); else snprintf(s, sizeof s, "%.9g", v); e = s; };
  while (nvFrame()) {
    if (in.left) cx = (cx + 3) % 4;
    if (in.right) cx = (cx + 1) % 4;
    if (in.up) cy = (cy + 4) % 5;
    if (in.down) cy = (cy + 1) % 5;
    if (in.ok) {
      char k = K[cy][cx];
      if (k >= '0' && k <= '9') { if (fresh) { e = ""; fresh = false; } if (e == "0") e = ""; if (e.length() < 12) e += k; }
      else if (k == '.') { if (fresh) { e = "0"; fresh = false; } if (e.indexOf('.') < 0) e += '.'; }
      else if (k == 'C') { e = "0"; acc = 0; op = 0; fresh = true; }
      else if (k == 'N') { if (e != "0" && e != "Error") e = e[0] == '-' ? e.substring(1) : "-" + e; }
      else if (k == '%') { show(val() / 100); fresh = true; }
      else if (k == '<') { if (!fresh && e.length() > 1) e.remove(e.length() - 1); else { e = "0"; } }
      else if (k == '=') { apply(); show(acc); op = 0; fresh = true; }
      else { apply(); show(acc); op = k; fresh = true; }
    }
    cls(); uiBar("Calculator");
    sprite.drawRect(3, 15, SW - 6, 22, C_ACC);
    txt(e.c_str(), SW - 6, 20, C_TXT, 2, lgfx::top_right);
    if (op) { char o[2] = { op, 0 }; txt(o, 7, 18, C_ACC2); }
    for (int r = 0; r < 5; r++) for (int c = 0; c < 4; c++) {
      int x = 3 + c * 39, y = 41 + r * 17; bool s = r == cy && c == cx; char k = K[r][c];
      sprite.fillRoundRect(x, y, 37, 15, 3, s ? C_ACC : (k >= '0' && k <= '9' || k == '.') ? C_PANEL : lgfx::color565(50, 30, 80));
      char t[3] = { k == 'N' ? '~' : k, 0, 0 };
      txt(t, x + 18, y + 7, s ? C_BG : C_TXT, 1, lgfx::middle_center);
    }
    nvPresent();
  }
}

// ---------------------------------------------------------------- text / hex / image viewers
void viewText(const String &path, bool editable) {
  if (!needSD()) return;
  std::vector<String> lines;
  auto load = [&]() {
    lines.clear();
    File f = VFS().open(path);
    if (!f) return;
    String cur; cur.reserve(28); size_t n = 0;
    uint8_t buf[256];
    // Block reads: one SD transaction per 256 bytes instead of one per character.
    while (n < 65536 && lines.size() < 4000) {
      int got = f.read(buf, sizeof buf);
      if (got <= 0) break;
      n += got;
      for (int i = 0; i < got; i++) {
        char c = buf[i];
        if (c == '\r') continue;
        if (c == '\n' || cur.length() >= 26) { lines.push_back(cur); cur = ""; if (c == '\n') continue; }
        if ((uint8_t)c >= 32 || c == '\t') cur += c == '\t' ? ' ' : c; else cur += '.';
      }
    }
    if (cur.length()) lines.push_back(cur);
    f.close();
  };
  load();
  int top = 0; const int rows = 9;
  blockHeld();
  while (nvFrame()) {
    int mx = max(0, (int)lines.size() - rows);
    if (in.up) top = max(0, top - 1);
    if (in.down) top = min(mx, top + 1);
    if (in.left) top = max(0, top - rows);
    if (in.right) top = min(mx, top + rows);
    if (in.ok && editable) {
      String s;
      if (keyboard("Append line", s, 60)) {
        File f = VFS().open(path, FILE_APPEND);
        if (f) { f.println(s); f.close(); }
        load(); top = max(0, (int)lines.size() - rows);
      }
    }
    cls();
    String nm = path.substring(path.lastIndexOf('/') + 1);
    uiBar(nm.c_str());
    for (int i = 0; i < rows && top + i < (int)lines.size(); i++) txt(lines[top + i].c_str(), 2, 15 + i * 12, C_TXT);
    if (lines.empty()) txt("(empty)", SW / 2, 60, C_DIM, 1, lgfx::top_center);
    if ((int)lines.size() > rows) sprite.fillRect(SW - 2, 14 + (100 * top) / lines.size(), 2, max(4, 100 * rows / (int)lines.size()), C_ACC);
    if (editable) uiHint("ok add line");
    nvPresent();
  }
}

void viewHex(const String &path) {
  if (!needSD()) return;
  File f = VFS().open(path);
  if (!f) return;
  size_t sz = f.size(); size_t top = 0; const int rows = 9, per = 6;
  blockHeld();
  while (nvFrame()) {
    if (in.up && top >= per) top -= per;
    if (in.down && top + rows * per < sz) top += per;
    if (in.left) top = top > rows * per ? top - rows * per : 0;
    if (in.right && top + rows * per * 2 <= sz + rows * per) top = min(top + rows * per, sz > per ? (sz / per) * per : 0);
    cls(); uiBar("Hex");
    f.seek(top);
    for (int r = 0; r < rows; r++) {
      uint8_t b[per]; int n = f.read(b, per);
      if (n <= 0) break;
      char l[40]; int p = snprintf(l, sizeof l, "%04X:", (unsigned)((top + r * per) & 0xFFFF));
      for (int i = 0; i < per; i++) p += i < n ? snprintf(l + p, sizeof l - p, "%02X", b[i]) : snprintf(l + p, sizeof l - p, "  ");
      l[p++] = ' ';
      for (int i = 0; i < n; i++) l[p++] = (b[i] >= 32 && b[i] < 127) ? b[i] : '.';
      l[p] = 0;
      txt(l, 2, 15 + r * 12, r & 1 ? C_DIM : C_TXT);
    }
    nvPresent();
  }
  f.close();
}

void viewImage(const String &path) {
  if (!needSD()) return;
  String dir = path.substring(0, path.lastIndexOf('/')); if (!dir.length()) dir = "/";
  std::vector<String> imgs; int cur = 0;
  File d = VFS().open(dir);
  if (d) {
    File f;
    while ((f = d.openNextFile())) {
      if (!f.isDirectory()) {
        String p = f.path();
        if (hasExt(p, ".jpg") || hasExt(p, ".jpeg") || hasExt(p, ".png") || hasExt(p, ".bmp")) imgs.push_back(p);
      }
      f.close();
    }
    d.close();
  }
  std::sort(imgs.begin(), imgs.end());
  for (size_t i = 0; i < imgs.size(); i++) if (imgs[i] == path) cur = i;
  if (imgs.empty()) { toast("No images"); return; }
  fs::FS &sdfs = VFS();
  bool redraw = true, info = false; float zoom = 0.0f; int px = 0, py = 0;
  blockHeld();
  while (nvFrame()) {
    if (in.right && zoom == 0.0f) { cur = (cur + 1) % imgs.size(); redraw = true; px = py = 0; }
    if (in.left && zoom == 0.0f) { cur = (cur + imgs.size() - 1) % imgs.size(); redraw = true; px = py = 0; }
    if (zoom > 0.0f) {
      if (in.left) { px -= 20; redraw = true; } if (in.right) { px += 20; redraw = true; }
      if (in.up) { py -= 20; redraw = true; } if (in.down) { py += 20; redraw = true; }
    } else if (in.up || in.down) { info = !info; redraw = true; }
    if (in.ok) { zoom = zoom == 0.0f ? 1.0f : zoom >= 2.0f ? 0.0f : zoom + 1.0f; px = py = 0; redraw = true; }
    if (redraw) {
      redraw = false;
      lcd.startWrite(); lcd.fillScreen(TFT_BLACK);
      bool ok;
      const char *p = imgs[cur].c_str();
      if (hasExt(imgs[cur], ".png")) ok = lcd.drawPngFile(sdfs, p, 0, 0, SW, SH, px, py, zoom, zoom, lgfx::middle_center);
      else if (hasExt(imgs[cur], ".bmp")) ok = lcd.drawBmpFile(sdfs, p, 0, 0, SW, SH, px, py, zoom, zoom, lgfx::middle_center);
      else ok = lcd.drawJpgFile(sdfs, p, 0, 0, SW, SH, px, py, zoom, zoom, lgfx::middle_center);
      lcd.endWrite();
      if (!ok) { lcd.setTextColor(C_WARN); lcd.setTextSize(1); lcd.drawString("decode failed", 4, 60); }
      if (info) { lcd.setTextColor(TFT_WHITE, TFT_BLACK); lcd.setTextSize(1); lcd.drawString(imgs[cur].substring(imgs[cur].lastIndexOf('/') + 1).c_str(), 2, 2); }
    }
    delay(15);
  }
}

// ---------------------------------------------------------------- files
void fileInfo(const String &path) {
  File f = VFS().open(path);
  if (!f) return;
  String nm = path.substring(path.lastIndexOf('/') + 1);
  String sz = fmtSize(f.size());
  time_t lw = f.getLastWrite(); struct tm tm; gmtime_r(&lw, &tm);
  f.close();
  while (nvFrame()) {
    cls(); uiBar("Info");
    txt(nm.c_str(), 4, 20, C_TXT);
    tf(4, 36, C_DIM, 1, lgfx::top_left, "Size  %s", sz.c_str());
    tf(4, 48, C_DIM, 1, lgfx::top_left, "Date  %04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    tf(4, 60, C_DIM, 1, lgfx::top_left, "Time  %02d:%02d", tm.tm_hour, tm.tm_min);
    txt(path.c_str(), 4, 76, C_DIM);
    nvPresent();
    if (in.ok) break;
  }
}

void chip8Run(const String &path);
void appFiles() {
  if (!needSD()) return;
  String cwd = "/";
  while (true) {
    struct E { String n; bool d; uint32_t sz; };
    std::vector<E> es;
    File d = VFS().open(cwd);
    if (d) {
      File f;
      while ((f = d.openNextFile())) { es.push_back({ String(f.name()), f.isDirectory(), (uint32_t)f.size() }); f.close(); }
      d.close();
    }
    std::sort(es.begin(), es.end(), [](const E &a, const E &b) { if (a.d != b.d) return a.d; return a.n.compareTo(b.n) < 0; });
    std::vector<String> it; int off = 0;
    if (cwd != "/") { it.push_back("[ .. ]"); off = 1; }
    for (auto &e : es) it.push_back(e.d ? "/" + e.n : e.n + "  " + fmtSize(e.sz));
    int s = uiMenu(cwd.c_str(), it);
    if (s < 0) return;
    if (off && s == 0) { int i = cwd.lastIndexOf('/'); cwd = i <= 0 ? "/" : cwd.substring(0, i); continue; }
    E &e = es[s - off];
    String full = (cwd == "/" ? "" : cwd) + "/" + e.n;
    if (e.d) { cwd = full; continue; }
    std::vector<String> act = { "Open", "Hex view", "Info", "Delete" };
    int a = uiMenu(e.n.c_str(), act);
    if (a == 0) {
      if (hasExt(full, ".jpg") || hasExt(full, ".jpeg") || hasExt(full, ".png") || hasExt(full, ".bmp")) viewImage(full);
      else if (hasExt(full, ".ch8") || hasExt(full, ".c8")) chip8Run(full);
      else viewText(full, false);
    } else if (a == 1) viewHex(full);
    else if (a == 2) fileInfo(full);
    else if (a == 3 && confirm("Delete file?")) { toast(VFS().remove(full) ? "Deleted" : "Delete failed"); }
  }
}

// ---------------------------------------------------------------- notes
void appNotes() {
  if (!needSD()) return;
  while (true) {
    std::vector<String> names, it = { "[ New note ]" };
    File d = VFS().open("/nova/notes");
    if (d) { File f; while ((f = d.openNextFile())) { if (!f.isDirectory()) names.push_back(String(f.name())); f.close(); } d.close(); }
    std::sort(names.begin(), names.end());
    for (auto &n : names) it.push_back(n);
    int s = uiMenu("Notes", it);
    if (s < 0) return;
    if (s == 0) {
      String n;
      if (keyboard("Note name", n, 20) && (n = nvCleanName(n)).length()) {
        if (!hasExt(n, ".txt")) n += ".txt";
        File f = VFS().open("/nova/notes/" + n, FILE_APPEND);
        if (f) { f.close(); viewText("/nova/notes/" + n, true); }
      }
    } else {
      String p = "/nova/notes/" + names[s - 1];
      std::vector<String> a = { "Read / add line", "Delete" };
      int c = uiMenu(names[s - 1].c_str(), a);
      if (c == 0) viewText(p, true);
      else if (c == 1 && confirm("Delete note?")) VFS().remove(p);
    }
  }
}

// ---------------------------------------------------------------- system info
void appSysInfo() {
  int pg = 0;
  while (nvFrame()) {
    if (in.right) pg = (pg + 1) % 3;
    if (in.left) pg = (pg + 2) % 3;
    cls(); uiBar("System");
    int y = 17;
    auto L = [&](const char *f, ...) { char b[48]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); txt(b, 4, y, C_TXT); y += 11; };
    if (pg == 0) {
      L("%s rev %d", ESP.getChipModel(), (int)ESP.getChipRevision());
      L("CPU  %u MHz x%d", (unsigned)getCpuFrequencyMhz(), (int)ESP.getChipCores());
      L("Flash %u MB", (unsigned)(ESP.getFlashChipSize() >> 20));
      L("PSRAM %u/%u K", (unsigned)(ESP.getFreePsram() >> 10), (unsigned)(ESP.getPsramSize() >> 10));
      L("Heap  %u/%u K", (unsigned)(ESP.getFreeHeap() >> 10), (unsigned)(ESP.getHeapSize() >> 10));
      L("Temp  %.1f C", temperatureRead());
      uint32_t s = millis() / 1000;
      L("Up %02u:%02u:%02u", (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(s % 60));
      L("SDK %s", ESP.getSdkVersion());
    } else if (pg == 1) {
      if (sdReady) {
        L(sdCard ? "SD ready" : "Flash storage");
        L("Size %s", fmtSize(nvTotal()).c_str());
        L("Used %s", fmtSize(nvUsed()).c_str());
        if (sdCard) L("Type %d", (int)SD.cardType()); else L("Internal flash");
      } else L("SD not mounted");
      int b = battPct();
      if (b >= 0) L("Battery %d%%", b); else L("Battery n/a");
      L("TFT %u MHz", (unsigned)cfg.spi);
    } else {
      L("WiFi %s", WiFi.status() == WL_CONNECTED ? "connected" : "off");
      if (WiFi.status() == WL_CONNECTED) {
        L("%s", WiFi.SSID().c_str());
        L("IP %s", WiFi.localIP().toString().c_str());
        L("RSSI %d dBm", WiFi.RSSI());
      }
      L("MAC");
      L("%s", WiFi.macAddress().c_str());
    }
    for (int i = 0; i < 3; i++) sprite.fillCircle(SW / 2 - 8 + i * 8, SH - 5, 2, i == pg ? C_ACC : C_PANEL);
    nvPresent();
  }
}

// ---------------------------------------------------------------- benchmark
void appBench() {
  char r[5][28] = {};
  cls(); uiBar("Benchmark"); txt("running...", SW / 2, 60, C_DIM, 1, lgfx::middle_center); nvPresent();
  uint32_t t = micros(); volatile uint32_t a = 1;
  for (uint32_t i = 0; i < 2000000; i++) a = a * 1664525u + 1013904223u;
  t = micros() - t; snprintf(r[0], 28, "Int  %.1f M/s", 2000000.0 / t);
  t = micros(); volatile float fl = 1;
  for (int i = 0; i < 500000; i++) fl = fl * 1.0000001f + 0.0000001f;
  t = micros() - t; snprintf(r[1], 28, "Float %.1f M/s", 500000.0 / t);
  t = millis(); int fr = 0;
  while (millis() - t < 1000) { sprite.fillScreen(fr & 1 ? C_ACC : C_BG); sprite.pushSprite(0, 0); fr++; }
  snprintf(r[2], 28, "Push %d fps", fr);
  size_t n = 256 * 1024; uint8_t *p = (uint8_t *)heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  if (p) { t = micros(); for (int k = 0; k < 8; k++) memset(p, k, n); t = micros() - t; snprintf(r[3], 28, "PSRAM %.1f MB/s", 8.0 * n / t); free(p); }
  else snprintf(r[3], 28, "PSRAM none");
  if (sdReady) {
    File f = VFS().open("/nova/bench.tmp", FILE_WRITE);
    if (f) {
      static uint8_t buf[4096]; t = micros();
      for (int i = 0; i < 64; i++) f.write(buf, sizeof buf);
      f.close(); t = micros() - t; snprintf(r[4], 28, "SD wr %.0f KB/s", 262144000.0 / t / 1.024);
      VFS().remove("/nova/bench.tmp");
    }
  } else snprintf(r[4], 28, "SD none");
  blockHeld();
  while (nvFrame()) {
    cls(); uiBar("Benchmark");
    for (int i = 0; i < 5; i++) txt(r[i], 6, 22 + i * 14, C_TXT);
    nvPresent();
  }
}

// ---------------------------------------------------------------- display test
void appDisplayTest() {
  int m = 0; const int N = 7;
  while (nvFrame()) {
    if (in.ok || in.right) m = (m + 1) % N;
    if (in.left) m = (m + N - 1) % N;
    switch (m) {
      case 0: for (int i = 0; i < 8; i++) { static const uint16_t c[8] = { 0xFFFF, 0xFFE0, 0x07FF, 0x07E0, 0xF81F, 0xF800, 0x001F, 0x0000 }; sprite.fillRect(i * 20, 0, 20, SH, c[i]); } break;
      case 1: for (int x = 0; x < SW; x++) { uint8_t v = x * 255 / (SW - 1); sprite.drawFastVLine(x, 0, 32, lgfx::color565(v, 0, 0)); sprite.drawFastVLine(x, 32, 32, lgfx::color565(0, v, 0)); sprite.drawFastVLine(x, 64, 32, lgfx::color565(0, 0, v)); sprite.drawFastVLine(x, 96, 32, lgfx::color565(v, v, v)); } break;
      case 2: sprite.fillScreen(0); for (int x = 0; x < SW; x += 8) sprite.drawFastVLine(x, 0, SH, 0x7BEF); for (int y = 0; y < SH; y += 8) sprite.drawFastHLine(0, y, SW, 0x7BEF); sprite.drawRect(0, 0, SW, SH, 0xFFFF); break;
      case 3: for (int y = 0; y < SH; y += 2) for (int x = 0; x < SW; x += 2) sprite.fillRect(x, y, 2, 2, ((x + y) / 2) & 1 ? 0xFFFF : 0); break;
      case 4: sprite.fillScreen(0xFFFF); break;
      case 5: sprite.fillScreen(0x0000); break;
      case 6: sprite.fillScreen(0xF800); break;
    }
    nvPresent();
  }
}

// ---------------------------------------------------------------- torch, color, counter, dice, password, morse, converter, reaction
void appTorch() {
  int br = 255, c = 0;
  static const uint16_t col[6] = { 0xFFFF, 0xFFE0, 0xF800, 0x07E0, 0x07FF, 0xF81F };
  while (nvFrame()) {
    if (in.up) br = min(255, br + 25);
    if (in.down) br = max(20, br - 25);
    if (in.right || in.ok) c = (c + 1) % 6;
    if (in.left) c = (c + 5) % 6;
    lcd.setBrightness(br);
    sprite.fillScreen(col[c]);
    nvPresent();
  }
  lcd.setBrightness(cfg.bright);
}

void appColor() {
  int v[3] = { 255, 40, 106 }, ch = 0;
  while (nvFrame()) {
    if (in.up) ch = (ch + 2) % 3;
    if (in.down) ch = (ch + 1) % 3;
    if (in.right) v[ch] = min(255, v[ch] + (in.hC ? 1 : 5));
    if (in.left) v[ch] = max(0, v[ch] - 5);
    uint16_t c = lgfx::color565(v[0], v[1], v[2]);
    cls(); uiBar("Color");
    sprite.fillRoundRect(4, 17, 70, 70, 6, c);
    for (int i = 0; i < 3; i++) {
      int y = 20 + i * 22; uint16_t bc[3] = { 0xF800, 0x07E0, 0x001F };
      sprite.drawRect(80, y + 8, 76, 6, i == ch ? C_ACC : C_DIM);
      sprite.fillRect(81, y + 9, 74 * v[i] / 255, 4, bc[i]);
      tf(80, y, i == ch ? C_ACC : C_DIM, 1, lgfx::top_left, "%c %3d", "RGB"[i], v[i]);
    }
    tf(4, 94, C_TXT, 1, lgfx::top_left, "#%02X%02X%02X", v[0], v[1], v[2]);
    tf(4, 106, C_DIM, 1, lgfx::top_left, "RGB565 0x%04X", c);
    nvPresent();
  }
}

void appCounter() {
  int n = 0, best = 0;
  while (nvFrame()) {
    if (in.ok || in.up) n++;
    if (in.down && n > 0) n--;
    if (in.left) n = 0;
    if (in.right) n += 10;
    best = max(best, n);
    cls(); uiBar("Counter");
    tf(SW / 2, 40, C_ACC, 4, lgfx::top_center, "%d", n);
    tf(SW / 2, 96, C_DIM, 1, lgfx::top_center, "max %d", best);
    uiHint("ok +1  v -1  > +10  < reset");
    nvPresent();
  }
}

void appRandom() {
  int mode = 0; int res = 0; uint32_t anim = 0;
  const char *mn[] = { "D6", "D20", "Coin", "0-99", "8-ball" };
  static const char *ball[] = { "Yes", "No", "Maybe", "Ask later", "Definitely", "Unlikely", "Sure", "No way" };
  while (nvFrame()) {
    if (in.left) mode = (mode + 4) % 5;
    if (in.right) mode = (mode + 1) % 5;
    if (in.ok) { anim = millis() + 500; }
    bool a = millis() < anim;
    if (a || in.ok) {
      uint32_t r = esp_random();
      switch (mode) { case 0: res = r % 6 + 1; break; case 1: res = r % 20 + 1; break; case 2: res = r & 1; break; case 3: res = r % 100; break; default: res = r % 8; }
    }
    cls(); uiBar("Random");
    tf(SW / 2, 18, C_ACC2, 1, lgfx::top_center, "< %s >", mn[mode]);
    char b[16];
    if (mode == 2) snprintf(b, sizeof b, "%s", res ? "HEADS" : "TAILS");
    else if (mode == 4) snprintf(b, sizeof b, "%s", ball[res]);
    else snprintf(b, sizeof b, "%d", res);
    txt(b, SW / 2, 66, a ? C_DIM : C_TXT, mode == 4 ? 2 : 4, lgfx::middle_center);
    uiHint("ok roll  <> mode");
    nvPresent();
  }
}

void appPassGen() {
  int len = 12, kind = 2; String pw;
  auto gen = [&]() {
    const char *set = kind == 0 ? "0123456789" : kind == 1 ? "abcdefghijkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789" : "abcdefghijkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789!@#$%&*?-_";
    int n = strlen(set); pw = "";
    for (int i = 0; i < len; i++) pw += set[esp_random() % n];
  };
  gen();
  const char *kn[] = { "digits", "letters+digits", "full" };
  while (nvFrame()) {
    if (in.right && len < 40) { len++; gen(); }
    if (in.left && len > 4) { len--; gen(); }
    if (in.up) { kind = (kind + 1) % 3; gen(); }
    if (in.ok) gen();
    cls(); uiBar("Password");
    tf(4, 20, C_DIM, 1, lgfx::top_left, "len %d  %s", len, kn[kind]);
    for (int i = 0; i * 24 < (int)pw.length(); i++) txt(pw.substring(i * 24, i * 24 + 24).c_str(), 4, 40 + i * 12, C_ACC);
    uiHint("ok new  <> len  ^ type");
    nvPresent();
  }
}

void appMorse() {
  static const char *M[] = { ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--..",
                             "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----." };
  String s;
  if (!keyboard("Morse text", s, 24) || !s.length()) return;
  s.toUpperCase();
  const int U = 140;
  auto beep = [&](int u, const String &cur) {
    ledManual = true; ledManualVal = 255;
    cls(); uiBar("Morse"); txt(cur.c_str(), SW / 2, 40, C_TXT, 1, lgfx::top_center); sprite.fillCircle(SW / 2, 84, 22, C_ACC); nvPresent();
    delay(u * U);
    ledManualVal = 0; cls(); uiBar("Morse"); txt(cur.c_str(), SW / 2, 40, C_TXT, 1, lgfx::top_center); sprite.drawCircle(SW / 2, 84, 22, C_DIM); nvPresent();
    delay(U);
  };
  for (size_t i = 0; i < s.length() && nvFrame(); i++) {
    char c = s[i]; const char *code = nullptr;
    if (c >= 'A' && c <= 'Z') code = M[c - 'A']; else if (c >= '0' && c <= '9') code = M[26 + c - '0'];
    if (!code) { delay(U * 4); continue; }
    String cur = String(c) + "  " + code;
    for (const char *p = code; *p; p++) beep(*p == '.' ? 1 : 3, cur);
    delay(U * 2);
  }
  ledManual = false;
  toast("Done");
}

void appConverter() {
  struct Cv { const char *a, *b; float k, o; };
  static const Cv C[] = { { "C", "F", 1.8f, 32 }, { "km", "mi", 0.621371f, 0 }, { "kg", "lb", 2.20462f, 0 }, { "m", "ft", 3.28084f, 0 }, { "L", "gal", 0.264172f, 0 }, { "cm", "in", 0.393701f, 0 }, { "kmh", "mph", 0.621371f, 0 }, { "MB", "KiB", 1024.0f * 0.953674f, 0 } };
  int n = sizeof C / sizeof C[0], i = 0, rev = 0; float v = 10, step = 1;
  while (nvFrame()) {
    if (in.up) v += step; if (in.down) v -= step;
    if (in.right && step < 1000) step *= 10; if (in.left && step > 0.1f) step /= 10;
    if (in.ok) { i = (i + 1) % n; }
    if (in.hC && in.hU) rev = !rev;
    const Cv &c = C[i];
    float o = rev ? (v - c.o) / c.k : v * c.k + c.o;
    cls(); uiBar("Converter");
    tf(SW / 2, 22, C_TXT, 2, lgfx::top_center, "%g %s", v, rev ? c.b : c.a);
    txt("=", SW / 2, 50, C_DIM, 1, lgfx::top_center);
    tf(SW / 2, 62, C_ACC, 2, lgfx::top_center, "%.4g %s", o, rev ? c.a : c.b);
    tf(SW / 2, 96, C_DIM, 1, lgfx::top_center, "step %g", step);
    uiHint("^v value  <> step  ok unit");
    nvPresent();
  }
}

void appReaction() {
  int st = 0; uint32_t t0 = 0, wait = 0; int best = 9999, last = 0;
  while (nvFrame()) {
    if (st == 0 && in.ok) { st = 1; wait = millis() + 1500 + esp_random() % 3500; }
    else if (st == 1) { if (in.ok) { st = 3; last = -1; } else if (millis() > wait) { st = 2; t0 = millis(); } }
    else if (st == 2 && in.ok) { last = millis() - t0; best = min(best, last); st = 3; }
    else if (st == 3 && in.ok) st = 0;
    sprite.fillScreen(st == 2 ? C_OK : st == 1 ? C_BAD : C_BG);
    uiBar("Reaction");
    const char *m = st == 0 ? "ok to start" : st == 1 ? "wait..." : st == 2 ? "NOW!" : last < 0 ? "too early" : "";
    txt(m, SW / 2, 60, st == 2 ? C_BG : C_TXT, 2, lgfx::middle_center);
    if (st == 3 && last >= 0) tf(SW / 2, 84, C_ACC, 2, lgfx::top_center, "%d ms", last);
    if (best < 9999) tf(SW / 2, 114, C_DIM, 1, lgfx::top_center, "best %d ms", best);
    nvPresent();
  }
}
