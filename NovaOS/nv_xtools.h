// DeepNovaOS extra tools: full text editor, pixel-art editor, realtime graphs,
// programmer calculator, SD shell, resource monitor, logging, base64, file search.
#pragma once

// ---------------------------------------------------------------- shared helpers
static String xtResolve(const String &cwd, String p) {
  if (!p.length()) return cwd;
  if (p[0] != '/') p = (cwd == "/" ? String("") : cwd) + "/" + p;
  String out = "/"; int i = 0;
  while (i < (int)p.length()) {
    while (i < (int)p.length() && p[i] == '/') i++;
    int j = i; while (j < (int)p.length() && p[j] != '/') j++;
    String seg = p.substring(i, j); i = j;
    if (!seg.length() || seg == ".") continue;
    if (seg == "..") { int k = out.lastIndexOf('/'); out = k <= 0 ? String("/") : out.substring(0, k); }
    else out += (out == "/" ? "" : "/") + seg;
  }
  return out;
}
static String xtBase(const String &p) { return p.substring(p.lastIndexOf('/') + 1); }
static uint32_t xtParseNum(String s) {
  s.trim();
  if (s.startsWith("0x") || s.startsWith("0X")) return strtoul(s.c_str() + 2, nullptr, 16);
  if (s.startsWith("0b") || s.startsWith("0B")) return strtoul(s.c_str() + 2, nullptr, 2);
  return strtoul(s.c_str(), nullptr, 10);
}
static void nvLog(const char *s) {
  if (sdHostOwned || !sdMount()) return;
  File f = VFS().open("/nova/logs.txt", FILE_APPEND);
  if (!f) return;
  time_t t = time(nullptr); struct tm tm;
  if (timeValid() && localTm(tm)) f.printf("[%04d-%02d-%02d %02d:%02d:%02d] %s\n", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, s);
  else f.printf("[%lus] %s\n", (unsigned long)(millis() / 1000), s);
  f.close();
}

// ---------------------------------------------------------------- full text editor
static void editText(const String &path) {
  std::vector<String> L;
  auto load = [&]() {
    L.clear(); File f = VFS().open(path); if (!f) return;
    String cur; cur.reserve(40); uint8_t buf[256]; size_t n = 0;
    while (n < 65536 && L.size() < 3000) {
      int got = f.read(buf, sizeof buf); if (got <= 0) break; n += got;
      for (int i = 0; i < got; i++) {
        char c = buf[i];
        if (c == '\r') continue;
        if (c == '\n' || cur.length() >= 60) { L.push_back(cur); cur = ""; if (c == '\n') continue; }
        if ((uint8_t)c >= 32 || c == '\t') cur += c == '\t' ? ' ' : c; else cur += '.';
      }
    }
    if (cur.length()) L.push_back(cur);
    f.close();
  };
  auto save = [&]() {
    File f = VFS().open(path, FILE_WRITE);
    if (!f) { toast("Save failed"); return; }
    for (auto &s : L) { f.print(s); f.print('\n'); }
    f.close();
    toast("Saved");
  };
  load();
  int sel = 0; const int rows = 9;
  blockHeld();
  while (nvFrame()) {
    if (in.up) sel = max(0, sel - 1);
    if (in.down) sel = min((int)L.size(), sel + 1);
    if (in.ok) {
      std::vector<String> m = { "Insert line", "Edit line", "Delete line", "Save", "Close" };
      int a = uiMenu("Edit", m);
      if (a < 0) { save(); return; }
      if (a == 0) { String s; if (keyboard("New line", s, 60)) { L.insert(L.begin() + min(sel, (int)L.size()), s); } }
      else if (a == 1) { if (sel < (int)L.size()) { String s = L[sel]; if (keyboard("Edit line", s, 60)) L[sel] = s; } }
      else if (a == 2) { if (sel < (int)L.size()) L.erase(L.begin() + sel); }
      else if (a == 3) save();
      else { save(); return; }
      continue;
    }
    int top = 0; if (sel >= rows) top = sel - rows + 1;
    if (top > (int)L.size()) top = max(0, (int)L.size() - rows);
    cls(); uiBar(xtBase(path).c_str());
    for (int i = 0; i < rows; i++) {
      int ln = top + i; if (ln > (int)L.size()) break;
      bool s = ln == sel;
      if (s) sprite.fillRect(0, 14 + i * 12, SW - 6, 11, C_PANEL);
      String t = ln < (int)L.size() ? L[ln] : String("<end>");
      txt(t.c_str(), 4, 15 + i * 12, s ? C_TXT : C_DIM);
    }
    tf(SW - 3, 2, C_DIM, 1, lgfx::top_right, "%d/%d", sel + 1, (int)L.size() + 1);
    uiHint("ok menu");
    nvPresent();
  }
  save();
}
void appTextEdit() {
  if (!needSD()) return;
  String cwd = "/nova/notes";
  if (!VFS().exists(cwd)) cwd = "/";
  while (true) {
    std::vector<String> it; std::vector<String> paths;
    it.push_back("[ New file ]");
    if (cwd != "/") it.push_back("[ .. ]");
    File d = VFS().open(cwd);
    if (d) {
      File f;
      while ((f = d.openNextFile())) { String n = String(f.name()); bool dir = f.isDirectory(); f.close(); if (dir) { it.push_back("/" + n); paths.push_back(""); } else { it.push_back(n); paths.push_back((cwd == "/" ? "" : cwd) + "/" + n); } }
      d.close();
    }
    int s = uiMenu("Editor", it);
    if (s < 0) return;
    int off = (cwd == "/") ? 1 : 2;
    if (s == 0) {
      String n;
      if (keyboard("File name", n, 24) && (n = nvCleanName(n)).length()) {
        if (!hasExt(n, ".txt")) n += ".txt";
        String p = (cwd == "/" ? "" : cwd) + "/" + n;
        File f = VFS().open(p, FILE_APPEND); if (f) f.close();
        editText(p);
      }
    } else if (cwd != "/" && s == 1) { int i = cwd.lastIndexOf('/'); cwd = i <= 0 ? String("/") : cwd.substring(0, i); }
    else {
      int idx = s - off;
      if (idx < 0 || idx >= (int)paths.size()) continue;
      String p = paths[idx];
      if (!p.length()) cwd = (cwd == "/" ? "" : cwd) + "/" + it[s].substring(1);
      else editText(p);
    }
  }
}

// ---------------------------------------------------------------- pixel art editor
void appPixelArt() {
  const int AW = 32, cell = 3, OX = 32, OY = 16;
  static uint8_t art[AW * AW];
  memset(art, 0, sizeof art);
  if (sdMount()) { File f = VFS().open("/nova/art.raw"); if (f) { f.read(art, sizeof art); f.close(); } }
  static const uint16_t pal[16] = { 0x0000, 0xFFFF, 0xF800, 0x07E0, 0x001F, 0xFFE0, 0x07FF, 0xF81F, 0xFD20, 0x8410, 0x4208, 0xF800, 0x03E0, 0x0010, 0x7BEF, 0xFFFF };
  int cx = AW / 2, cy = AW / 2, col = 2; bool inPal = false; int ps = col;
  blockHeld();
  while (nvFrame()) {
    if (!inPal) {
      if (in.left) cx = (cx + AW - 1) % AW;
      if (in.right) cx = (cx + 1) % AW;
      if (in.up) cy = (cy + AW - 1) % AW;
      if (in.down) { if (cy == AW - 1) inPal = true; else cy++; }
      if (in.ok) art[cy * AW + cx] = col;
    } else {
      if (in.left) ps = (ps + 15) % 16;
      if (in.right) ps = (ps + 1) % 16;
      if (in.ok) { col = ps; inPal = false; }
      if (in.up) inPal = false;
    }
    cls(); uiBar("Pixel art");
    sprite.fillRect(OX - 1, OY - 1, AW * cell + 2, AW * cell + 2, C_DIM);
    for (int y = 0; y < AW; y++) for (int x = 0; x < AW; x++) {
      uint8_t v = art[y * AW + x];
      sprite.fillRect(OX + x * cell, OY + y * cell, cell, cell, pal[v & 15]);
    }
    if (!inPal) { sprite.drawRect(OX + cx * cell - 1, OY + cy * cell - 1, cell + 2, cell + 2, col == 0 ? C_TXT : C_ACC); }
    sprite.fillRect(4, OY, 24, 24, pal[col & 15]);
    txt("C", 12, OY + 28, C_DIM);
    for (int i = 0; i < 16; i++) {
      int px = i * 10;
      sprite.fillRect(px, 120, 9, 7, pal[i]);
      if (inPal && i == ps) sprite.drawRect(px, 120, 9, 7, C_TXT);
    }
    uiHint(inPal ? "ok pick" : "ok draw  v=palette");
    nvPresent();
  }
  if (sdMount()) { VFS().mkdir("/nova"); File f = VFS().open("/nova/art.raw", FILE_WRITE); if (f) { f.write(art, sizeof art); f.close(); nvLog("pixel art saved"); } }
}

// ---------------------------------------------------------------- realtime graphs
void appGraphs() {
  const int N = 120;
  static float buf[N]; int head = 0; bool have = false;
  int metric = 0; bool paused = false; uint32_t last = 0;
  const char *names[5] = { "Heap", "PSRAM", "Battery", "CPU MHz", "RSSI" };
  auto sample = [&]() {
    float v = 0;
    switch (metric) {
      case 0: v = ESP.getFreeHeap() / 1024.0f; break;
      case 1: v = ESP.getFreePsram() / 1024.0f; break;
      case 2: { int b = battPct(); v = b < 0 ? 0 : b; } break;
      case 3: v = getCpuFrequencyMhz(); break;
      case 4: v = wifiUp() ? WiFi.RSSI() : -100; break;
    }
    buf[head] = v; head = (head + 1) % N;
  };
  for (int i = 0; i < N; i++) buf[i] = 0;
  blockHeld();
  while (nvFrame()) {
    if (in.left) { metric = (metric + 4) % 5; have = false; }
    if (in.right) { metric = (metric + 1) % 5; have = false; }
    if (in.ok) paused = !paused;
    if (!paused && millis() - last > 500) { last = millis(); sample(); have = true; }
    float mn = 1e9, mx = -1e9, cur = 0;
    for (int i = 0; i < N; i++) { float v = buf[i]; if (i == 0 || v < mn) mn = v; if (i == 0 || v > mx) mx = v; }
    int lastIdx = (head + N - 1) % N; cur = buf[lastIdx];
    cls(); uiBar("Graphs");
    tf(4, 2, C_ACC, 1, lgfx::top_left, "%s", names[metric]);
    tf(SW - 3, 2, C_TXT, 1, lgfx::top_right, paused ? "PAUSE" : "%.0f", cur);
    int gx = 22, gy = 18, gw = SW - gx - 6, gh = 88;
    sprite.drawRect(gx, gy, gw, gh, C_DIM);
    if (mx - mn < 1) mx = mn + 1;
    for (int i = 1; i < N; i++) {
      int i0 = (head + i - 1) % N, i1 = (head + i) % N;
      int x0 = gx + (i - 1) * gw / (N - 1), x1 = gx + i * gw / (N - 1);
      int y0 = gy + gh - (int)((buf[i0] - mn) * (gh - 2) / (mx - mn)) - 1;
      int y1 = gy + gh - (int)((buf[i1] - mn) * (gh - 2) / (mx - mn)) - 1;
      sprite.drawLine(x0, y0, x1, y1, C_ACC);
    }
    tf(2, gy, C_DIM, 1, lgfx::top_left, "%.0f", mx);
    tf(2, gy + gh - 8, C_DIM, 1, lgfx::top_left, "%.0f", mn);
    tf(SW / 2, 112, C_DIM, 1, lgfx::top_center, "min %.0f  max %.0f  now %.0f", mn, mx, cur);
    uiHint("ok pause/runs  <> metric");
    nvPresent();
  }
}

// ---------------------------------------------------------------- programmer calculator
void appProgCalc() {
  uint32_t v = 0; int bit = 0;
  auto bin = [&](uint32_t x, int from, int to, char *o) {
    int p = 0;
    for (int i = from; i >= to; i--) { o[p++] = (x >> i) & 1 ? '1' : '0'; if (((from - i) & 3) == 3) o[p++] = ' '; }
    o[p] = 0;
  };
  auto runOp = [&](int op) {
    if (op == 8) { v = ~v; return; }
    String s;
    if (!keyboard("Operand", s, 20) || !s.length()) return;
    uint32_t b = xtParseNum(s);
    switch (op) {
      case 0: v &= b; break; case 1: v |= b; break; case 2: v ^= b; break;
      case 3: v += b; break; case 4: v -= b; break;
      case 5: v = b ? v << (b & 31) : v; break; case 6: v = b ? v >> (b & 31) : v; break;
      case 7: v = b; break;
    }
  };
  blockHeld();
  while (nvFrame()) {
    if (in.hC && in.hU) {
      std::vector<String> m = { "AND", "OR", "XOR", "ADD", "SUB", "SHL", "SHR", "SET", "NOT" };
      int a = uiMenu("Operation", m);
      if (a >= 0) runOp(a);
      continue;
    }
    if (in.left) bit = (bit + 31) % 32;
    if (in.right) bit = (bit + 1) % 32;
    if (in.up) bit = (bit + 8) % 32;
    if (in.down) bit = (bit + 24) % 32;
    if (in.ok) v ^= (1UL << bit);
    cls(); uiBar("DevCalc");
    char b1[40], b2[40];
    bin(v, 31, 16, b1); bin(v, 15, 0, b2);
    tf(4, 16, C_ACC, 1, lgfx::top_left, "HEX %08lX", (unsigned long)v);
    tf(4, 28, C_TXT, 1, lgfx::top_left, "DEC %lu", (unsigned long)v);
    tf(4, 40, C_DIM, 1, lgfx::top_left, "OCT %lo", (unsigned long)v);
    txt(b1, 4, 56, C_ACC2);
    txt(b2, 4, 68, bit < 16 ? C_ACC : C_ACC2);
    for (int i = 0; i < 32; i++) {
      int bx = 4 + (31 - i) % 16 * 9, by = i < 16 ? 84 : 96;
      bool on = (v >> i) & 1;
      sprite.fillRect(bx, by, 8, 9, on ? C_OK : C_PANEL);
      if (i == bit) sprite.drawRect(bx - 1, by - 1, 10, 11, C_ACC);
    }
    uiHint("ok flip bit  hold click+^ menu");
    nvPresent();
  }
}

// ---------------------------------------------------------------- SD shell
void appShell() {
  if (!needSD()) return;
  String cwd = "/";
  std::vector<String> out = { "DeepNovaOS shell. Type help." };
  auto add = [&](const String &s) { out.push_back(s); if (out.size() > 300) out.erase(out.begin()); };
  blockHeld();
  while (nvFrame()) {
    int top = max(0, (int)out.size() - 9);
    cls(); uiBar("Shell");
    for (int i = 0; i < 9 && top + i < (int)out.size(); i++) txt(out[top + i].c_str(), 3, 15 + i * 12, C_TXT);
    tf(SW - 3, 2, C_DIM, 1, lgfx::top_right, "%s", cwd.c_str());
    uiHint("ok command");
    nvPresent();
    if (!in.ok) continue;
    String cmd;
    if (!keyboard("Command", cmd, 60) || !cmd.length()) continue;
    cmd.trim();
    int sp = cmd.indexOf(' ');
    String c = sp < 0 ? cmd : cmd.substring(0, sp); String arg = sp < 0 ? "" : cmd.substring(sp + 1); arg.trim();
    add(String("> ") + cmd);
    if (c == "help") { add("ls cd pwd cat rm mkdir rmdir mv cp"); add("touch echo df free uptime date clear"); }
    else if (c == "pwd") add(cwd);
    else if (c == "clear") out.clear();
    else if (c == "echo") add(arg);
    else if (c == "cd") { String t = xtResolve(cwd, arg.length() ? arg : String("/")); File d = VFS().open(t); if (d && d.isDirectory()) cwd = t; else add("no such dir"); if (d) d.close(); }
    else if (c == "ls") {
      File d = VFS().open(cwd);
      if (!d) { add("open failed"); continue; }
      File f; int n = 0; String line;
      while ((f = d.openNextFile()) && n < 200) { line += (f.isDirectory() ? "/" : "") + String(f.name()) + (f.isDirectory() ? "" : " " + fmtSize(f.size())); line += "  "; n++; f.close(); }
      d.close();
      add(line.length() ? line : "(empty)");
    }
    else if (c == "cat") { String t = xtResolve(cwd, arg); File f = VFS().open(t); if (!f || f.isDirectory()) add("not found"); else { String s; int ch; int n = 0; while ((ch = f.read()) >= 0 && n < 2000) { s += (char)ch; n++; } f.close(); int p = 0; while (p < (int)s.length()) { int e = min((int)s.length(), p + 30); add(s.substring(p, e)); p = e; if (out.size() > 290) break; } } }
    else if (c == "mkdir") { String t = xtResolve(cwd, arg); add(VFS().mkdir(t) ? "ok" : "failed"); }
    else if (c == "rmdir") { String t = xtResolve(cwd, arg); add(VFS().rmdir(t) ? "ok" : "failed"); }
    else if (c == "rm") { String t = xtResolve(cwd, arg); add(VFS().remove(t) ? "ok" : "failed"); }
    else if (c == "touch") { String t = xtResolve(cwd, arg); File f = VFS().open(t, FILE_APPEND); if (f) { f.close(); add("ok"); } else add("failed"); }
    else if (c == "cp") { int s2 = arg.indexOf(' '); if (s2 < 0) add("usage: cp src dst"); else { String a = xtResolve(cwd, arg.substring(0, s2)), b = xtResolve(cwd, arg.substring(s2 + 1)); File f = VFS().open(a), g = VFS().open(b, FILE_WRITE); if (!f || f.isDirectory() || !g) add("failed"); else { uint8_t buf[256]; int r; while ((r = f.read(buf, sizeof buf)) > 0) g.write(buf, r); add("ok"); } if (f) f.close(); if (g) g.close(); } }
    else if (c == "mv") { int s2 = arg.indexOf(' '); if (s2 < 0) add("usage: mv src dst"); else { String a = xtResolve(cwd, arg.substring(0, s2)), b = xtResolve(cwd, arg.substring(s2 + 1)); add(VFS().rename(a, b) ? "ok" : "failed"); } }
    else if (c == "df") { if (sdReady) { add(String("size ") + fmtSize(nvTotal())); add(String("used ") + fmtSize(nvUsed())); add(String("free ") + fmtSize(nvTotal() - nvUsed())); add(sdCard ? "on SD card" : "on internal flash"); } else add("no storage"); }
    else if (c == "free") { char b[40]; snprintf(b, sizeof b, "heap %uK  psram %uK", (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getFreePsram() / 1024)); add(b); }
    else if (c == "uptime") { uint32_t s = millis() / 1000; char b[32]; snprintf(b, sizeof b, "up %luh %lum %lus", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60), (unsigned long)(s % 60)); add(b); }
    else if (c == "date") { struct tm tm; if (localTm(tm)) { char b[32]; snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec); add(b); } else add("time not set"); }
    else if (c == "reboot") { toast("Rebooting"); delay(200); ESP.restart(); }
    else add("unknown: " + c);
    nvLog(cmd.c_str());
  }
}

// ---------------------------------------------------------------- resource monitor
void appMonitor() {
  const int N = 120;
  static uint16_t hist[N]; int head = 0; bool logging = false; uint32_t last = 0;
  blockHeld();
  while (nvFrame()) {
    if (in.ok) { logging = !logging; toast(logging ? "Logging ON" : "Logging OFF"); }
    if (millis() - last > 1000) {
      last = millis();
      hist[head] = (uint16_t)(ESP.getFreeHeap() / 1024); head = (head + 1) % N;
      if (logging) {
        char b[80];
        snprintf(b, sizeof b, "heap=%uK psram=%uK cpu=%u bat=%d temp=%.1f",
                 (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getFreePsram() / 1024),
                 (unsigned)getCpuFrequencyMhz(), battPct(), temperatureRead());
        nvLog(b);
      }
    }
    uint16_t mn = 65535, mx = 0;
    for (int i = 0; i < N; i++) { if (i == 0 || hist[i] < mn) mn = hist[i]; if (i == 0 || hist[i] > mx) mx = hist[i]; }
    cls(); uiBar("Monitor");
    int y = 16;
    auto L = [&](const char *f, ...) { char b[48]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); txt(b, 4, y, C_TXT); y += 11; };
    L("Heap  %u K  min %u", (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMinFreeHeap() / 1024));
    L("PSRAM %u K", (unsigned)(ESP.getFreePsram() / 1024));
    L("CPU   %u MHz", (unsigned)getCpuFrequencyMhz());
    L("Temp  %.1f C", temperatureRead());
    L("Bat   %d %%", battPct());
    L("Up    %lu s", (unsigned long)(millis() / 1000));
    L("Logging: %s", logging ? "ON" : "off");
    int gx = 4, gy = 96, gw = SW - 8, gh = 26;
    sprite.drawRect(gx, gy, gw, gh, C_DIM);
    for (int i = 1; i < N; i++) {
      int i0 = (head + i - 1) % N, i1 = (head + i) % N;
      int x0 = gx + 1 + (i - 1) * (gw - 2) / (N - 1), x1 = gx + 1 + i * (gw - 2) / (N - 1);
      int y0 = gy + gh - 1 - (int)((hist[i0] - mn) * (gh - 3) / (uint32_t)max(1, mx - mn));
      int y1 = gy + gh - 1 - (int)((hist[i1] - mn) * (gh - 3) / (uint32_t)max(1, mx - mn));
      sprite.drawLine(x0, y0, x1, y1, C_ACC);
    }
    uiHint("ok toggle log");
    nvPresent();
  }
}

// ---------------------------------------------------------------- logs
void appLogs() {
  if (!needSD()) return;
  while (true) {
    File f = VFS().open("/nova/logs.txt");
    size_t sz = f ? f.size() : 0; if (f) f.close();
    std::vector<String> it = { "View", "Test entry", "Clear", String("size ") + fmtSize(sz) };
    int s = uiMenu("Logs", it);
    if (s < 0) return;
    if (s == 0) { if (sz) viewText("/nova/logs.txt", false); else toast("Empty"); }
    else if (s == 1) { nvLog("test entry from DeepNovaOS"); toast("Logged"); }
    else if (s == 2) { VFS().remove("/nova/logs.txt"); toast("Cleared"); }
  }
}

// ---------------------------------------------------------------- base64
void appBase64() {
  static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  auto enc = [&](const String &in) {
    String o; int n = in.length();
    for (int i = 0; i < n; i += 3) {
      uint32_t x = (uint8_t)in[i] << 16; int rem = n - i;
      if (rem > 1) x |= (uint8_t)in[i + 1] << 8;
      if (rem > 2) x |= (uint8_t)in[i + 2];
      o += T[(x >> 18) & 63]; o += T[(x >> 12) & 63];
      o += rem > 1 ? T[(x >> 6) & 63] : '='; o += rem > 2 ? T[x & 63] : '=';
    }
    return o;
  };
  auto dec = [&](const String &in) {
    auto idx = [](char c) -> int { if (c >= 'A' && c <= 'Z') return c - 'A'; if (c >= 'a' && c <= 'z') return c - 'a' + 26; if (c >= '0' && c <= '9') return c - '0' + 52; if (c == '+') return 62; if (c == '/') return 63; return -1; };
    String o; int buf = 0, bits = 0;
    for (size_t i = 0; i < in.length(); i++) { int v = idx(in[i]); if (v < 0) continue; buf = (buf << 6) | v; bits += 6; if (bits >= 8) { bits -= 8; o += (char)((buf >> bits) & 0xFF); } }
    return o;
  };
  String res;
  while (true) {
    std::vector<String> it = { "Encode text", "Decode text", "Save result", "Clear" };
    int s = uiMenu("Base64", it);
    if (s < 0) return;
    if (s == 0) { String in; if (keyboard("Text", in, 60)) { res = enc(in); toast("Encoded"); } }
    else if (s == 1) { String in; if (keyboard("Base64", in, 60)) { res = dec(in); toast("Decoded"); } }
    else if (s == 2) { if (res.length() && needSD()) { File f = VFS().open("/nova/base64.txt", FILE_WRITE); if (f) { f.print(res); f.close(); toast("Saved"); } } else toast("Nothing"); }
    else res = "";
    if (res.length()) {
      cls(); uiBar("Result");
      for (int i = 0; i * 26 < (int)res.length() && i < 9; i++) txt(res.substring(i * 26, i * 26 + 26).c_str(), 3, 16 + i * 12, C_ACC);
      uiHint("hold click to leave");
      nvPresent();
      blockHeld();
      while (nvFrame() && !in.ok) delay(10);
    }
  }
}

// ---------------------------------------------------------------- file search
void appFileSearch() {
  if (!needSD()) return;
  String q;
  if (!keyboard("Find name", q, 24) || !q.length()) return;
  q.toLowerCase();
  std::vector<String> hits;
  std::vector<String> dirs = { "" };
  int scanned = 0;
  while (!dirs.empty() && (int)hits.size() < 60 && scanned < 800) {
    String d = dirs.back(); dirs.pop_back();
    File dir = VFS().open(d.length() ? d : String("/"));
    if (!dir) continue;
    File f;
    while ((f = dir.openNextFile())) {
      scanned++;
      String nm = String(f.name());
      String full = (d.length() ? d : String("")) + "/" + nm;
      bool isDir = f.isDirectory(); f.close();
      if (isDir) { dirs.push_back(full); }
      else { String low = nm; low.toLowerCase(); if (low.indexOf(q) >= 0) hits.push_back(full); }
      if (scanned >= 800 || (int)hits.size() >= 60) break;
    }
    dir.close();
  }
  if (hits.empty()) { toast("No matches"); return; }
  std::vector<String> it;
  for (auto &h : hits) it.push_back(h);
  int s = uiMenu("Results", it);
  if (s < 0) return;
  String p = hits[s];
  if (hasExt(p, ".jpg") || hasExt(p, ".jpeg") || hasExt(p, ".png") || hasExt(p, ".bmp")) viewImage(p);
  else if (hasExt(p, ".ch8") || hasExt(p, ".c8")) chip8Run(p);
  else viewText(p, false);
}
