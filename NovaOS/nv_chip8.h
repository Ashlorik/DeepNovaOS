// NovaOS CHIP-8 interpreter. ROMs live in /nova/chip8 (.ch8).
#pragma once

static uint8_t c8mem[4096], c8V[16], c8disp[64 * 32], c8dt, c8st, c8sp;
static uint16_t c8I, c8pc, c8stack[16];
static bool c8key[16];
static int c8ipf = 12, c8map = 0;

static const uint8_t C8FONT[80] = {
  0xF0, 0x90, 0x90, 0x90, 0xF0, 0x20, 0x60, 0x20, 0x20, 0x70, 0xF0, 0x10, 0xF0, 0x80, 0xF0, 0xF0, 0x10, 0xF0, 0x10, 0xF0,
  0x90, 0x90, 0xF0, 0x10, 0x10, 0xF0, 0x80, 0xF0, 0x10, 0xF0, 0xF0, 0x80, 0xF0, 0x90, 0xF0, 0xF0, 0x10, 0x20, 0x40, 0x40,
  0xF0, 0x90, 0xF0, 0x90, 0xF0, 0xF0, 0x90, 0xF0, 0x10, 0xF0, 0xF0, 0x90, 0xF0, 0x90, 0x90, 0xE0, 0x90, 0xE0, 0x90, 0xE0,
  0xF0, 0x80, 0x80, 0x80, 0xF0, 0xE0, 0x90, 0x90, 0x90, 0xE0, 0xF0, 0x80, 0xF0, 0x80, 0xF0, 0xF0, 0x80, 0xF0, 0x80, 0x80
};
// smiley sliding across the screen
static const uint8_t C8DEMO[] = {
  0x60, 0x00, 0x61, 0x0C, 0xA2, 0x1C, 0xD0, 0x18, 0x62, 0x04, 0xF2, 0x15, 0xF3, 0x07, 0x33, 0x00, 0x12, 0x0C, 0xD0, 0x18,
  0x70, 0x02, 0x40, 0x38, 0x60, 0x00, 0x12, 0x06, 0x3C, 0x42, 0xA5, 0x81, 0xA5, 0x99, 0x42, 0x3C
};

static void c8reset() {
  memset(c8mem, 0, sizeof c8mem); memset(c8V, 0, sizeof c8V); memset(c8disp, 0, sizeof c8disp); memset(c8key, 0, sizeof c8key);
  memcpy(c8mem + 0x50, C8FONT, sizeof C8FONT);
  c8I = 0; c8pc = 0x200; c8sp = 0; c8dt = c8st = 0;
}

static bool c8step() {
  uint16_t op = (c8mem[c8pc & 0xFFF] << 8) | c8mem[(c8pc + 1) & 0xFFF];
  c8pc = (c8pc + 2) & 0xFFF;
  uint8_t x = (op >> 8) & 0xF, y = (op >> 4) & 0xF, n = op & 0xF, nn = op & 0xFF;
  uint16_t nnn = op & 0xFFF;
  bool drew = false;
  switch (op >> 12) {
    case 0: if (op == 0x00E0) { memset(c8disp, 0, sizeof c8disp); drew = true; } else if (op == 0x00EE) c8pc = c8stack[--c8sp & 15]; break;
    case 1: c8pc = nnn; break;
    case 2: c8stack[c8sp++ & 15] = c8pc; c8pc = nnn; break;
    case 3: if (c8V[x] == nn) c8pc += 2; break;
    case 4: if (c8V[x] != nn) c8pc += 2; break;
    case 5: if (c8V[x] == c8V[y]) c8pc += 2; break;
    case 6: c8V[x] = nn; break;
    case 7: c8V[x] += nn; break;
    case 8: {
      uint8_t f;
      switch (n) {
        case 0: c8V[x] = c8V[y]; break;
        case 1: c8V[x] |= c8V[y]; break;
        case 2: c8V[x] &= c8V[y]; break;
        case 3: c8V[x] ^= c8V[y]; break;
        case 4: { uint16_t s = c8V[x] + c8V[y]; c8V[x] = s & 0xFF; c8V[15] = s > 255; break; }
        case 5: f = c8V[x] >= c8V[y]; c8V[x] -= c8V[y]; c8V[15] = f; break;
        case 6: f = c8V[x] & 1; c8V[x] >>= 1; c8V[15] = f; break;
        case 7: f = c8V[y] >= c8V[x]; c8V[x] = c8V[y] - c8V[x]; c8V[15] = f; break;
        case 0xE: f = c8V[x] >> 7; c8V[x] <<= 1; c8V[15] = f; break;
      }
      break;
    }
    case 9: if (c8V[x] != c8V[y]) c8pc += 2; break;
    case 0xA: c8I = nnn; break;
    case 0xB: c8pc = (nnn + c8V[0]) & 0xFFF; break;
    case 0xC: c8V[x] = esp_random() & nn; break;
    case 0xD: {
      int x0 = c8V[x] % 64, y0 = c8V[y] % 32; c8V[15] = 0;
      for (int r = 0; r < n; r++) {
        uint8_t b = c8mem[(c8I + r) & 0xFFF];
        for (int c = 0; c < 8; c++) {
          if (!(b & (0x80 >> c))) continue;
          int px = x0 + c, py = y0 + r;
          if (px >= 64 || py >= 32) continue;
          uint8_t &p = c8disp[py * 64 + px];
          if (p) c8V[15] = 1;
          p ^= 1;
        }
      }
      drew = true; break;
    }
    case 0xE:
      if (nn == 0x9E) { if (c8key[c8V[x] & 15]) c8pc += 2; }
      else if (nn == 0xA1) { if (!c8key[c8V[x] & 15]) c8pc += 2; }
      break;
    case 0xF:
      switch (nn) {
        case 0x07: c8V[x] = c8dt; break;
        case 0x0A: { int k = -1; for (int i = 0; i < 16; i++) if (c8key[i]) k = i; if (k < 0) c8pc -= 2; else c8V[x] = k; break; }
        case 0x15: c8dt = c8V[x]; break;
        case 0x18: c8st = c8V[x]; break;
        case 0x1E: c8I += c8V[x]; break;
        case 0x29: c8I = 0x50 + (c8V[x] & 15) * 5; break;
        case 0x33: c8mem[c8I & 0xFFF] = c8V[x] / 100; c8mem[(c8I + 1) & 0xFFF] = c8V[x] / 10 % 10; c8mem[(c8I + 2) & 0xFFF] = c8V[x] % 10; break;
        case 0x55: for (int i = 0; i <= x; i++) c8mem[(c8I + i) & 0xFFF] = c8V[i]; break;
        case 0x65: for (int i = 0; i <= x; i++) c8V[i] = c8mem[(c8I + i) & 0xFFF]; break;
      }
      break;
  }
  return drew;
}

void chip8Run(const String &path) {
  c8reset();
  if (path.length()) {
    File f = VFS().open(path);
    if (!f) { toast("Open failed"); return; }
    size_t n = f.read(c8mem + 0x200, 4096 - 0x200);
    f.close();
    if (!n) { toast("Empty ROM"); return; }
  } else memcpy(c8mem + 0x200, C8DEMO, sizeof C8DEMO);
  static const uint8_t mapA[5] = { 2, 8, 4, 6, 5 }, mapB[5] = { 1, 4, 12, 13, 5 };
  const uint8_t *km = c8map ? mapB : mapA;
  uint32_t t = millis();
  blockHeld();
  while (nvFrame()) {
    memset(c8key, 0, sizeof c8key);
    if (in.hU) c8key[km[0]] = true;
    if (in.hD) c8key[km[1]] = true;
    if (in.hL) c8key[km[2]] = true;
    if (in.hR) c8key[km[3]] = true;
    if (in.hC) c8key[km[4]] = true;
    if (millis() - t >= 16) {
      t += 16; if (millis() - t > 100) t = millis();
      for (int i = 0; i < c8ipf; i++) c8step();
      if (c8dt) c8dt--;
      if (c8st) c8st--;
      ledManual = c8st > 0; ledManualVal = 255;
      sprite.fillScreen(C_BG);
      for (int y = 0; y < 32; y++) {
        int y0 = y * 5 / 2, y1 = (y + 1) * 5 / 2;
        for (int x = 0; x < 64; x++) if (c8disp[y * 64 + x]) {
          int x0 = x * 5 / 2, x1 = (x + 1) * 5 / 2;
          sprite.fillRect(x0, 24 + y0, x1 - x0, y1 - y0, (x + y) & 1 ? C_ACC : C_ACC2);
        }
      }
      sprite.drawRect(0, 23, SW, 82, C_PANEL);
      nvPresent();
    }
  }
  ledManual = false;
}

void appChip8() {
  if (sdMount()) {
    std::vector<String> roms;
    File d = VFS().open("/nova/chip8");
    if (d) { File f; while ((f = d.openNextFile())) { String n = f.name(); if (!f.isDirectory() && (hasExt(n, ".ch8") || hasExt(n, ".c8") || hasExt(n, ".rom"))) roms.push_back(n); f.close(); } d.close(); }
    std::sort(roms.begin(), roms.end());
    int sel = 0;
    while (true) {
      std::vector<String> it = { "Demo (built-in)", String("Speed: ") + c8ipf * 60 + " ips", c8map ? "Keys: pong 1/4 C/D" : "Keys: arrows 2/8/4/6" };
      for (auto &r : roms) it.push_back(r);
      sel = uiMenu("CHIP-8", it, sel);
      if (sel < 0) return;
      if (sel == 0) chip8Run("");
      else if (sel == 1) c8ipf = c8ipf >= 40 ? 4 : c8ipf + 4;
      else if (sel == 2) c8map = !c8map;
      else chip8Run("/nova/chip8/" + roms[sel - 3]);
    }
  }
  chip8Run("");
}
