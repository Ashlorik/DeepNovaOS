// DeepNovaOS extra games: minesweeper, sokoban, asteroids, invaders, frogger,
// dino, memory, connect4, maze, tron, whack-a-mole. Included from NovaOS.ino.
#pragma once

// ---------------------------------------------------------------- minesweeper
static int playMines() {
  const int MW = 10, MH = 8, MN = 12, CS = 15, CH = 13, X0 = 5, Y0 = 15;
  static int8_t mine[MH][MW];
  static uint8_t opened[MH][MW];
  static uint8_t skx[MW * MH], sky[MW * MH];
  memset(mine, 0, sizeof mine); memset(opened, 0, sizeof opened);
  for (int i = 0; i < MN;) { int x = esp_random() % MW, y = esp_random() % MH; if (mine[y][x] != -1) { mine[y][x] = -1; i++; } }
  for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
    if (mine[y][x] == -1) continue;
    int c = 0;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int a = x + dx, b = y + dy; if (a >= 0 && a < MW && b >= 0 && b < MH && mine[b][a] == -1) c++; }
    mine[y][x] = (int8_t)c;
  }
  int cx = MW / 2, cy = MH / 2, open = 0, dead = 0;
  auto dig = [&](int sx, int sy) {
    int sp = 0; skx[sp] = (uint8_t)sx; sky[sp] = (uint8_t)sy; sp++;
    while (sp > 0) {
      sp--; int x = skx[sp], y = sky[sp];
      if (x < 0 || x >= MW || y < 0 || y >= MH || opened[y][x]) continue;
      if (mine[y][x] == -1) { dead = 1; opened[y][x] = 1; continue; }
      opened[y][x] = 1; open++;
      if (mine[y][x] == 0)
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
          int a = x + dx, b = y + dy;
          if (a >= 0 && a < MW && b >= 0 && b < MH && !opened[b][a] && sp < MW * MH - 1) { skx[sp] = (uint8_t)a; sky[sp] = (uint8_t)b; sp++; }
        }
    }
  };
  static const uint16_t numc[9] = { 0, 0x001F, 0x07E0, 0xF800, 0x780F, 0xFD20, 0x07FF, 0xFFFF, 0x8410 };
  blockHeld();
  while (nvFrame()) {
    if (in.left) cx = (cx + MW - 1) % MW;
    if (in.right) cx = (cx + 1) % MW;
    if (in.up) cy = (cy + MH - 1) % MH;
    if (in.down) cy = (cy + 1) % MH;
    if (in.ok && !opened[cy][cx] && !dead) dig(cx, cy);
    cls(); uiBar("Mines");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d/%d", open, MW * MH - MN);
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
      int px = X0 + x * CS, py = Y0 + y * CH;
      if (opened[y][x]) {
        sprite.fillRect(px, py, CS - 1, CH - 1, C_PANEL);
        int v = mine[y][x];
        if (v == -1) sprite.fillCircle(px + CS / 2, py + CH / 2, 4, C_BAD);
        else if (v > 0) tf(px + CS / 2, py + CH / 2, numc[v], 1, lgfx::middle_center, "%d", v);
      } else {
        sprite.fillRect(px, py, CS - 1, CH - 1, lgfx::color565(60, 50, 100));
        sprite.drawRect(px, py, CS - 1, CH - 1, C_DIM);
      }
      if (x == cx && y == cy) sprite.drawRect(px - 1, py - 1, CS + 1, CH + 1, C_ACC);
    }
    if (dead) { toast("BOOM!", 1100); return 0; }
    if (open >= MW * MH - MN) { toast("Cleared!", 1100); return open; }
    nvPresent();
  }
  return -1;
}
void appMines() { runGame("Mines", playMines); }

// ---------------------------------------------------------------- sokoban
void appSokoban() {
  const int LW = 12, LH = 8, CS = 15, CH = 14, X0 = 12, Y0 = 16;
  static const char *LV[3][LH] = {
    { "#######", "#     #", "#  @$.#", "#     #", "#######", "", "", "" },
    { "#######", "# . . #", "# $ $ #", "#  @  #", "#######", "", "", "" },
    { "#########", "# . . . #", "# $ $ $ #", "#   @   #", "#########", "", "", "" }
  };
  static char g[LH][LW];
  int lvl = 0, step = 0;
  auto load = [&]() {
    memset(g, ' ', sizeof g);
    for (int y = 0; y < LH; y++) { const char *r = LV[lvl][y]; for (int x = 0; x < LW && r[x]; x++) g[y][x] = r[x]; }
    step = 0;
  };
  auto solved = [&]() {
    for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++) if (g[y][x] == '.') return false;
    return true;
  };
  load(); blockHeld();
  while (nvFrame()) {
    int dx = in.left ? -1 : in.right ? 1 : 0, dy = in.up ? -1 : in.down ? 1 : 0;
    if (dx || dy) {
      int px = -1, py = -1;
      for (int y = 0; y < LH; y++) { for (int x = 0; x < LW; x++) if (g[y][x] == '@' || g[y][x] == '+') { px = x; py = y; break; } if (px >= 0) break; }
      int nx = px + dx, ny = py + dy;
      if (px >= 0 && nx >= 0 && nx < LW && ny >= 0 && ny < LH) {
        char dest = g[ny][nx];
        if (dest == '$' || dest == '*') {
          int bx = nx + dx, by = ny + dy;
          char bn = (bx >= 0 && bx < LW && by >= 0 && by < LH) ? g[by][bx] : '#';
          if (bn != '#' && bn != '$' && bn != '*') {
            g[by][bx] = (bn == '.') ? '*' : '$';
            g[ny][nx] = (dest == '*') ? '+' : '@';
            g[py][px] = (g[py][px] == '+') ? '.' : ' ';
            step++;
          }
        } else if (dest != '#') {
          g[ny][nx] = (dest == '.') ? '+' : '@';
          g[py][px] = (g[py][px] == '+') ? '.' : ' ';
          step++;
        }
      }
    }
    if (in.ok) { load(); toast("Restart"); }
    cls(); uiBar("Sokoban");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "L%d  %d", lvl + 1, step);
    for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++) {
      int px = X0 + x * CS, py = Y0 + y * CH; char c = g[y][x];
      if (c == '#') sprite.fillRect(px, py, CS - 1, CH - 1, lgfx::color565(70, 60, 110));
      else if (c == '.') { sprite.fillRect(px, py, CS - 1, CH - 1, C_BG); sprite.drawRect(px + 4, py + 4, CS - 9, CH - 9, C_OK); }
      else sprite.fillRect(px, py, CS - 1, CH - 1, lgfx::color565(28, 24, 48));
      if (c == '$') sprite.fillRoundRect(px + 2, py + 2, CS - 5, CH - 5, 3, C_WARN);
      else if (c == '*') { sprite.fillRoundRect(px + 2, py + 2, CS - 5, CH - 5, 3, C_OK); }
      else if (c == '@' || c == '+') { sprite.fillCircle(px + CS / 2, py + CH / 2, 5, C_ACC); if (c == '+') sprite.drawCircle(px + CS / 2, py + CH / 2, 6, C_OK); }
    }
    uiHint("ok restart");
    if (solved()) {
      if (lvl < 2) { toast("Level clear!", 1100); lvl++; load(); }
      else { toast("All solved!", 1300); return; }
    }
    nvPresent();
  }
}

// ---------------------------------------------------------------- asteroids
static int playAsteroids() {
  const int MAXA = 7, MAXB = 5;
  static float ax[MAXA], ay[MAXA], avx[MAXA], avy[MAXA], ar[MAXA];
  float bx[MAXB], by[MAXB], bvx[MAXB], bvy[MAXB];
  float px = 80, py = 70, pvx = 0, pvy = 0, ang = -1.5708f;
  int lives = 3, score = 0, nb = 0;
  auto spawn = [&](int i) {
    int e = esp_random() % 4;
    if (e == 0) { ax[i] = 0; ay[i] = esp_random() % SH; } else if (e == 1) { ax[i] = SW; ay[i] = esp_random() % SH; }
    else if (e == 2) { ax[i] = esp_random() % SW; ay[i] = 14; } else { ax[i] = esp_random() % SW; ay[i] = SH; }
    float sp = 0.4f + (esp_random() % 100) / 160.0f;
    float a = (esp_random() % 628) / 100.0f;
    avx[i] = cosf(a) * sp; avy[i] = sinf(a) * sp;
    ar[i] = 5 + esp_random() % 8;
  };
  for (int i = 0; i < MAXA; i++) spawn(i);
  uint32_t t = millis(); blockHeld();
  while (nvFrame()) {
    if (in.hL) ang -= 0.08f;
    if (in.hR) ang += 0.08f;
    if (in.hU) { pvx += cosf(ang) * 0.12f; pvy += sinf(ang) * 0.12f; }
    if (in.ok && nb < MAXB) { bx[nb] = px + cosf(ang) * 5; by[nb] = py + sinf(ang) * 5; bvx[nb] = cosf(ang) * 4.2f; bvy[nb] = sinf(ang) * 4.2f; nb++; ledPulse(); }
    if (tick(t, 16)) {
      pvx *= 0.985f; pvy *= 0.985f; px += pvx; py += pvy;
      if (px < 0) px += SW; if (px > SW) px -= SW; if (py < 12) py += SH; if (py > SH) py -= SH;
      for (int i = 0; i < MAXA; i++) { ax[i] += avx[i]; ay[i] += avy[i]; if (ax[i] < -14) ax[i] = SW + 14; if (ax[i] > SW + 14) ax[i] = -14; if (ay[i] < 0) ay[i] = SH; if (ay[i] > SH) ay[i] = 12; }
      for (int i = 0; i < nb; i++) {
        bx[i] += bvx[i]; by[i] += bvy[i];
        if (bx[i] < 0 || bx[i] > SW || by[i] < 12 || by[i] > SH) { bx[i] = bx[nb - 1]; by[i] = by[nb - 1]; bvx[i] = bvx[nb - 1]; bvy[i] = bvy[nb - 1]; nb--; i--; continue; }
        for (int j = 0; j < MAXA; j++) {
          float dx = bx[i] - ax[j], dy = by[i] - ay[j];
          if (dx * dx + dy * dy < ar[j] * ar[j]) { score += 10; spawn(j); ledPulse(); bx[i] = bx[nb - 1]; by[i] = by[nb - 1]; bvx[i] = bvx[nb - 1]; bvy[i] = bvy[nb - 1]; nb--; i--; break; }
        }
      }
      for (int j = 0; j < MAXA; j++) { float dx = px - ax[j], dy = py - ay[j]; if (dx * dx + dy * dy < (ar[j] + 3) * (ar[j] + 3)) { if (--lives < 0) return score; px = 80; py = 70; pvx = pvy = 0; spawn(j); } }
    }
    cls(); uiBar("Asteroids");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    for (int i = 0; i < MAXA; i++) sprite.drawCircle((int)ax[i], (int)ay[i], (int)ar[i], C_DIM);
    for (int i = 0; i < nb; i++) sprite.fillRect((int)bx[i] - 1, (int)by[i] - 1, 2, 2, C_TXT);
    sprite.drawLine(px + cosf(ang) * 6, py + sinf(ang) * 6, px - cosf(ang) * 4 + sinf(ang) * 4, py - sinf(ang) * 4 - cosf(ang) * 4, C_ACC);
    sprite.drawLine(px + cosf(ang) * 6, py + sinf(ang) * 6, px - cosf(ang) * 4 - sinf(ang) * 4, py - sinf(ang) * 4 + cosf(ang) * 4, C_ACC);
    for (int i = 0; i < lives; i++) sprite.fillCircle(6 + i * 8, SH - 4, 2, C_OK);
    nvPresent();
  }
  return -1;
}
void appAsteroids() { runGame("Asteroids", playAsteroids); }

// ---------------------------------------------------------------- invaders
static int playInvaders() {
  const int COLS = 6, ROWS = 4, GX = 20, GY = 15, X0 = 20;
  int Y0 = 20;
  static bool al[ROWS][COLS];
  memset(al, 1, sizeof al);
  float ox = 0, dir = 1, px = 74, by = -1, bx = 0, eby = -1, ebx = 0, edir = 0;
  int score = 0, lives = 3, left = COLS * ROWS;
  uint32_t t = millis(), et = 0;
  blockHeld();
  while (nvFrame()) {
    if (in.hL) px -= 2.2f;
    if (in.hR) px += 2.2f;
    px = constrain(px, 2, SW - 16);
    if (in.ok && by < 0) { by = 106; bx = px + 7; ledPulse(); }
    if (tick(t, 16)) {
      ox += dir * (0.25f + (COLS * ROWS - left) * 0.03f);
      if (ox > 12 || ox < -12) { dir = -dir; ox += dir * 4; Y0 += 4; }
      if (by > 0) { by -= 4; if (by < 14) { by = -1; } }
      for (int y = 0; y < ROWS && by > 0; y++) for (int x = 0; x < COLS; x++) if (al[y][x]) {
        float axp = X0 + x * GX + ox, ayp = Y0 + y * GY;
        if (bx > axp && bx < axp + 12 && by < ayp + 10 && by > ayp) { al[y][x] = false; by = -1; score += 10; left--; ledPulse(); }
      }
      if (by > 0 && by < 16) by = -1;
      if (et == 0) et = millis() + 700 + esp_random() % 900;
      if (millis() > et && eby < 0 && left) { eby = Y0; ebx = X0 + (esp_random() % COLS) * GX + ox + 6; edir = 0; et = millis() + 700 + esp_random() % 1100; }
      if (eby > 0) { eby += 3.4f; if (eby > SH) { eby = -1; } }
      if (eby > 0 && eby > 104 && eby < 122 && ebx > px && ebx < px + 16) { if (--lives < 0) return score; eby = -1; px = 74; }
      if (left == 0) return score + lives * 20;
      if (Y0 > 92) return score;
    }
    cls(); uiBar("Invaders");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) if (al[y][x]) {
      int axp = (int)(X0 + x * GX + ox), ayp = (int)(Y0 + y * GY);
      uint16_t c = (y & 1) ? C_ACC : C_ACC2;
      sprite.fillRect(axp, ayp, 12, 6, c);
      sprite.fillRect(axp + 2, ayp + 6, 3, 3, c);
      sprite.fillRect(axp + 7, ayp + 6, 3, 3, c);
    }
    sprite.fillRect((int)px, 106, 16, 6, C_OK);
    sprite.fillTriangle((int)px + 8, 106, (int)px + 4, 112, (int)px + 12, 112, C_OK);
    if (by > 0) sprite.fillRect((int)bx, (int)by, 2, 5, C_TXT);
    if (eby > 0) sprite.fillRect((int)ebx, (int)eby, 2, 5, C_BAD);
    for (int i = 0; i < lives; i++) sprite.fillCircle(6 + i * 8, SH - 4, 2, C_WARN);
    nvPresent();
  }
  return -1;
}
void appInvaders() { runGame("Invaders", playInvaders); }

// ---------------------------------------------------------------- frogger
static int playFrogger() {
  const int CS = 16, COLS = 10;
  struct Obj { float x; float w; float v; };
  static Obj lane[8][5]; static int nl[8];
  auto refill = [&](int y) {
    nl[y] = 0; float x = 0;
    while (x < SW + 40 && nl[y] < 5) {
      uint8_t w = (y <= 3) ? (2 + esp_random() % 3) : (1 + esp_random() % 2);
      lane[y][nl[y]] = { x, (float)(w * CS), (y <= 3 ? 0.5f : 1.0f) + (esp_random() % 60) / 100.0f };
      if (y >= 5) lane[y][nl[y]].v = -lane[y][nl[y]].v;
      x += w * CS + 30 + esp_random() % 60;
      nl[y]++;
    }
  };
  for (int y = 0; y < 8; y++) { nl[y] = 0; if (y == 1 || y == 2 || y == 3 || y >= 5) refill(y); }
  float fx = 72; int fy = 7, lives = 3, score = 0;
  uint32_t t = millis(); blockHeld();
  while (nvFrame()) {
    if (in.up) fy = max(0, fy - 1);
    if (in.down) fy = min(7, fy + 1);
    if (in.left) fx -= CS;
    if (in.right) fx += CS;
    fx = constrain(fx, 0, SW - CS);
    if (tick(t, 16)) {
      for (int y = 0; y < 8; y++) {
        for (int i = 0; i < nl[y]; i++) {
          lane[y][i].x += lane[y][i].v;
          if (lane[y][i].x > SW + 30) lane[y][i].x = -lane[y][i].w - 20;
          if (lane[y][i].x < -lane[y][i].w - 30) lane[y][i].x = SW + 20;
        }
      }
      bool onLog = false;
      if (fy >= 1 && fy <= 3) {
        for (int i = 0; i < nl[fy]; i++) if (fx + CS / 2 > lane[fy][i].x && fx + CS / 2 < lane[fy][i].x + lane[fy][i].w) { onLog = true; fx += lane[fy][i].v; break; }
        fx = constrain(fx, 0, SW - CS);
        if (!onLog) { if (--lives < 0) return score; fx = 72; fy = 7; }
      }
      if (fy >= 5 && fy <= 7) {
        for (int i = 0; i < nl[fy]; i++) if (fx + CS / 2 > lane[fy][i].x && fx + CS / 2 < lane[fy][i].x + lane[fy][i].w) { if (--lives < 0) return score; fx = 72; fy = 7; break; }
      }
      if (fy == 0) { score += 10; fx = 72; fy = 7; for (int y = 5; y <= 7; y++) refill(y); ledPulse(); }
    }
    cls(); uiBar("Frogger");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    auto Y = [&](int y) { return 14 + y * 13; };
    sprite.fillRect(0, Y(0), SW, 13, lgfx::color565(0, 60, 20));
    for (int y = 1; y <= 3; y++) sprite.fillRect(0, Y(y), SW, 13, lgfx::color565(0, 20, 70));
    sprite.fillRect(0, Y(4), SW, 13, lgfx::color565(50, 45, 20));
    for (int y = 5; y <= 7; y++) sprite.fillRect(0, Y(y), SW, 13, lgfx::color565(30, 30, 34));
    for (int y = 0; y < 8; y++) for (int i = 0; i < nl[y]; i++) {
      uint16_t c = (y <= 3) ? lgfx::color565(120, 80, 30) : lgfx::color565(180, 40, 40);
      sprite.fillRoundRect((int)lane[y][i].x, Y(y) + 1, (int)lane[y][i].w, 11, 3, c);
    }
    sprite.fillCircle((int)fx + CS / 2, Y(fy) + 6, 6, C_OK);
    sprite.fillCircle((int)fx + CS / 2 - 2, Y(fy) + 4, 1, C_BG);
    sprite.fillCircle((int)fx + CS / 2 + 2, Y(fy) + 4, 1, C_BG);
    for (int i = 0; i < lives; i++) sprite.fillCircle(SW - 6 - i * 8, SH - 4, 2, C_WARN);
    nvPresent();
  }
  return -1;
}
void appFrogger() { runGame("Frogger", playFrogger); }

// ---------------------------------------------------------------- dino run
static int playDino() {
  float y = 96, vy = 0; float obs[3] = { 180, 320, 460 };
  int score = 0; float spd = 2.0f;
  uint32_t t = millis(); blockHeld();
  while (nvFrame()) {
    if ((in.ok || in.up) && y >= 95) { vy = -4.7f; ledPulse(); }
    if (tick(t, 16)) {
      vy += 0.34f; y += vy; if (y > 96) { y = 96; vy = 0; }
      spd += 0.0006f;
      for (int i = 0; i < 3; i++) {
        obs[i] -= spd;
        if (obs[i] < -20) { obs[i] += 150 + esp_random() % 130; score++; }
        if (obs[i] < 42 && obs[i] > 12 && y > 86) return score;
      }
    }
    cls(); uiBar("Dino");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    sprite.drawFastHLine(0, 110, SW, C_DIM);
    for (int i = 0; i < 3; i++) { int x = (int)obs[i]; sprite.fillRect(x, 96, 11, 14, C_OK); sprite.fillRect(x + 3, 90, 5, 6, C_OK); }
    sprite.fillRect(28, (int)y, 12, 12, C_TXT);
    sprite.fillRect(30, (int)y + 3, 3, 3, C_BG);
    nvPresent();
  }
  return -1;
}
void appDino() { runGame("Dino", playDino); }

// ---------------------------------------------------------------- memory match
void appMemory() {
  const int R = 4, C = 4, N = 8, CS = 30, X0 = 20, Y0 = 18;
  static uint8_t val[C * R], shown[C * R];
  auto reset = [&]() {
    for (int i = 0; i < N; i++) { val[i * 2] = i; val[i * 2 + 1] = i; }
    for (int i = C * R - 1; i > 0; i--) { int j = esp_random() % (i + 1); uint8_t x = val[i]; val[i] = val[j]; val[j] = x; }
    memset(shown, 0, sizeof shown);
  };
  static const uint16_t pal[8] = { 0xF800, 0x07E0, 0x001F, 0xFFE0, 0x07FF, 0xF81F, 0xFD20, 0xA01F };
  reset();
  int cx = 0, cy = 0, first = -1, moves = 0, done = 0; uint32_t waitT = 0; bool waiting = false;
  blockHeld();
  while (nvFrame()) {
    if (in.left) cx = (cx + C - 1) % C;
    if (in.right) cx = (cx + 1) % C;
    if (in.up) cy = (cy + R - 1) % R;
    if (in.down) cy = (cy + 1) % R;
    int k = cy * C + cx;
    if (in.ok && !shown[k] && !waiting) {
      shown[k] = 1; ledPulse();
      if (first < 0) first = k;
      else {
        moves++;
        if (val[k] == val[first]) { done += 2; first = -1; }
        else { waiting = true; waitT = millis() + 700; }
      }
    }
    if (waiting && millis() > waitT) { shown[first] = 0; shown[k] = 0; waiting = false; first = -1; }
    if (in.hD && in.hU) reset();
    cls(); uiBar("Memory");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", moves);
    for (int r = 0; r < R; r++) for (int c = 0; c < C; c++) {
      int i = r * C + c, px = X0 + c * CS, py = Y0 + r * CS;
      if (shown[i]) sprite.fillRoundRect(px, py, CS - 2, CS - 2, 5, pal[val[i]]);
      else sprite.fillRoundRect(px, py, CS - 2, CS - 2, 5, (i & 1) ? C_PANEL : lgfx::color565(40, 32, 72));
      if (c == cx && r == cy) sprite.drawRoundRect(px - 1, py - 1, CS, CS, 6, C_ACC);
    }
    if (done == C * R) { toast("Solved!", 1200); reset(); moves = 0; done = 0; first = -1; }
    nvPresent();
  }
}

// ---------------------------------------------------------------- connect four
static int playConnect4() {
  const int C = 7, R = 6, CW = 20, CH = 17, X0 = 10, Y0 = 18;
  static uint8_t g[R][C];
  memset(g, 0, sizeof g);
  auto drop = [&](int col, uint8_t who) { for (int y = R - 1; y >= 0; y--) if (!g[y][col]) { g[y][col] = who; return y; } return -1; };
  auto wins = [&](uint8_t who) {
    for (int y = 0; y < R; y++) for (int x = 0; x < C; x++) {
      if (g[y][x] != who) continue;
      if (x + 3 < C && g[y][x + 1] == who && g[y][x + 2] == who && g[y][x + 3] == who) return true;
      if (y + 3 < R && g[y + 1][x] == who && g[y + 2][x] == who && g[y + 3][x] == who) return true;
      if (x + 3 < C && y + 3 < R && g[y + 1][x + 1] == who && g[y + 2][x + 2] == who && g[y + 3][x + 3] == who) return true;
      if (x - 3 >= 0 && y + 3 < R && g[y + 1][x - 1] == who && g[y + 2][x - 2] == who && g[y + 3][x - 3] == who) return true;
    }
    return false;
  };
  auto ai = [&]() {
    for (int c = 0; c < C; c++) { int y = drop(c, 2); if (y >= 0) { bool w = wins(2); g[y][c] = 0; if (w) return c; } }
    for (int c = 0; c < C; c++) { int y = drop(c, 1); if (y >= 0) { bool w = wins(1); g[y][c] = 0; if (w) return c; } }
    for (int d = 0; d < C; d++) { int c = (d & 1) ? (C / 2 + (d + 1) / 2) : (C / 2 - d / 2); if (g[0][c] == 0) return c; }
    return 0;
  };
  int col = 3, result = -1; uint32_t aiT = 0; bool thinking = false;
  blockHeld();
  while (nvFrame()) {
    if (in.left) col = (col + C - 1) % C;
    if (in.right) col = (col + 1) % C;
    if (in.ok && !thinking) {
      int y = drop(col, 1);
      if (y >= 0) { ledPulse(); if (wins(1)) result = 1; else if (g[0][0] && g[0][1] && g[0][2] && g[0][3] && g[0][4] && g[0][5] && g[0][6]) result = 0; else { thinking = true; aiT = millis() + 350; } }
    }
    if (thinking && millis() > aiT) { int c = ai(); drop(c, 2); if (wins(2)) result = 2; thinking = false; }
    cls(); uiBar("Connect 4");
    for (int y = 0; y < R; y++) for (int x = 0; x < C; x++) {
      int px = X0 + x * CW, py = Y0 + y * CH;
      sprite.fillRect(px, py, CW, CH, lgfx::color565(20, 30, 90));
      uint16_t c = g[y][x] == 1 ? C_BAD : g[y][x] == 2 ? C_WARN : C_BG;
      sprite.fillCircle(px + CW / 2, py + CH / 2, 7, c);
    }
    sprite.fillRect(X0 + col * CW + 2, 14, CW - 4, 3, C_ACC);
    if (result >= 0) { toast(result == 1 ? "You win!" : result == 2 ? "CPU wins" : "Draw", 1400); return result == 1 ? 100 : result == 0 ? 40 : 0; }
    if (thinking) uiHint("cpu thinking...");
    nvPresent();
  }
  return -1;
}
void appConnect4() { runGame("Connect 4", playConnect4); }

// ---------------------------------------------------------------- maze
void appMaze() {
  const int W = 20, H = 12, CS = 8;
  static uint8_t vw[H][W + 1], hw[H + 1][W];
  static uint8_t vis[H][W];
  static int st[W * H];
  int steps = 0, px = 0, py = 0;
  auto gen = [&]() {
    memset(vw, 1, sizeof vw); memset(hw, 1, sizeof hw); memset(vis, 0, sizeof vis);
    int sp = 0, x = 0, y = 0; vis[0][0] = 1; st[sp++] = 0;
    while (sp > 0) {
      int cur = st[sp - 1]; x = cur % W; y = cur / W;
      int opts[4], n = 0;
      if (x > 0 && !vis[y][x - 1]) opts[n++] = 0;
      if (x < W - 1 && !vis[y][x + 1]) opts[n++] = 1;
      if (y > 0 && !vis[y - 1][x]) opts[n++] = 2;
      if (y < H - 1 && !vis[y + 1][x]) opts[n++] = 3;
      if (!n) { sp--; continue; }
      int d = opts[esp_random() % n];
      if (d == 0) { vw[y][x] = 0; x--; } else if (d == 1) { vw[y][x + 1] = 0; x++; }
      else if (d == 2) { hw[y][x] = 0; y--; } else { hw[y + 1][x] = 0; y++; }
      vis[y][x] = 1; st[sp++] = y * W + x;
    }
  };
  gen(); px = 0; py = 0; blockHeld();
  while (nvFrame()) {
    if (in.left && px > 0 && !vw[py][px]) { px--; steps++; }
    if (in.right && px < W - 1 && !vw[py][px + 1]) { px++; steps++; }
    if (in.up && py > 0 && !hw[py][px]) { py--; steps++; }
    if (in.down && py < H - 1 && !hw[py + 1][px]) { py++; steps++; }
    cls(); uiBar("Maze");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", steps);
    int ox = (SW - W * CS) / 2, oy = 15;
    sprite.fillRect(ox, oy + H * CS, W * CS, 2, C_PANEL);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
      int bx = ox + x * CS, by = oy + y * CS;
      if (vw[y][x]) sprite.drawFastVLine(bx, by, CS, C_DIM);
      if (hw[y][x]) sprite.drawFastHLine(bx, by, CS, C_DIM);
    }
    sprite.fillRect(ox, oy, W * CS, 2, C_ACC);
    sprite.fillRect(ox + (W - 1) * CS, oy + (H - 1) * CS, CS, CS, C_OK);
    sprite.fillRect(ox + px * CS + 2, oy + py * CS + 2, CS - 3, CS - 3, C_ACC);
    if (px == W - 1 && py == H - 1) { toast("Solved!", 1100); gen(); px = py = 0; steps = 0; }
    nvPresent();
  }
}

// ---------------------------------------------------------------- tron
static int playTron() {
  const int GW = 40, GH = 24, CS = 4, OY = 12;
  static uint8_t grid[GH][GW];
  memset(grid, 0, sizeof grid);
  int px = 8, py = 12, pdx = 1, pdy = 0, ax = 31, ay = 12, adx = -1, ady = 0;
  grid[py][px] = 1; grid[ay][ax] = 2;
  int score = 0;
  uint32_t t = millis(); blockHeld();
  while (nvFrame()) {
    if (in.hU && pdy == 0) { pdx = 0; pdy = -1; }
    if (in.hD && pdy == 0) { pdx = 0; pdy = 1; }
    if (in.hL && pdx == 0) { pdx = -1; pdy = 0; }
    if (in.hR && pdx == 0) { pdx = 1; pdy = 0; }
    if (tick(t, 45)) {
      int npx = px + pdx, npy = py + pdy;
      int nax = ax + adx, nay = ay + ady;
      bool pdead = npx < 0 || npx >= GW || npy < 0 || npy >= GH || grid[npy][npx];
      bool adead = nax < 0 || nax >= GW || nay < 0 || nay >= GH || grid[nay][nax] || (nax == npx && nay == npy);
      int opts[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };
      int bx = adx, by = ady;
      for (int i = 0; i < 4; i++) { int cx = ax + opts[i][0], cy = ay + opts[i][1]; if (cx < 0 || cx >= GW || cy < 0 || cy >= GH || grid[cy][cx]) continue; int open = 0; for (int j = 0; j < 4; j++) { int dx = opts[j][0], dy = opts[j][1]; if (cx + dx >= 0 && cx + dx < GW && cy + dy >= 0 && cy + dy < GH && !grid[cy + dy][cx + dx]) open++; } if (open > 3) { bx = opts[i][0]; by = opts[i][1]; } }
      adx = bx; ady = by;
      if (pdead) return score;
      if (adead) { score += 25; return score; }
      px = npx; py = npy; ax = nax; ay = nay;
      grid[py][px] = 1; grid[ay][ax] = 2; score++;
    }
    cls(); uiBar("Tron");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    sprite.fillRect(0, OY, GW * CS, GH * CS, lgfx::color565(6, 8, 20));
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (grid[y][x]) sprite.fillRect(x * CS, OY + y * CS, CS, CS, grid[y][x] == 1 ? C_ACC : C_ACC2);
    sprite.fillRect(px * CS, OY + py * CS, CS, CS, C_TXT);
    sprite.fillRect(ax * CS, OY + ay * CS, CS, CS, C_OK);
    nvPresent();
  }
  return -1;
}
void appTron() { runGame("Tron", playTron); }

// ---------------------------------------------------------------- whack-a-mole
void appWhack() {
  int hole = -1, cx = 1, cy = 1, score = 0, hits = 0;
  uint32_t until = millis() + 30000, nextMole = millis() + 500, moleT = 0;
  blockHeld();
  while (nvFrame()) {
    if (millis() > until) { char b[24]; snprintf(b, sizeof b, "Score %d (%d)", score, hits); toast(b, 1400); return; }
    if (in.left) cx = (cx + 2) % 3;
    if (in.right) cx = (cx + 1) % 3;
    if (in.up) cy = (cy + 2) % 3;
    if (in.down) cy = (cy + 1) % 3;
    if (hole < 0 && millis() > nextMole) { hole = esp_random() % 9; moleT = millis() + 700 + esp_random() % 500; }
    if (hole >= 0 && millis() > moleT) { hole = -1; nextMole = millis() + 300 + esp_random() % 500; }
    if (in.ok && hole >= 0 && hole == cy * 3 + cx) { score += 10; hits++; hole = -1; nextMole = millis() + 250 + esp_random() % 400; ledPulse(); }
    cls(); uiBar("Whack");
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d", score);
    tf(4, 2, C_DIM, 1, lgfx::top_left, "%ds", (int)((until - millis()) / 1000));
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) {
      int px = 25 + c * 38, py = 22 + r * 34;
      sprite.fillRoundRect(px, py, 30, 30, 8, lgfx::color565(50, 40, 30));
      sprite.drawRoundRect(px, py, 30, 30, 8, C_DIM);
      if (hole == r * 3 + c) { sprite.fillCircle(px + 15, py + 16, 11, lgfx::color565(150, 100, 60)); sprite.fillCircle(px + 11, py + 13, 2, C_BG); sprite.fillCircle(px + 19, py + 13, 2, C_BG); }
      if (c == cx && r == cy) sprite.drawRoundRect(px - 2, py - 2, 34, 34, 9, C_ACC);
    }
    nvPresent();
  }
}
