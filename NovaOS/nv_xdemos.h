// DeepNovaOS extra demos: fireworks, tunnel, fire, lava, radar, spirograph,
// julia fractal, sine scroller. Included from NovaOS.ino.
#pragma once

// ---------------------------------------------------------------- fireworks
void demoFireworks() {
  const int MAXP = 140;
  static float px[MAXP], py[MAXP], vx[MAXP], vy[MAXP];
  static uint8_t life[MAXP];
  static uint16_t col[MAXP];
  int np = 0; uint32_t t = millis(), next = 0;
  auto burst = [&](float x, float y) {
    for (int i = 0; i < 40 && np < MAXP; i++) {
      float a = (esp_random() % 628) / 100.0f, sp = 0.4f + (esp_random() % 150) / 100.0f;
      px[np] = x; py[np] = y; vx[np] = cosf(a) * sp; vy[np] = sinf(a) * sp;
      life[np] = 40 + esp_random() % 30;
      uint8_t h = esp_random() & 3;
      col[np] = h == 0 ? C_ACC : h == 1 ? C_ACC2 : h == 2 ? C_OK : C_WARN;
      np++;
    }
  };
  blockHeld();
  while (nvFrame()) {
    if (tick(t, 20)) {
      if (np == 0 || (millis() > next && np < MAXP - 40)) { burst(30 + esp_random() % 100, 20 + esp_random() % 60); next = millis() + 400 + esp_random() % 900; }
      for (int i = 0; i < np; i++) {
        px[i] += vx[i]; py[i] += vy[i]; vy[i] += 0.045f; vx[i] *= 0.99f; vy[i] *= 0.99f;
        if (--life[i] == 0 || py[i] > SH) { px[i] = px[np - 1]; py[i] = py[np - 1]; vx[i] = vx[np - 1]; vy[i] = vy[np - 1]; life[i] = life[np - 1]; col[i] = col[np - 1]; np--; i--; }
      }
    }
    sprite.fillScreen(lgfx::color565(4, 2, 12));
    for (int i = 0; i < np; i++) sprite.fillRect((int)px[i], (int)py[i], 2, 2, col[i]);
    uiBar("Fireworks");
    nvPresent();
  }
}

// ---------------------------------------------------------------- tunnel
void demoTunnel() {
  uint32_t f = 0;
  blockHeld();
  while (nvFrame()) {
    f++;
    cls();
    sprite.fillRect(0, 0, SW, 12, C_PANEL);
    for (int k = 0; k < 9; k++) {
      int w = (int)(f * 1.7f + k * 20) % 170;
      int h = w * 3 / 4;
      int cx = SW / 2 + (int)(sinf(f * 0.03f + k * 0.4f) * 25), cy = 68 + (int)(cosf(f * 0.025f + k * 0.4f) * 18);
      uint8_t r = 60 + k * 20, g = 200 - k * 18, b = 255 - k * 10;
      sprite.drawRect(cx - w / 2, cy - h / 2, w, h, lgfx::color565(r, g, b));
    }
    uiBar("Tunnel");
    nvPresent();
  }
}

// ---------------------------------------------------------------- fire
void demoFire() {
  const int FW = 80, FH = 58;
  static uint8_t fb[FH][FW];
  memset(fb, 0, sizeof fb);
  uint32_t t = millis();
  blockHeld();
  while (nvFrame()) {
    if (tick(t, 33)) {
      for (int x = 0; x < FW; x++) fb[FH - 1][x] = (esp_random() % 3) ? 255 : 120;
      for (int y = FH - 1; y > 0; y--) for (int x = 0; x < FW; x++) {
        int n = fb[(y) % FH][x] + fb[(y) % FH][(x - 1 + FW) % FW] + fb[(y) % FH][(x + 1) % FW] + fb[(y + 1) % FH][x];
        int v = n / 4 - 4; fb[(y - 1) % FH][x] = v < 0 ? 0 : v;
      }
    }
    for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) {
      uint8_t v = fb[y][x];
      uint16_t c = v < 60 ? lgfx::color565(v * 3, 0, 0) : v < 140 ? lgfx::color565(180 + v / 3, v - 60, 0) : lgfx::color565(255, 180 + (v - 140) / 3, (v - 140) * 2);
      sprite.fillRect(x * 2, 12 + y * 2, 2, 2, c);
    }
    uiBar("Fire");
    nvPresent();
  }
}

// ---------------------------------------------------------------- lava lamp
void demoLava() {
  const int NB = 5, GW = 80, GH = 58;
  float bx[NB], by[NB], bvx[NB], bvy[NB];
  static float dx2[NB][GW];
  for (int i = 0; i < NB; i++) { bx[i] = esp_random() % GW; by[i] = esp_random() % GH; bvx[i] = (int)(esp_random() % 100 - 50) / 60.0f; bvy[i] = (int)(esp_random() % 100 - 50) / 60.0f; }
  const uint16_t pal[4] = { lgfx::color565(20, 6, 40), lgfx::color565(120, 20, 90), lgfx::color565(255, 80, 40), lgfx::color565(255, 230, 120) };
  uint32_t t = millis();
  blockHeld();
  while (nvFrame()) {
    if (!tick(t, 40)) { delay(2); continue; }  // render only when the balls move (was: every loop pass)
    for (int i = 0; i < NB; i++) {
      bx[i] += bvx[i]; by[i] += bvy[i];
      if (bx[i] < 4 || bx[i] > GW - 4) bvx[i] = -bvx[i];
      if (by[i] < 4 || by[i] > GH - 4) bvy[i] = -bvy[i];
      for (int x = 0; x < GW; x++) { float d = x - bx[i]; dx2[i][x] = d * d + 5; }  // per-column part, once per frame
    }
    for (int y = 0; y < GH; y++) {
      float dy2[NB];
      for (int i = 0; i < NB; i++) { float d = y - by[i]; dy2[i] = d * d; }
      int runX = 0, runC = -1;
      for (int x = 0; x < GW; x++) {
        float f = 0;
        for (int i = 0; i < NB; i++) f += 26.0f / (dx2[i][x] + dy2[i]);
        int ci = f > 1.8f ? 3 : f > 1.0f ? 2 : f > 0.55f ? 1 : 0;
        if (ci != runC) {  // draw horizontal runs of one colour with a single fillRect instead of one per cell
          if (runC >= 0) sprite.fillRect(runX * 2, 12 + y * 2, (x - runX) * 2, 2, pal[runC]);
          runX = x; runC = ci;
        }
      }
      sprite.fillRect(runX * 2, 12 + y * 2, (GW - runX) * 2, 2, pal[runC]);
    }
    uiBar("Lava");
    nvPresent();
  }
}

// ---------------------------------------------------------------- radar
void demoRadar() {
  const int NB = 8;
  float bx[NB], by[NB], ba[NB];
  for (int i = 0; i < NB; i++) { bx[i] = 20 + esp_random() % 120; by[i] = 24 + esp_random() % 84; ba[i] = (esp_random() % 628) / 100.0f; }
  float sweep = 0; uint32_t t = millis();
  blockHeld();
  while (nvFrame()) {
    sweep += 0.06f; if (sweep > 6.2832f) sweep -= 6.2832f;
    if (tick(t, 500)) { int i = esp_random() % NB; bx[i] = 20 + esp_random() % 120; by[i] = 24 + esp_random() % 84; ba[i] = (esp_random() % 628) / 100.0f; }
    cls(); uiBar("Radar");
    int cx = SW / 2, cy = 70, R = 52;
    for (int r = 1; r <= 3; r++) sprite.drawCircle(cx, cy, R * r / 3, C_PANEL);
    sprite.drawFastHLine(cx - R, cy, R * 2, C_PANEL);
    sprite.drawFastVLine(cx, cy - R, R * 2, C_PANEL);
    for (int i = 0; i < NB; i++) {
      float d = fabsf(sweep - ba[i]); if (d > 3.1416f) d = 6.2832f - d;
      uint16_t c = d < 0.4f ? C_OK : C_DIM;
      sprite.fillCircle((int)bx[i], (int)by[i], d < 0.4f ? 2 : 1, c);
    }
    sprite.drawLine(cx, cy, cx + cosf(sweep) * R, cy + sinf(sweep) * R, C_ACC);
    sprite.drawLine(cx, cy, cx + cosf(sweep - 0.3f) * R, cy + sinf(sweep - 0.3f) * R, lgfx::color565(120, 0, 50));
    sprite.fillCircle(cx, cy, 2, C_ACC);
    nvPresent();
  }
}

// ---------------------------------------------------------------- spirograph
void demoSpiro() {
  float a = 50, b = 17, d = 34, t = 0, lx = -1, ly = -1;
  auto reset = [&]() { a = 34 + esp_random() % 30; b = 6 + esp_random() % 22; d = 10 + esp_random() % 40; t = 0; lx = ly = -1; };
  reset(); blockHeld();
  uint16_t hue = esp_random() & 0xFFFF;
  while (nvFrame()) {
    if (in.ok) reset();
    cls(); uiBar("Spiro");
    for (int k = 0; k < 24; k++) {
      t += 0.06f;
      float x = SW / 2 + (a - b) * cosf(t) + d * cosf((a - b) / b * t);
      float y = 68 + (a - b) * sinf(t) - d * sinf((a - b) / b * t);
      if (lx >= 0) sprite.drawLine(lx, ly, x, y, lgfx::color565((esp_random() & 0xFF) / 2 + 80, (t * 20), 200));
      lx = x; ly = y;
      if (t > 6.2832f * 12) { reset(); hue = esp_random() & 0xFFFF; break; }
    }
    nvPresent();
  }
}

// ---------------------------------------------------------------- julia fractal
void demoFractal() {
  float cr = -0.7f, ci = 0.27f; int row = 0; uint32_t f = 0;
  blockHeld();
  while (nvFrame()) {
    if (row == 0) { cr = -1.2f + sinf(f * 0.03f) * 0.8f; ci = 0.3f + cosf(f * 0.021f) * 0.35f; f++; }
    cls(); uiBar("Julia");
    int band = 6;
    for (int y = row; y < row + band && y < 116; y++) {
      float im = -1.1f + y * 2.2f / 116;
      for (int x = 0; x < SW; x++) {
        float re = -1.5f + x * 3.0f / SW, zr = re, zi = im; int it = 0;
        while (zr * zr + zi * zi < 4 && it < 40) { float nzr = zr * zr - zi * zi + cr; zi = 2 * zr * zi + ci; zr = nzr; it++; }
        if (it < 40) { uint8_t v = it * 6; sprite.fillRect(x, 12 + y, 1, 1, lgfx::color565(v, v / 2, 255 - v)); }
      }
    }
    row += band; if (row >= 116) row = 0;
    nvPresent();
  }
}

// ---------------------------------------------------------------- sine scroller
void demoScroll() {
  const char *msg = "  DEEPNOVAOS  ::  KERNEL + BUSYBOX STYLE FIRMWARE  ::  INPUT BOTH BUTTONS FOR SNAPSHOT  ::  ";
  int len = strlen(msg); float off = SW; uint32_t t = millis();
  blockHeld();
  while (nvFrame()) {
    if (tick(t, 33)) off -= 1.4f;
    if (off < -len * 6) off = SW;
    cls();
    for (int i = 0; i < 3; i++) sprite.drawFastHLine(0, 30 + i * 34, SW, C_PANEL);
    for (int i = 0; i < len; i++) {
      int x = (int)off + i * 6;
      if (x < -6 || x > SW) continue;
      int y = 58 + (int)(sinf((off + i * 6) * 0.05f + i * 0.2f) * 30);
      char c[2] = { msg[i], 0 };
      txt(c, x, y, i & 1 ? C_ACC : C_ACC2, 2);
    }
    uiBar("Scroller");
    nvPresent();
  }
}
