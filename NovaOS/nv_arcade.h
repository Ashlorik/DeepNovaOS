// DeepNovaOS 1.4 Arcade & Studio extensions.
#pragma once

// ----------------------------- motion utilities
static void appMotionLevel() {
  if (!motionReady && !mpuBegin()) { motionDrawUnavailable("ELECTRONIC LEVEL"); while (nvFrame()) { if (in.any) break; delay(10); } return; }
  while (nvFrame()) {
    motionRead(); cls(); uiBar("Electronic Level");
    const int cx = SW / 2, cy = 67, radius = 39;
    sprite.drawCircle(cx, cy, radius, C_DIM); sprite.drawCircle(cx, cy, radius / 2, C_DIM);
    sprite.drawFastHLine(cx - radius, cy, radius * 2, C_DIM); sprite.drawFastVLine(cx, cy - radius, radius * 2, C_DIM);
    int bx = cx + constrain((int)(motionRoll * 0.85f), -radius + 4, radius - 4);
    int by = cy - constrain((int)(motionPitch * 0.85f), -radius + 4, radius - 4);
    sprite.fillCircle(bx, by, 5, C_ACC); sprite.drawCircle(bx, by, 7, C_TXT);
    tf(4, 111, C_DIM, 1, lgfx::top_left, "R %+.1f  P %+.1f deg", motionRoll, motionPitch);
    nvPresent(); delay(25);
  }
}
static void appGMeter() {
  if (!motionReady && !mpuBegin()) { motionDrawUnavailable("G-METER"); while (nvFrame()) { if (in.any) break; delay(10); } return; }
  float peak = 0;
  while (nvFrame()) {
    motionRead(); float g = sqrtf(motionA[0]*motionA[0] + motionA[1]*motionA[1] + motionA[2]*motionA[2]);
    if (g > peak) peak = g;
    cls(); uiBar("G-Meter");
    tf(SW/2, 31, C_ACC, 3, lgfx::middle_center, "%.2f G", g);
    sprite.drawRoundRect(12, 57, 136, 13, 4, C_DIM);
    sprite.fillRoundRect(13, 58, constrain((int)(g * 34), 0, 134), 11, 3, g > 2.0f ? C_BAD : C_ACC);
    tf(5, 82, C_TXT, 1, lgfx::top_left, "Peak %.2f G", peak);
    txt("A: reset peak", 5, 104, C_DIM); nvPresent();
    if (in.a) { peak = 0; blockHeld(); }
    delay(25);
  }
}

// ----------------------------- 3D dungeon raycaster
static const char DUNGEON_MAP[12][13] = {
  "############", "#..........#", "#.##.####..#", "#....#.....#",
  "####.#.##..#", "#....#..#..#", "#.####..#..#", "#......##..#",
  "#.##.......#", "#..K..#....#", "#.....#...E#", "############"
};
static int playDungeon3D() {
  float px = 1.7f, py = 1.7f, angle = 0.0f;
  bool key = false, mapOn = false;
  uint32_t started = millis();
  blockHeld();
  auto cell = [&](int x, int y) -> char { if (x < 0 || x >= 12 || y < 0 || y >= 12) return '#'; return DUNGEON_MAP[y][x]; };
  while (nvFrame()) {
    float turn = in.tx / 1000.0f;
    angle += turn * 0.065f;
    float forward = -in.ty / 1000.0f * (in.hY ? 0.11f : 0.075f);
    float strafe = in.hX ? (in.hL ? -0.035f : in.hR ? 0.035f : 0.0f) : 0.0f;
    float nx = px + cosf(angle) * forward - sinf(angle) * strafe;
    float ny = py + sinf(angle) * forward + cosf(angle) * strafe;
    char c = cell((int)nx, (int)ny);
    if (c != '#') { px = nx; py = ny; }
    int cx = (int)px, cy = (int)py;
    if (cell(cx, cy) == 'K') key = true;
    if (in.a) mapOn = !mapOn;
    if (cell(cx, cy) == 'E') {
      if (key) { toast("DUNGEON CLEARED", 1200); return (int)((millis() - started) / 1000); }
      toast("Find the key first", 650);
    }
    cls();
    sprite.fillRect(0, 13, SW, 55, lgfx::color565(8, 12, 28));
    sprite.fillRect(0, 68, SW, SH - 68, lgfx::color565(24, 20, 18));
    // Cast 80 rays; the low resolution keeps the ESP32-S3 frame time predictable.
    for (int sx = 0; sx < SW; sx += 2) {
      float ra = angle + ((sx / (float)SW) - 0.5f) * 1.12f;
      float rx = cosf(ra), ry = sinf(ra), dist = 0.08f; char hit = '#';
      for (; dist < 12.0f; dist += 0.035f) {
        char m = cell((int)(px + rx * dist), (int)(py + ry * dist));
        if (m != '.') { hit = m; break; }
      }
      float corrected = dist * cosf(ra - angle);
      int wh = constrain((int)(92.0f / max(0.12f, corrected)), 3, 108);
      int top = 68 - wh / 2;
      uint8_t shade = (uint8_t)constrain(190.0f / (1.0f + corrected * 0.22f), 35.0f, 190.0f);
      uint16_t wc = hit == 'K' ? C_WARN : hit == 'E' ? C_OK : lgfx::color565(shade / 3, shade / 2, shade);
      sprite.fillRect(sx, top, 2, wh, wc);
      if ((sx / 2) % 4 == 0) sprite.drawFastVLine(sx, top, wh, C_PANEL);
    }
    uiBar("3D Dungeon");
    tf(4, 113, C_TXT, 1, lgfx::top_left, "KEY %s  A:MAP", key ? "YES" : "NO");
    if (mapOn) {
      sprite.fillRoundRect(91, 20, 65, 65, 3, C_PANEL);
      for (int y=0;y<12;y++) for (int x=0;x<12;x++) {
        char m=cell(x,y); int qx=94+x*5, qy=23+y*5;
        if (m=='#') sprite.fillRect(qx,qy,4,4,C_DIM);
        else if (m=='K') sprite.fillRect(qx,qy,4,4,C_WARN);
        else if (m=='E') sprite.fillRect(qx,qy,4,4,C_OK);
      }
      sprite.fillCircle(94+cx*5+2,23+cy*5+2,2,C_BAD);
    }
    nvPresent(); delay(12);
  }
  return -1;
}
static void appDungeon3D() { runGame("3D Dungeon", playDungeon3D); }

// ----------------------------- Star Pilot 3D
static int playStarPilot3D() {
  struct Rock { int lane; float z; float size; } rocks[8];
  for (auto &r : rocks) { r.lane = esp_random()%3; r.z = 8.0f + esp_random()%100 / 10.0f; r.size = 2.0f + esp_random()%3; }
  int lane = 1, score = 0; float speed = 0.11f; uint32_t last = millis();
  float sx[36], sy[36], sz[36];
  for (int i=0;i<36;i++) { sx[i]=(int)(esp_random()%200)-100; sy[i]=(int)(esp_random()%130)-65; sz[i]=10+esp_random()%90; }
  blockHeld();
  while (nvFrame()) {
    if (in.left && lane>0) lane--;
    if (in.right && lane<2) lane++;
    if (in.y) speed=0.17f; else speed=0.11f;
    uint32_t now=millis(); float dt=min(0.06f,(now-last)/1000.0f); last=now;
    for (int i=0;i<36;i++) { sz[i]-=speed*dt*60; if(sz[i]<1){sz[i]=90;sx[i]=(int)(esp_random()%200)-100;sy[i]=(int)(esp_random()%130)-65;} }
    for (auto &r:rocks) { r.z-=speed*dt*60; if(r.z<0.7f){ if(r.lane==lane) return score; score+=10; r.z=9.0f+esp_random()%70/10.0f; r.lane=esp_random()%3; } }
    cls(); sprite.fillRect(0,13,SW,SH-13,lgfx::color565(2,3,14));
    for(int i=0;i<36;i++){int x=SW/2+(int)(sx[i]*0.55f/sz[i]*30),y=66+(int)(sy[i]*0.55f/sz[i]*30);if(x>=0&&x<SW&&y>=14&&y<SH)sprite.drawPixel(x,y,C_TXT);}
    for(int l=0;l<3;l++){int x=SW/2+(l-1)*25;sprite.drawLine(SW/2+(l-1)*7,SH-3,x,20,C_DIM);}
    for(auto &r:rocks){int x=SW/2+(r.lane-1)*(int)(20+65/(r.z+0.5f));int size=constrain((int)(38/(r.z+0.4f)),3,28);int y=62-size/2;sprite.fillRoundRect(x-size/2,y,size,size,3,C_WARN);sprite.drawLine(x-size/2,y,x+size/2,y+size,C_BAD);}
    // cockpit / ship
    int shipX=SW/2+(lane-1)*25;sprite.fillTriangle(shipX,SH-14,shipX-9,SH-2,shipX+9,SH-2,C_ACC);sprite.drawFastHLine(shipX-3,SH-5,6,C_TXT);
    uiBar("Star Pilot 3D");tf(SW-3,2,C_ACC,1,lgfx::top_right,"%d",score);nvPresent();delay(12);
  }
  return -1;
}
static void appStarPilot3D() { runGame("Star Pilot 3D", playStarPilot3D); }

// ----------------------------- Neon Runner (perspective lane runner)
static int playNeonRunner() {
  struct Ob { int lane; float z; bool jumpable; } ob[7];
  for(auto &o:ob){o.lane=esp_random()%3;o.z=2+esp_random()%100/10.0f;o.jumpable=(esp_random()&1);}
  int lane=1,score=0;bool jumping=false;uint32_t jumpAt=0,last=millis();blockHeld();
  while(nvFrame()){
    if(in.left&&lane>0)lane--;if(in.right&&lane<2)lane++;
    if(in.a&&!jumping){jumping=true;jumpAt=millis();}
    if(jumping&&millis()-jumpAt>520)jumping=false;
    uint32_t now=millis();float dt=min(0.06f,(now-last)/1000.0f);last=now;
    for(auto &o:ob){o.z-=dt*(2.5f+score*0.015f);if(o.z<0.55f){if(o.lane==lane&&(!o.jumpable||!jumping))return score;score++;o.z=9.0f+esp_random()%50/10.0f;o.lane=esp_random()%3;o.jumpable=esp_random()&1;}}
    cls();sprite.fillRect(0,13,SW,SH-13,lgfx::color565(4,5,18));
    for(int y=20;y<SH;y+=12){int w=(y-12)*2;sprite.drawFastHLine(SW/2-w/2,y,w,C_PANEL);}
    for(int l=0;l<4;l++){float q=(l-1.5f);sprite.drawLine(SW/2+(int)(q*7),14,SW/2+(int)(q*65),SH,C_DIM);}
    for(auto &o:ob){int x=SW/2+(o.lane-1)*(int)(8+60/(o.z+0.4f));int size=constrain((int)(32/(o.z+0.3f)),3,28);int y=SH-18-size;if(o.jumpable){sprite.drawRoundRect(x-size/2,y,size,size/2,3,C_WARN);sprite.drawFastHLine(x-size/2,y+size/2,size,C_WARN);}else sprite.fillRoundRect(x-size/2,y,size,size,3,C_BAD);}
    int runnerX=SW/2+(lane-1)*27;int lift=jumping?16:0;sprite.fillCircle(runnerX,SH-18-lift,5,C_ACC);sprite.drawFastVLine(runnerX,SH-13-lift,9,C_ACC2);
    uiBar("Neon Runner");tf(SW-3,2,C_ACC,1,lgfx::top_right,"%d",score);txt("A JUMP",4,SH-10,C_DIM);nvPresent();delay(12);
  }
  return -1;
}
static void appNeonRunner(){runGame("Neon Runner",playNeonRunner);}

// ----------------------------- Gravity Lab
static void appGravityLab(){
  const int N=5;float x[N]={0,-28,24,10,-16},y[N]={0,8,-14,31,-34};
  float vx[N]={0,0.12f,-0.10f,-0.08f,0.07f},vy[N]={0,0.24f,0.18f,-0.04f,-0.12f};
  float mass[N]={0,1.0f,0.8f,1.3f,0.65f};float strength=1.0f;bool trails=true;
  static int16_t tx[N][24],ty[N][24];static uint8_t ti=0;memset(tx,0,sizeof tx);memset(ty,0,sizeof ty);
  while(nvFrame()){
    if(in.left)strength=max(0.2f,strength-0.1f);if(in.right)strength=min(3.0f,strength+0.1f);if(in.x)trails=!trails;
    for(int i=1;i<N;i++){float ax=-x[i]*0.0007f*strength,ay=-y[i]*0.0007f*strength;for(int j=1;j<N;j++)if(i!=j){float dx=x[j]-x[i],dy=y[j]-y[i],d2=dx*dx+dy*dy+45;float f=mass[j]*0.018f*strength/d2;ax+=dx*f;ay+=dy*f;}vx[i]=(vx[i]+ax)*0.999f;vy[i]=(vy[i]+ay)*0.999f;x[i]+=vx[i];y[i]+=vy[i];if(fabsf(x[i])>68||fabsf(y[i])>49){x[i]*=0.82f;y[i]*=0.82f;vx[i]*=-0.65f;vy[i]*=-0.65f;}}
    ti=(ti+1)%24;for(int i=1;i<N;i++){tx[i][ti]=SW/2+(int)x[i];ty[i][ti]=68+(int)y[i];}
    cls();uiBar("Gravity Lab");
    if(trails)for(int i=1;i<N;i++)for(int k=1;k<24;k++){int a=(ti+k-1)%24,b=(ti+k)%24;if(tx[i][a]&&tx[i][b])sprite.drawLine(tx[i][a],ty[i][a],tx[i][b],ty[i][b],i&1?C_ACC:C_ACC2);}
    sprite.fillCircle(SW/2,68,7,C_WARN);for(int i=1;i<N;i++){int r=2+(int)(mass[i]*2);sprite.fillCircle(SW/2+(int)x[i],68+(int)y[i],r,i&1?C_ACC:C_OK);}
    tf(4,SH-14,C_DIM,1,lgfx::top_left,"Gravity %.1f  X: trails",strength);nvPresent();delay(20);
  }
}
