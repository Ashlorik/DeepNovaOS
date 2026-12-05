// NovaOS games and demos.
#pragma once

static bool tick(uint32_t &t, uint32_t ms) {
  uint32_t n = millis();
  if (n - t >= ms) { t = (n - t > ms * 4) ? n : t + ms; return true; }
  return false;
}
static bool gameOver(const char *key, int score) {
  int hs = prefs.getInt(key, 0);
  bool nb = score > hs;
  if (nb) { prefs.putInt(key, score); hs = score; }
  blockHeld();
  while (nvFrame()) {
    sprite.fillRoundRect(20, 34, 120, 58, 6, C_PANEL);
    sprite.drawRoundRect(20, 34, 120, 58, 6, C_ACC);
    txt("GAME OVER", SW / 2, 40, C_BAD, 1, lgfx::top_center);
    tf(SW / 2, 54, C_TXT, 1, lgfx::top_center, "score %d", score);
    tf(SW / 2, 66, nb ? C_OK : C_DIM, 1, lgfx::top_center, nb ? "NEW BEST!" : "best %d", hs);
    txt("ok = again", SW / 2, 78, C_DIM, 1, lgfx::top_center);
    nvPresent();
    if (in.ok) return true;
  }
  return false;
}
static void runGame(const char *key, int (*play)()) {
  curApp = key;
  while (true) { int s = play(); if (s < 0) return; if (!gameOver(key, s)) return; }
}

// ---------------------------------------------------------------- snake
static int playSnake() {
  const int GW = 20, GH = 14, CS = 8, OY = 14, MAXL = GW * GH;
  static uint8_t sx[MAXL], sy[MAXL];
  int len = 3, dx = 1, dy = 0, ndx = 1, ndy = 0, score = 0;
  for (int i = 0; i < len; i++) { sx[i] = 8 - i; sy[i] = 7; }
  int fx, fy;
  auto food = [&]() {
    bool ok;
    do { fx = esp_random() % GW; fy = esp_random() % GH; ok = true; for (int i = 0; i < len; i++) if (sx[i] == fx && sy[i] == fy) ok = false; } while (!ok);
  };
  food();
  uint32_t t = millis();
  blockHeld();
  while (nvFrame()) {
    if (in.up && dy == 0) { ndx = 0; ndy = -1; }
    if (in.down && dy == 0) { ndx = 0; ndy = 1; }
    if (in.left && dx == 0) { ndx = -1; ndy = 0; }
    if (in.right && dx == 0) { ndx = 1; ndy = 0; }
    if (tick(t, max(55, 130 - score * 3))) {
      dx = ndx; dy = ndy;
      int nx = (sx[0] + dx + GW) % GW, ny = (sy[0] + dy + GH) % GH;
      for (int i = 0; i < len - 1; i++) if (sx[i] == nx && sy[i] == ny) return score;
      bool eat = nx == fx && ny == fy;
      if (eat) len++;
      memmove(sx + 1, sx, len - 1); memmove(sy + 1, sy, len - 1);
      sx[0] = nx; sy[0] = ny;
      if (eat) { score++; food(); ledPulse(); }
    }
    cls(); uiBar("Snake");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    sprite.drawRect(0, OY - 1, SW, GH * CS + 2, C_PANEL);
    sprite.fillRoundRect(fx * CS + 1, OY + fy * CS + 1, CS - 2, CS - 2, 3, C_ACC2);
    for (int i = len - 1; i >= 0; i--) sprite.fillRoundRect(sx[i] * CS + 1, OY + sy[i] * CS + 1, CS - 2, CS - 2, 2, i ? C_ACC : C_TXT);
    nvPresent();
  }
  return -1;
}
void appSnake() { runGame("Snake", playSnake); }

// ---------------------------------------------------------------- tetris
static const uint16_t TET[7][4] = {
  { 0x0F00, 0x2222, 0x00F0, 0x4444 }, { 0x44C0, 0x8E00, 0x6440, 0x0E20 }, { 0x4460, 0x0E80, 0xC440, 0x2E00 },
  { 0xCC00, 0xCC00, 0xCC00, 0xCC00 }, { 0x06C0, 0x8C40, 0x6C00, 0x4620 }, { 0x0E40, 0x4C40, 0x4E00, 0x4640 }, { 0x0C60, 0x4C80, 0xC600, 0x2640 }
};
static int playTetris() {
  const int BW = 10, BH = 16, CS = 7, X0 = 8, Y0 = 14;
  static uint8_t b[BH][BW];
  memset(b, 0, sizeof b);
  uint16_t pal[8] = { 0, 0x07FF, 0x001F, 0xFD20, 0xFFE0, 0x07E0, 0xA01F, 0xF800 };
  int score = 0, lines = 0, px = 3, py = 0, rot = 0, pc = esp_random() % 7, nx = esp_random() % 7;
  auto fits = [&](int p, int r, int x, int y) {
    uint16_t m = TET[p][r]; int i = 0;
    for (uint16_t bit = 0x8000; bit; bit >>= 1, i++) if (m & bit) {
      int cx = x + i % 4, cy = y + i / 4;
      if (cx < 0 || cx >= BW || cy >= BH || (cy >= 0 && b[cy][cx])) return false;
    }
    return true;
  };
  uint32_t t = millis();
  blockHeld();
  if (!fits(pc, rot, px, py)) return 0;
  while (nvFrame()) {
    if (in.left && fits(pc, rot, px - 1, py)) px--;
    if (in.right && fits(pc, rot, px + 1, py)) px++;
    if (in.up) { int r = (rot + 1) % 4; if (fits(pc, r, px, py)) rot = r; else if (fits(pc, r, px - 1, py)) { rot = r; px--; } else if (fits(pc, r, px + 1, py)) { rot = r; px++; } }
    bool drop = in.ok;
    if (drop) { while (fits(pc, rot, px, py + 1)) { py++; score += 2; } }
    bool fall = in.hD ? tick(t, 40) : tick(t, max(80, 520 - lines * 12));
    if (fall || drop) {
      if (!drop && fits(pc, rot, px, py + 1)) py++;
      else {
        uint16_t m = TET[pc][rot]; int i = 0;
        for (uint16_t bit = 0x8000; bit; bit >>= 1, i++) if (m & bit) { int cy = py + i / 4; if (cy >= 0) b[cy][px + i % 4] = pc + 1; }
        int cl = 0;
        for (int y = BH - 1; y >= 0;) {
          bool full = true; for (int x = 0; x < BW; x++) if (!b[y][x]) full = false;
          if (full) { memmove(b[1], b[0], y * BW); memset(b[0], 0, BW); cl++; } else y--;
        }
        if (cl) { static const int pts[5] = { 0, 40, 100, 300, 1200 }; score += pts[cl] * (1 + lines / 10); lines += cl; ledPulse(); }
        pc = nx; nx = esp_random() % 7; px = 3; py = 0; rot = 0;
        if (!fits(pc, rot, px, py)) return score;
      }
    }
    cls(); uiBar("Tetris");
    sprite.drawRect(X0 - 1, Y0 - 1, BW * CS + 2, BH * CS + 2, C_ACC);
    for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) if (b[y][x]) sprite.fillRect(X0 + x * CS, Y0 + y * CS, CS - 1, CS - 1, pal[b[y][x]]);
    { uint16_t m = TET[pc][rot]; int i = 0; int gy = py; while (fits(pc, rot, px, gy + 1)) gy++;
      for (uint16_t bit = 0x8000; bit; bit >>= 1, i++) if (m & bit) {
        sprite.drawRect(X0 + (px + i % 4) * CS, Y0 + (gy + i / 4) * CS, CS - 1, CS - 1, C_DIM);
        if (py + i / 4 >= 0) sprite.fillRect(X0 + (px + i % 4) * CS, Y0 + (py + i / 4) * CS, CS - 1, CS - 1, pal[pc + 1]);
      } }
    txt("NEXT", 92, 18, C_DIM);
    { uint16_t m = TET[nx][0]; int i = 0; for (uint16_t bit = 0x8000; bit; bit >>= 1, i++) if (m & bit) sprite.fillRect(95 + (i % 4) * CS, 30 + (i / 4) * CS, CS - 1, CS - 1, pal[nx + 1]); }
    tf(92, 66, C_DIM, 1, lgfx::top_left, "SCORE"); tf(92, 76, C_ACC, 1, lgfx::top_left, "%d", score);
    tf(92, 92, C_DIM, 1, lgfx::top_left, "LINES"); tf(92, 102, C_ACC2, 1, lgfx::top_left, "%d", lines);
    nvPresent();
  }
  return -1;
}
void appTetris() { runGame("Tetris", playTetris); }

// ---------------------------------------------------------------- 2048
static int playG2048() {
  int g[4][4] = {}; int score = 0;
  auto add = [&]() { int e[16], n = 0; for (int i = 0; i < 16; i++) if (!g[i / 4][i % 4]) e[n++] = i; if (n) { int k = e[esp_random() % n]; g[k / 4][k % 4] = (esp_random() % 10) ? 2 : 4; } };
  auto slide = [&](int dir) {
    bool moved = false;
    for (int l = 0; l < 4; l++) {
      int line[4], n = 0;
      for (int i = 0; i < 4; i++) { int x = dir == 0 ? l : dir == 1 ? l : i, y = dir == 0 ? i : dir == 1 ? 3 - i : l; if (dir == 2) x = i; if (dir == 3) x = 3 - i; int v = g[y][x]; if (v) line[n++] = v; }
      int out[4] = {}, o = 0;
      for (int i = 0; i < n; i++) { if (i + 1 < n && line[i] == line[i + 1]) { out[o++] = line[i] * 2; score += line[i] * 2; i++; } else out[o++] = line[i]; }
      for (int i = 0; i < 4; i++) { int x = dir == 0 ? l : dir == 1 ? l : i, y = dir == 0 ? i : dir == 1 ? 3 - i : l; if (dir == 3) x = 3 - i; if (g[y][x] != out[i]) moved = true; g[y][x] = out[i]; }
    }
    return moved;
  };
  add(); add(); blockHeld();
  while (nvFrame()) {
    int d = in.up ? 0 : in.down ? 1 : in.left ? 2 : in.right ? 3 : -1;
    if (d >= 0 && slide(d)) {
      add(); bool can = false;
      for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { if (!g[y][x]) can = true; if (x < 3 && g[y][x] == g[y][x + 1]) can = true; if (y < 3 && g[y][x] == g[y + 1][x]) can = true; }
      if (!can) return score;
    }
    cls(); uiBar("2048");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
      int v = g[y][x], px = 24 + x * 29, py = 15 + y * 28, k = 0;
      for (int t = v; t > 1; t >>= 1) k++;
      uint16_t c = v ? lgfx::color565(40 + k * 18, 20 + (k % 3) * 40, 120 + (k % 4) * 30) : C_PANEL;
      sprite.fillRoundRect(px, py, 27, 26, 4, c);
      if (v) tf(px + 13, py + 13, C_TXT, v >= 1000 ? 1 : v >= 100 ? 1 : 2, lgfx::middle_center, "%d", v);
    }
    nvPresent();
  }
  return -1;
}
void appG2048() { runGame("2048", playG2048); }

// ---------------------------------------------------------------- breakout
static int playBreakout() {
  const int COLS = 10, ROWS = 5; bool br[ROWS][COLS]; memset(br, 1, sizeof br);
  float px = 66, bx = 80, by = 100, vx = 1.6f, vy = -1.8f; int lives = 3, score = 0, left = COLS * ROWS; bool stuck = true; const int PW = 28;
  uint32_t t = millis(); blockHeld();
  while (nvFrame()) {
    if (tick(t, 16)) {
      float sp = 3.0f;
      if (in.hL) px -= sp; if (in.hR) px += sp;
      px = constrain(px, 0, SW - PW);
      if (in.tx) px = constrain(px + in.tx * 0.004f, 0, SW - PW);
      if (stuck) { bx = px + PW / 2; by = 116; if (in.ok) { stuck = false; vx = 1.6f; vy = -1.9f; } }
      else {
        bx += vx; by += vy;
        if (bx < 2) { bx = 2; vx = -vx; } if (bx > SW - 2) { bx = SW - 2; vx = -vx; }
        if (by < 15) { by = 15; vy = -vy; }
        if (vy > 0 && by >= 117 && by <= 122 && bx >= px - 2 && bx <= px + PW + 2) { vy = -fabsf(vy); vx = ((bx - px) / PW - 0.5f) * 4.2f; ledPulse(); }
        if (by > SH) { if (--lives < 0) return score; stuck = true; }
        int cx = (int)(bx / 16), cy = (int)((by - 20) / 7);
        if (cy >= 0 && cy < ROWS && cx >= 0 && cx < COLS && br[cy][cx]) { br[cy][cx] = false; vy = -vy; score += 10; left--; ledPulse(); if (!left) { memset(br, 1, sizeof br); left = COLS * ROWS; stuck = true; lives = min(lives + 1, 5); } }
      }
    }
    cls(); uiBar("Breakout");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d  \x03%d", score, lives);
    for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) if (br[y][x]) sprite.fillRect(x * 16 + 1, 20 + y * 7, 14, 5, lgfx::color565(255 - y * 40, 40 + y * 45, 110 + y * 30));
    sprite.fillRoundRect((int)px, 119, PW, 4, 2, C_ACC2);
    sprite.fillCircle((int)bx, (int)by, 2, C_TXT);
    nvPresent();
  }
  return -1;
}
void appBreakout() { runGame("Breakout", playBreakout); }

// ---------------------------------------------------------------- pong
static int playPong() {
  float py = 54, ay = 54, bx = 80, by = 64, vx = 1.8f, vy = 1.1f; int ps = 0, as = 0; const int PH = 24;
  uint32_t t = millis(); blockHeld();
  while (nvFrame()) {
    if (tick(t, 16)) {
      if (in.hU) py -= 3; if (in.hD) py += 3; py += in.ty * 0.004f;
      py = constrain(py, 14, SH - PH);
      float tgt = by - PH / 2 + (vx > 0 ? 0 : 20 * sinf(millis() * 0.002f));
      ay += constrain(tgt - ay, -2.2f, 2.2f); ay = constrain(ay, 14, SH - PH);
      bx += vx; by += vy;
      if (by < 15 || by > SH - 2) vy = -vy;
      if (bx < 10 && bx > 4 && by >= py && by <= py + PH && vx < 0) { vx = -vx * 1.06f; vy = ((by - py) / PH - 0.5f) * 4; ledPulse(); }
      if (bx > SW - 10 && bx < SW - 4 && by >= ay && by <= ay + PH && vx > 0) { vx = -vx * 1.04f; vy = ((by - ay) / PH - 0.5f) * 4; }
      if (bx < 0) { as++; bx = 80; by = 64; vx = 1.8f; vy = 1.1f; }
      if (bx > SW) { ps++; bx = 80; by = 64; vx = -1.8f; vy = -1.1f; }
      if (as >= 7) return ps * 10;
      if (ps >= 7) return 100 + ps * 10 - as * 5;
    }
    cls(); uiBar("Pong");
    for (int y = 14; y < SH; y += 8) sprite.drawFastVLine(SW / 2, y, 4, C_PANEL);
    tf(SW / 2 - 16, 16, C_ACC, 2, lgfx::top_center, "%d", ps); tf(SW / 2 + 16, 16, C_ACC2, 2, lgfx::top_center, "%d", as);
    sprite.fillRect(4, (int)py, 4, PH, C_ACC); sprite.fillRect(SW - 8, (int)ay, 4, PH, C_ACC2);
    sprite.fillCircle((int)bx, (int)by, 2, C_TXT);
    nvPresent();
  }
  return -1;
}
void appPong() { runGame("Pong", playPong); }

// ---------------------------------------------------------------- flappy
static int playFlappy() {
  float y = 64, v = 0; int score = 0; float px[3] = { 180, 240, 300 }; int gy[3] = { 60, 80, 50 };
  uint32_t t = millis(); blockHeld();
  while (nvFrame()) {
    if (in.ok || in.up) { v = -2.6f; ledPulse(); }
    if (tick(t, 16)) {
      v += 0.17f; y += v;
      for (int i = 0; i < 3; i++) {
        px[i] -= 1.5f;
        if (px[i] < -16) { px[i] += 180; gy[i] = 36 + esp_random() % 62; score++; }
        if (px[i] < 46 && px[i] > 22 && (y < gy[i] - 20 || y > gy[i] + 20)) return score;
      }
      if (y < 13 || y > SH) return score;
    }
    cls(); uiBar("Flappy");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    for (int i = 0; i < 3; i++) { int x = (int)px[i]; sprite.fillRect(x, 13, 16, gy[i] - 20 - 13, C_OK); sprite.fillRect(x, gy[i] + 20, 16, SH - gy[i] - 20, C_OK); sprite.drawRect(x, 13, 16, gy[i] - 20 - 13, C_BG); sprite.drawRect(x, gy[i] + 20, 16, SH - gy[i] - 20, C_BG); }
    sprite.fillCircle(34, (int)y, 5, C_WARN); sprite.fillCircle(36, (int)y - 1, 1, C_BG);
    nvPresent();
  }
  return -1;
}
void appFlappy() { runGame("Flappy", playFlappy); }

// ---------------------------------------------------------------- lights out
void appLightsOut() {
  bool g[5][5]; int cx = 2, cy = 2, moves = 0;
  auto flip = [&](int x, int y) { if (x >= 0 && x < 5 && y >= 0 && y < 5) g[y][x] = !g[y][x]; };
  auto fresh = [&]() { memset(g, 0, sizeof g); for (int i = 0; i < 12; i++) { int x = esp_random() % 5, y = esp_random() % 5; flip(x, y); flip(x - 1, y); flip(x + 1, y); flip(x, y - 1); flip(x, y + 1); } moves = 0; };
  fresh(); blockHeld();
  while (nvFrame()) {
    if (in.left) cx = (cx + 4) % 5; if (in.right) cx = (cx + 1) % 5; if (in.up) cy = (cy + 4) % 5; if (in.down) cy = (cy + 1) % 5;
    if (in.ok) { flip(cx, cy); flip(cx - 1, cy); flip(cx + 1, cy); flip(cx, cy - 1); flip(cx, cy + 1); moves++; }
    int on = 0; for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) on += g[y][x];
    cls(); uiBar("Lights Out");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", moves);
    for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) {
      int px = 25 + x * 22, py = 16 + y * 22;
      sprite.fillRoundRect(px, py, 20, 20, 4, g[y][x] ? C_ACC : C_PANEL);
      if (x == cx && y == cy) sprite.drawRoundRect(px - 1, py - 1, 22, 22, 5, C_TXT);
    }
    nvPresent();
    if (!on) { toast("Solved!", 1200); fresh(); }
  }
}

// ---------------------------------------------------------------- simon
void appSimon() {
  uint8_t seq[40]; int n = 0, score = 0;
  uint16_t col[4] = { C_OK, C_BAD, C_WARN, 0x041F };
  auto draw = [&](int lit) {
    cls(); uiBar("Simon"); tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    int cxs[4] = { 80, 125, 80, 35 }, cys[4] = { 33, 72, 111, 72 };
    for (int i = 0; i < 4; i++) { sprite.fillCircle(cxs[i], cys[i], 14, i == lit ? col[i] : lgfx::color565(40, 40, 60)); sprite.drawCircle(cxs[i], cys[i], 14, col[i]); }
    nvPresent();
  };
  auto flash = [&](int i) { ledManual = true; ledManualVal = 255; draw(i); delay(300); ledManualVal = 0; draw(-1); delay(120); ledManual = false; };
  blockHeld();
  while (true) {
    if (n >= 40) n = 0;
    seq[n++] = esp_random() & 3;
    draw(-1); delay(500);
    for (int i = 0; i < n; i++) { if (!nvFrame()) return; flash(seq[i]); }
    for (int i = 0; i < n;) {
      if (!nvFrame()) return;
      int k = in.up ? 0 : in.right ? 1 : in.down ? 2 : in.left ? 3 : -1;
      draw(-1);
      if (k < 0) continue;
      flash(k);
      if (k != seq[i]) { toast("Wrong!", 800); if (!gameOver("Simon", score)) return; n = 0; score = 0; goto next; }
      i++;
    }
    score++;
  next:;
  }
}

// ---------------------------------------------------------------- demos
void demoCube() {
  static const float V[8][3] = { { -1, -1, -1 }, { 1, -1, -1 }, { 1, 1, -1 }, { -1, 1, -1 }, { -1, -1, 1 }, { 1, -1, 1 }, { 1, 1, 1 }, { -1, 1, 1 } };
  static const uint8_t E[12][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
  float ax = 0.4f, ay = 0.0f, sx = 0.02f, sy = 0.03f; bool autoSpin = true;
  while (nvFrame()) {
    if (in.ok) autoSpin = !autoSpin;
    if (in.hU) sx = -0.05f; else if (in.hD) sx = 0.05f; else if (autoSpin) sx = 0.02f; else sx = 0;
    if (in.hL) sy = -0.05f; else if (in.hR) sy = 0.05f; else if (autoSpin) sy = 0.03f; else sy = 0;
    ax += sx; ay += sy;
    float p[8][2];
    for (int i = 0; i < 8; i++) {
      float x = V[i][0], y = V[i][1], z = V[i][2];
      float y1 = y * cosf(ax) - z * sinf(ax), z1 = y * sinf(ax) + z * cosf(ax);
      float x2 = x * cosf(ay) + z1 * sinf(ay), z2 = -x * sinf(ay) + z1 * cosf(ay);
      float s = 150 / (z2 + 4.2f);
      p[i][0] = SW / 2 + x2 * s; p[i][1] = SH / 2 + 4 + y1 * s;
    }
    cls(); uiBar("Cube");
    for (int i = 0; i < 12; i++) sprite.drawLine(p[E[i][0]][0], p[E[i][0]][1], p[E[i][1]][0], p[E[i][1]][1], i < 8 ? C_ACC : C_ACC2);
    nvPresent();
  }
}

void demoPlasma() {
  static int8_t S[256]; for (int i = 0; i < 256; i++) S[i] = sinf(i * PI / 128) * 127;
  uint32_t f = 0;
  while (nvFrame()) {
    f += 3;
    for (int y = 0; y < SH / 2; y++) for (int x = 0; x < SW / 2; x++) {
      int v = S[(x * 6 + f) & 255] + S[(y * 7 + f * 2) & 255] + S[((x + y) * 4 + f) & 255];
      uint8_t h = (v >> 2) + 128;
      uint16_t c = lgfx::color565((S[(h * 2) & 255] >> 1) + 127 > 40 ? (S[(h * 2) & 255] >> 1) + 127 : 40, (S[(h * 2 + 85) & 255] >> 1) + 90, (S[(h * 2 + 170) & 255] >> 1) + 127);
      sprite.fillRect(x * 2, y * 2, 2, 2, c);
    }
    nvPresent();
  }
}

void demoMatrix() {
  const int N = SW / 6; int hd[N], sp[N]; for (int i = 0; i < N; i++) { hd[i] = -(int)(esp_random() % 20); sp[i] = 1 + esp_random() % 3; }
  uint32_t t = millis(); sprite.fillScreen(0);
  while (nvFrame()) {
    if (tick(t, 60)) {
      sprite.fillRect(0, 0, SW, SH, lgfx::color565(0, 0, 0));
      for (int i = 0; i < N; i++) {
        hd[i] += sp[i] > 1 ? 1 : (millis() / 60) & 1;
        if (hd[i] * 8 > SH + 80) { hd[i] = -(int)(esp_random() % 12); sp[i] = 1 + esp_random() % 3; }
        for (int k = 0; k < 10; k++) {
          int y = (hd[i] - k) * 8; if (y < 0 || y > SH) continue;
          char c[2] = { (char)(33 + esp_random() % 90), 0 };
          uint8_t g = k == 0 ? 255 : 200 - k * 20;
          txt(c, i * 6, y, lgfx::color565(k == 0 ? 200 : 0, g, k == 0 ? 200 : 40));
        }
      }
      nvPresent();
    }
  }
}

void demoLife() {
  const int W = 40, H = 32; static uint8_t a[H][W], b[H][W];
  auto rnd = [&]() { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) a[y][x] = (esp_random() % 4) == 0; };
  rnd(); uint32_t t = millis(); int gen = 0;
  while (nvFrame()) {
    if (in.ok) rnd();
    if (tick(t, 90)) {
      for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int n = 0; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (dx || dy) n += a[(y + dy + H) % H][(x + dx + W) % W];
        b[y][x] = a[y][x] ? (n == 2 || n == 3) : n == 3;
      }
      memcpy(a, b, sizeof a); gen++;
      cls();
      for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (a[y][x]) sprite.fillRect(x * 4, y * 4, 3, 3, (x + y + gen / 4) & 1 ? C_ACC : C_ACC2);
      tf(2, 2, C_DIM, 1, lgfx::top_left, "gen %d", gen);
      nvPresent();
    }
  }
}

void demoStars() {
  float sx[70], sy[70], sz[70];
  auto nw = [&](int i) { sx[i] = (int)(esp_random() % 200) - 100; sy[i] = (int)(esp_random() % 160) - 80; sz[i] = 20 + esp_random() % 80; };
  for (int i = 0; i < 70; i++) nw(i);
  float spd = 1.5f;
  while (nvFrame()) {
    if (in.up) spd = min(6.0f, spd + 0.5f); if (in.down) spd = max(0.3f, spd - 0.5f);
    cls();
    for (int i = 0; i < 70; i++) {
      sz[i] -= spd; if (sz[i] < 1) nw(i), sz[i] = 100;
      int x = SW / 2 + sx[i] * 60 / sz[i], y = SH / 2 + sy[i] * 60 / sz[i];
      if (x < 0 || x >= SW || y < 0 || y >= SH) { nw(i); sz[i] = 100; continue; }
      uint8_t g = 255 - sz[i] * 2.2f; sprite.fillRect(x, y, sz[i] < 40 ? 2 : 1, sz[i] < 40 ? 2 : 1, lgfx::color565(g, g, 255));
    }
    nvPresent();
  }
}
