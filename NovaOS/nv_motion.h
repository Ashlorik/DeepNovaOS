// DeepNovaOS 1.3 - MPU6050 motion suite (GY-521)
#pragma once

// Shared I2C bus: OLED and MPU6050 are addressed independently on GPIO42 SDA / GPIO41 SCL.
static bool motionReady = false;
static uint8_t motionAddress = 0x68;
static float motionBias[6] = {0, 0, 0, 0, 0, 0};
static float motionA[3] = {0, 0, 0};
static float motionG[3] = {0, 0, 0};
static float motionRoll = 0, motionPitch = 0;
static float motionVib = 0, motionPeak = 0;
static uint32_t motionLastSample = 0;
static uint32_t motionSamples = 0;
static bool motionLogOn = false;
static File motionLogFile;

static bool motionLock(uint32_t waitMs = 30) {
  return motionI2cMutex && xSemaphoreTake(motionI2cMutex, pdMS_TO_TICKS(waitMs)) == pdTRUE;
}
static void motionUnlock() { if (motionI2cMutex) xSemaphoreGive(motionI2cMutex); }

static bool mpuWrite(uint8_t reg, uint8_t value) {
  if (!motionLock()) return false;
  Wire.beginTransmission(motionAddress); Wire.write(reg); Wire.write(value);
  bool ok = Wire.endTransmission() == 0; motionUnlock(); return ok;
}
static bool mpuRead(uint8_t reg, uint8_t *dst, size_t count) {
  if (!motionLock()) return false;
  Wire.beginTransmission(motionAddress); Wire.write(reg);
  bool ok = Wire.endTransmission(false) == 0;
  if (ok) {
    size_t got = Wire.requestFrom((int)motionAddress, (int)count, (int)true);
    ok = got == count;
    for (size_t i = 0; i < count && Wire.available(); ++i) dst[i] = (uint8_t)Wire.read();
  }
  motionUnlock(); return ok;
}
static bool mpuBegin() {
  if (!motionI2cMutex) return false;
  uint8_t who = 0;
  motionReady = false;
  motionAddress = 0x68;
  if (!mpuRead(0x75, &who, 1) || who != 0x68) {
    motionAddress = 0x69;
    if (!mpuRead(0x75, &who, 1) || who != 0x68) { motionAddress = 0x68; return false; }
  }
  if (!mpuWrite(0x6B, 0x01)) return false; // wake, PLL clock
  bool configured = mpuWrite(0x1A, 0x03) && mpuWrite(0x1B, 0x00) && mpuWrite(0x1C, 0x00);
  if (!configured) return false;
  delay(40);
  motionReady = true;
  return true;
}
static int16_t mpuI16(const uint8_t *p) { return (int16_t)(((uint16_t)p[0] << 8) | p[1]); }
static bool motionRead() {
  if (!motionReady) return false;
  uint8_t b[14];
  if (!mpuRead(0x3B, b, sizeof(b))) return false;
  float ax = mpuI16(b) / 16384.0f - motionBias[0];
  float ay = mpuI16(b + 2) / 16384.0f - motionBias[1];
  float az = mpuI16(b + 4) / 16384.0f - motionBias[2];
  float gx = mpuI16(b + 8) / 131.0f - motionBias[3];
  float gy = mpuI16(b + 10) / 131.0f - motionBias[4];
  float gz = mpuI16(b + 12) / 131.0f - motionBias[5];
  const float k = 0.22f;
  motionA[0] += (ax - motionA[0]) * k; motionA[1] += (ay - motionA[1]) * k; motionA[2] += (az - motionA[2]) * k;
  motionG[0] += (gx - motionG[0]) * k; motionG[1] += (gy - motionG[1]) * k; motionG[2] += (gz - motionG[2]) * k;
  float accRoll = atan2f(motionA[1], motionA[2]) * 57.29578f;
  float accPitch = atan2f(-motionA[0], sqrtf(motionA[1]*motionA[1] + motionA[2]*motionA[2])) * 57.29578f;
  uint32_t now = millis(); float dt = motionLastSample ? constrain((now - motionLastSample) / 1000.0f, 0.001f, 0.1f) : 0.01f;
  motionLastSample = now;
  motionRoll = 0.96f * (motionRoll + motionG[0] * dt) + 0.04f * accRoll;
  motionPitch = 0.96f * (motionPitch + motionG[1] * dt) + 0.04f * accPitch;
  float mag = sqrtf(ax*ax + ay*ay + az*az);
  float dyn = fabsf(mag - 1.0f);
  motionVib = motionVib * 0.82f + dyn * 0.18f;
  if (dyn > motionPeak) motionPeak = dyn;
  motionSamples++;
  return true;
}
static bool motionCalibrate() {
  if (!motionReady) return false;
  double sums[6] = {0,0,0,0,0,0}; int valid = 0;
  for (int i = 0; i < 100; ++i) {
    uint8_t b[14];
    if (mpuRead(0x3B, b, sizeof(b))) {
      sums[0] += mpuI16(b) / 16384.0; sums[1] += mpuI16(b+2) / 16384.0; sums[2] += mpuI16(b+4) / 16384.0;
      sums[3] += mpuI16(b+8) / 131.0; sums[4] += mpuI16(b+10) / 131.0; sums[5] += mpuI16(b+12) / 131.0; valid++;
    }
    delay(8);
  }
  if (valid < 80) return false;
  for (int i = 0; i < 6; ++i) motionBias[i] = sums[i] / valid;
  // Remove gravity from the Z-axis bias so the stationary reading remains close to +1g.
  motionBias[2] -= 1.0f;
  motionRoll = motionPitch = 0; motionVib = motionPeak = 0;
  return true;
}
static void motionDrawUnavailable(const char *title) {
  cls(); txt(title, 5, 5, C_ACC, 1); txt("MPU6050 not found", 8, 48, C_BAD, 1);
  txt("Check SDA 42 / SCL 41", 5, 68, C_DIM, 1); txt("GY-521 power + GND", 5, 82, C_DIM, 1);
  txt("Hold OK: back", 5, 112, C_DIM, 1); nvPresent();
}
static void appMotionLab() {
  if (!motionReady && !mpuBegin()) { motionDrawUnavailable("MOTION LAB"); while (nvFrame()) { if (in.any) break; delay(10); } return; }
  while (nvFrame()) {
    motionRead(); cls(); txt("MOTION LAB", 4, 3, C_ACC); sprite.drawFastHLine(0, 16, SW, C_DIM);
    tf(4, 22, C_TXT, 1, lgfx::top_left, "ROLL  %6.1f deg", motionRoll);
    tf(4, 36, C_TXT, 1, lgfx::top_left, "PITCH %6.1f deg", motionPitch);
    tf(4, 53, C_ACC2, 1, lgfx::top_left, "A %+.2f %+.2f %+.2f g", motionA[0], motionA[1], motionA[2]);
    tf(4, 68, C_ACC2, 1, lgfx::top_left, "G %+.0f %+.0f %+.0f d/s", motionG[0], motionG[1], motionG[2]);
    tf(4, 86, C_WARN, 1, lgfx::top_left, "VIB %.3f g  PEAK %.2f", motionVib, motionPeak);
    txt("OK: calibrate flat   Hold: back", 3, 113, C_DIM); nvPresent();
    if (in.ok) { toast(motionCalibrate() ? "Calibrated" : "Calibration failed"); blockHeld(); }
    delay(25);
  }
}

static void appMotion3D() {
  if (!motionReady && !mpuBegin()) { motionDrawUnavailable("MOTION 3D"); while (nvFrame()) { if (in.any) break; delay(10); } return; }
  static const int8_t v[8][3] = {{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
  static const uint8_t e[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  while (nvFrame()) {
    motionRead(); cls(); txt("MOTION 3D", 4, 3, C_ACC);
    int px[8], py[8]; float r = motionRoll * 0.0174533f, p = motionPitch * 0.0174533f;
    for (int i=0;i<8;i++) { float x=v[i][0], y=v[i][1], z=v[i][2]; float y1=y*cosf(r)-z*sinf(r), z1=y*sinf(r)+z*cosf(r); float x2=x*cosf(p)+z1*sinf(p), z2=-x*sinf(p)+z1*cosf(p); float d=3.8f+z2; px[i]=80+(int)(x2*28/d); py[i]=69+(int)(y1*28/d); }
    for (int i=0;i<12;i++) sprite.drawLine(px[e[i][0]],py[e[i][0]],px[e[i][1]],py[e[i][1]], C_ACC2);
    tf(4, 112, C_DIM, 1, lgfx::top_left, "R %+.0f P %+.0f", motionRoll, motionPitch);
    nvPresent(); delay(20);
  }
}

static void appVibration() {
  if (!motionReady && !mpuBegin()) { motionDrawUnavailable("VIBRATION"); while (nvFrame()) { if (in.any) break; delay(10); } return; }
  while (nvFrame()) {
    motionRead(); cls(); txt("VIBRATION ANALYZER", 3, 3, C_ACC);
    tf(4, 24, C_TXT, 1, lgfx::top_left, "Level: %.3f g", motionVib);
    tf(4, 39, C_WARN, 1, lgfx::top_left, "Peak:  %.3f g", motionPeak);
    sprite.drawRect(20, 62, 120, 16, C_DIM); sprite.fillRect(21, 63, constrain((int)(motionVib*119.0f),0,118), 14, motionVib > 0.35f ? C_BAD : C_ACC);
    txt("OK: reset peak", 4, 91, C_DIM); txt("Hold: back", 4, 108, C_DIM); nvPresent();
    if (in.ok) { motionPeak = 0; blockHeld(); }
    delay(30);
  }
}

static uint8_t gestureLast = 0;
static uint32_t gestureAt = 0;
static const char *gestureName(uint8_t g) { switch(g) { case 1:return "SHAKE"; case 2:return "TILT LEFT"; case 3:return "TILT RIGHT"; case 4:return "TILT UP"; case 5:return "TILT DOWN"; default:return "WAITING"; } }
static void appGestures() {
  if (!motionReady && !mpuBegin()) { motionDrawUnavailable("GESTURE ENGINE"); while (nvFrame()) { if (in.any) break; delay(10); } return; }
  gestureLast=0; gestureAt=millis();
  while (nvFrame()) {
    motionRead(); uint8_t g=0;
    if (motionVib > 0.55f) g=1;
    else if (motionRoll < -28) g=2; else if (motionRoll > 28) g=3; else if (motionPitch < -28) g=4; else if (motionPitch > 28) g=5;
    if (g && g != gestureLast) { gestureLast=g; gestureAt=millis(); ledPulse(); }
    if (!g && millis()-gestureAt>250) gestureLast=0;
    cls(); txt("GESTURE ENGINE", 4, 3, C_ACC); sprite.drawFastHLine(0, 17, SW, C_DIM);
    txt(gestureName(gestureLast), SW/2, 54, C_TXT, 2, lgfx::middle_center);
    tf(4, 91, C_DIM, 1, lgfx::top_left, "Roll %+.0f  Pitch %+.0f", motionRoll, motionPitch);
    txt("Shake / tilt to trigger", 4, 111, C_DIM); nvPresent(); delay(25);
  }
}

static void appMotionLogger() {
  if (!motionReady && !mpuBegin()) { motionDrawUnavailable("MOTION LOGGER"); while (nvFrame()) { if (in.any) break; delay(10); } return; }
  bool logging=false; uint32_t lastWrite=0; String path="/nova/motion.csv";
  while (nvFrame()) {
    motionRead();
    if (in.ok) {
      if (!logging) {
        if (!sdReady) sdMount();
        if (!sdHostOwned && sdReady) { motionLogFile=VFS().open(path, FILE_APPEND); if (motionLogFile) { if (motionLogFile.size()==0) motionLogFile.println("ms,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,roll,pitch,vibration"); logging=true; } }
      } else { if (motionLogFile) { motionLogFile.flush(); motionLogFile.close(); } logging=false; }
      blockHeld();
    }
    if (logging && millis()-lastWrite>=100) {
      lastWrite=millis(); if (motionLogFile) { motionLogFile.printf("%lu,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%.2f,%.2f,%.4f\n",(unsigned long)millis(),motionA[0],motionA[1],motionA[2],motionG[0],motionG[1],motionG[2],motionRoll,motionPitch,motionVib); }
    }
    cls(); txt("MOTION LOGGER", 4, 3, C_ACC); sprite.drawFastHLine(0, 17, SW, C_DIM);
    txt(logging ? "REC  writing CSV" : "STOPPED", 5, 34, logging ? C_BAD : C_DIM, 2);
    txt(sdHostOwned ? "SD owned by USB host" : (sdCard ? "Storage: SD card" : sdReady ? "Storage: flash" : "Storage unavailable"), 4, 66, C_TXT);
    txt("/nova/motion.csv", 4, 82, C_ACC2); txt("OK: start / stop", 4, 101, C_DIM); txt("Hold: back", 4, 116, C_DIM); nvPresent(); delay(20);
  }
  if (motionLogFile) { motionLogFile.flush(); motionLogFile.close(); }
}

static void appMotionMaze() {
  if (!motionReady && !mpuBegin()) { motionDrawUnavailable("MOTION MAZE"); while (nvFrame()) { if (in.any) break; delay(10); } return; }
  static const char *maze[7] = {
    "##########", "#S...#...#", "#.#..#.#.#", "#.#....#.#", "#.####...#", "#......G.#", "##########"
  };
  const int ox=30, oy=28, tile=10;
  float x=ox+tile+tile/2, y=oy+tile+tile/2;
  float vx=0, vy=0; int runs=0; uint32_t started=millis();
  while (nvFrame()) {
    motionRead();
    vx = constrain(vx + motionA[0]*0.20f, -2.0f, 2.0f) * 0.88f;
    vy = constrain(vy - motionA[1]*0.20f, -2.0f, 2.0f) * 0.88f;
    float nx=x+vx, ny=y+vy;
    int cx=(int)((nx-ox)/tile), cy=(int)((y-oy)/tile);
    if (cx>=0 && cx<10 && cy>=0 && cy<7 && maze[cy][cx]!='#') x=nx; else vx=0;
    cx=(int)((x-ox)/tile); cy=(int)((ny-oy)/tile);
    if (cx>=0 && cx<10 && cy>=0 && cy<7 && maze[cy][cx]!='#') y=ny; else vy=0;
    int gx=(int)((x-ox)/tile), gy=(int)((y-oy)/tile);
    if (gx==7 && gy==5) { runs++; x=ox+tile+tile/2; y=oy+tile+tile/2; vx=vy=0; started=millis(); toast("Maze complete!"); blockHeld(); }
    cls(); txt("MOTION MAZE", 4, 3, C_ACC);
    for (int row=0;row<7;row++) for (int col=0;col<10;col++) {
      int px=ox+col*tile, py=oy+row*tile;
      if (maze[row][col]=='#') sprite.fillRect(px,py,tile,tile,C_DIM);
      else if (maze[row][col]=='G') sprite.fillRect(px+2,py+2,tile-4,tile-4,C_OK);
    }
    sprite.fillCircle((int)x,(int)y,3,C_WARN);
    tf(4, 108, C_DIM, 1, lgfx::top_left, "Wins %d  %lus", runs, (unsigned long)((millis()-started)/1000));
    nvPresent(); delay(20);
  }
}
