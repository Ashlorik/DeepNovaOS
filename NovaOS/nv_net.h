// NovaOS network tools: WiFi scan/connect, channel analyzer, NTP, SD web server.
#pragma once

static bool wifiUp() { return WiFi.status() == WL_CONNECTED; }

static bool wifiJoin(const String &ssid, const String &pass, uint32_t ms) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t = millis();
  while (!wifiUp() && millis() - t < ms && nvFrame()) {
    cls(); uiBar("WiFi");
    txt("connecting", SW / 2, 40, C_TXT, 1, lgfx::top_center);
    txt(ssid.c_str(), SW / 2, 56, C_ACC, 1, lgfx::top_center);
    int w = ((millis() - t) / 4) % 100;
    sprite.drawRect(30, 80, 100, 6, C_DIM); sprite.fillRect(31, 81, w, 4, C_ACC);
    nvPresent();
  }
  return wifiUp();
}

static int wifiScanNow() {
  cls(); uiBar("WiFi"); txt("scanning...", SW / 2, 56, C_DIM, 1, lgfx::top_center); nvPresent();
  WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks();
  return n < 0 ? 0 : n;
}

void appWifi() {
  while (true) {
    String saved = prefs.getString("ssid", "");
    std::vector<String> it;
    it.push_back(wifiUp() ? "Connected: " + WiFi.SSID() : "Scan and connect");
    if (saved.length()) it.push_back("Saved: " + saved);
    if (wifiUp()) it.push_back("Disconnect");
    if (saved.length()) it.push_back("Forget saved");
    int s = uiMenu("WiFi", it);
    if (s < 0) return;
    String c = it[s];
    if (c.startsWith("Saved:")) {
      if (wifiJoin(saved, prefs.getString("pass", ""), 12000)) toast("Connected"); else toast("Failed");
    } else if (c == "Disconnect") { WiFi.disconnect(); toast("Disconnected"); }
    else if (c == "Forget saved") { prefs.remove("ssid"); prefs.remove("pass"); toast("Forgotten"); }
    else if (c.startsWith("Connected:")) {
      cls(); uiBar("WiFi");
      tf(4, 20, C_TXT, 1, lgfx::top_left, "%s", WiFi.SSID().c_str());
      tf(4, 34, C_DIM, 1, lgfx::top_left, "IP %s", WiFi.localIP().toString().c_str());
      tf(4, 46, C_DIM, 1, lgfx::top_left, "GW %s", WiFi.gatewayIP().toString().c_str());
      tf(4, 58, C_DIM, 1, lgfx::top_left, "RSSI %d dBm", WiFi.RSSI());
      tf(4, 70, C_DIM, 1, lgfx::top_left, "CH %d", (int)WiFi.channel());
      nvPresent(); blockHeld();
      while (nvFrame() && !in.ok) delay(10);
    } else {
      int n = wifiScanNow();
      if (!n) { toast("None found"); continue; }
      std::vector<int> idx(n);
      for (int i = 0; i < n; i++) idx[i] = i;
      std::sort(idx.begin(), idx.end(), [](int a, int b) { return WiFi.RSSI(a) > WiFi.RSSI(b); });
      std::vector<String> nets;
      for (int i : idx) nets.push_back(String(WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? " " : "*") + WiFi.SSID(i) + " " + WiFi.RSSI(i));
      int p = uiMenu("Networks", nets);
      if (p < 0) { WiFi.scanDelete(); continue; }
      int k = idx[p];
      String ssid = WiFi.SSID(k), pass;
      bool open = WiFi.encryptionType(k) == WIFI_AUTH_OPEN;
      WiFi.scanDelete();  // results are no longer needed, free the memory
      if (!open && !keyboard("Password", pass, 63)) continue;
      if (wifiJoin(ssid, pass, 15000)) { prefs.putString("ssid", ssid); prefs.putString("pass", pass); toast("Connected"); }
      else toast("Failed");
    }
  }
}

void appWifiScan() {
  int n = wifiScanNow();
  if (!n) { toast("None found"); return; }
  const uint16_t pal[6] = { C_ACC, C_ACC2, C_OK, C_WARN, 0x041F, 0xA01F };
  while (nvFrame()) {
    if (in.ok) n = wifiScanNow();
    cls(); uiBar("Channels");
    sprite.drawFastHLine(0, 108, SW, C_DIM);
    for (int c = 1; c <= 13; c++) tf(c * 11 + 4, 111, C_DIM, 1, lgfx::top_center, "%d", c);
    for (int i = 0; i < n && i < 24; i++) {
      int ch = WiFi.channel(i); if (ch < 1 || ch > 13) continue;
      int h = constrain((WiFi.RSSI(i) + 100) * 90 / 70, 6, 90);
      int cx = ch * 11 + 4;
      uint16_t c = pal[i % 6];
      sprite.drawLine(cx - 15, 108, cx - 4, 108 - h, c); sprite.drawLine(cx - 4, 108 - h, cx + 4, 108 - h, c); sprite.drawLine(cx + 4, 108 - h, cx + 15, 108, c);
    }
    tf(SW - 3, 2, C_ACC, 1, lgfx::top_right, "%d nets", n);
    uiHint("ok rescan");
    nvPresent();
  }
  WiFi.scanDelete();
}

void appNtp() {
  if (!wifiUp()) { toast("No WiFi"); return; }
  // timeValid() is already true after "Set clock", which made the old code report a sync that never happened.
  // Zero the clock for the wait and restore it if the servers do not answer.
  struct timeval keep; gettimeofday(&keep, nullptr);
  struct timeval zero = { 0, 0 }; settimeofday(&zero, nullptr);
  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  uint32_t t = millis();
  while (!timeValid() && millis() - t < 10000 && nvFrame()) {
    cls(); uiBar("NTP"); txt("syncing...", SW / 2, 56, C_DIM, 1, lgfx::top_center); nvPresent();
  }
  if (!timeValid()) { settimeofday(&keep, nullptr); toast("NTP failed, clock kept"); }
  else toast("Time synced");
}
