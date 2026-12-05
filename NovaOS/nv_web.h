// NovaOS web file manager. Browser login: user "nova", password = PIN shown on the device screen.
// Hardening: per-session CSRF token on every state-changing request, timed lockout after failed logins,
// path/name validation (nv_core.h), size limits, atomic text save, security headers.
#pragma once

static WebServer *web = nullptr;
static String webPin, webTok;
static File webUp;
static String webUpPath;
static size_t webUpBytes = 0;
static bool webUpBad = false, webUpFailed = false;
static int webFails = 0;
static uint32_t webLockUntil = 0;
static const size_t WEB_MAX_UP = 128UL * 1024UL * 1024UL;  // per uploaded file
static const size_t WEB_MAX_EDIT = 32768;                   // text editor limit (read and write)

static String esc(const String &s) {
  String o; o.reserve(s.length() + 16);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '&') o += "&amp;"; else if (c == '"') o += "&quot;"; else if (c == '\'') o += "&#39;"; else o += c;
  }
  return o;
}
static String urlEnc(const String &s) {
  String o; char b[4];
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (isalnum(c) || c == '/' || c == '-' || c == '_' || c == '.') o += (char)c; else { snprintf(b, sizeof b, "%%%02X", c); o += b; }
  }
  return o;
}
static String parentOf(const String &p) { int i = p.lastIndexOf('/'); return i <= 0 ? String("/") : p.substring(0, i); }
static bool isTextName(String n) {
  static const char *e[] = { ".txt", ".md", ".json", ".ini", ".cfg", ".csv", ".log", ".py", ".c", ".h", ".cpp", ".ino", ".html", ".js", ".css", ".yaml", ".yml", ".xml", ".sh", ".bat" };
  n.toLowerCase();
  for (auto x : e) if (n.endsWith(x)) return true;
  return false;
}
static String headerName(const String &p) {
  String n = p.substring(p.lastIndexOf('/') + 1);
  for (size_t i = 0; i < n.length(); i++) { char c = n[i]; if (c == '"' || c == '\r' || c == '\n' || (uint8_t)c < 32) n.setCharAt(i, '_'); }
  return n;
}

static void webHdr() {
  web->sendHeader("X-Content-Type-Options", "nosniff");
  web->sendHeader("X-Frame-Options", "DENY");
  web->sendHeader("Referrer-Policy", "no-referrer");
  web->sendHeader("Cache-Control", "no-store");
}
static bool webAuth() {
  if ((int32_t)(webLockUntil - millis()) > 0) { webHdr(); web->send(429, "text/plain", "too many attempts, wait a minute"); return false; }
  if (web->authenticate("nova", webPin.c_str())) { webFails = 0; return true; }
  if (++webFails >= 10) { webFails = 0; webLockUntil = millis() + 60000UL; }
  webHdr();
  web->requestAuthentication(BASIC_AUTH, "NovaOS", "login: nova, password: PIN from the device screen");
  return false;
}
// Browsers resend cached Basic credentials to any page that targets this host, so POSTs also need the token.
static bool webCsrf() {
  if (web->arg("k") == webTok) return true;
  webHdr();
  web->send(403, "text/plain", "bad token, reload the page");
  return false;
}
static void webBack(const String &d) {
  webHdr();
  web->sendHeader("Location", "/?d=" + urlEnc(d.length() ? d : String("/")));
  web->send(303);
}

static void webIndex() {
  if (!webAuth()) return;
  String d = web->arg("d"); if (!d.length()) d = "/";
  if (!nvSafePath(d)) { webHdr(); web->send(400, "text/plain", "bad path"); return; }
  File dir = VFS().open(d);
  if (!dir || !dir.isDirectory()) { webHdr(); web->send(404, "text/plain", "not found"); return; }
  String ed = urlEnc(d);
  String kf = "<input type=hidden name=k value='" + webTok + "'>";
  webHdr();
  web->setContentLength(CONTENT_LENGTH_UNKNOWN);
  web->send(200, "text/html; charset=utf-8", "");
  String h = "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>NovaOS</title><style>body{font-family:sans-serif;background:#110a22;color:#eee;max-width:720px;margin:auto;padding:8px}a{color:#ff2a6a;text-decoration:none}li{margin:6px 0}small{color:#998}form{display:inline}button{background:#2a2250;color:#eee;border:1px solid #ff2a6a;border-radius:4px}input{color:#eee;background:#1d1638}</style><h3>NovaOS " + esc(d) + "</h3>";
  if (d != "/") h += "<a href='/?d=" + urlEnc(parentOf(d)) + "'>[ .. ]</a>";
  h += "<ul>";
  web->sendContent(h);
  File f; int n = 0; bool more = false;
  while ((f = dir.openNextFile())) {
    if (n++ >= 400) { more = true; f.close(); break; }
    String nm = f.name(), full = (d == "/" ? "" : d) + "/" + nm, e = urlEnc(full), r;
    if (f.isDirectory()) r = "<li>[dir] <a href='/?d=" + e + "'>" + esc(nm) + "/</a>";
    else {
      r = "<li><a href='/get?f=" + e + "'>" + esc(nm) + "</a> <small>" + fmtSize(f.size()) + "</small>";
      if (isTextName(nm) && f.size() <= WEB_MAX_EDIT) r += " <a href='/edit?f=" + e + "'>[edit]</a>";
    }
    r += " <form method=POST action='/del' onsubmit=\"return confirm('Delete?')\"><input type=hidden name=f value='" + esc(full) + "'><input type=hidden name=d value='" + esc(d) + "'>" + kf + "<button>del</button></form>";
    f.close();
    web->sendContent(r);
  }
  dir.close();
  if (more) web->sendContent("<li><small>list truncated at 400 entries</small>");
  web->sendContent("</ul><hr><form method=POST action='/mk'><input type=hidden name=d value='" + esc(d) + "'>" + kf + "<input name=n placeholder='new folder'> <button>create</button></form><br><br><form method=POST action='/up?d=" + ed + "&k=" + webTok + "' enctype='multipart/form-data'><input type=file name=f multiple> <button>upload</button></form>");
  web->sendContent("");
}
static void webGet() {
  if (!webAuth()) return;
  String p = web->arg("f");
  if (!nvSafePath(p)) { webHdr(); web->send(400, "text/plain", "bad path"); return; }
  File f = VFS().open(p);
  if (!f || f.isDirectory()) { webHdr(); web->send(404, "text/plain", "not found"); return; }
  webHdr();
  web->sendHeader("Content-Disposition", "attachment; filename=\"" + headerName(p) + "\"");
  web->streamFile(f, "application/octet-stream");
  f.close();
}
static void webDel() {
  if (!webAuth() || !webCsrf()) return;
  String p = web->arg("f"), d = web->arg("d");
  if (nvSafePath(p) && p != "/") {
    File t = VFS().open(p); bool isDir = t && t.isDirectory(); t.close();
    if (isDir) VFS().rmdir(p); else VFS().remove(p);
  }
  webBack(d);
}
static void webMk() {
  if (!webAuth() || !webCsrf()) return;
  String d = web->arg("d"), n = nvCleanName(web->arg("n"));
  if (nvSafePath(d) && n.length()) VFS().mkdir((d == "/" ? "" : d) + "/" + n);
  webBack(d);
}
static void webEdit() {
  if (!webAuth()) return;
  String p = web->arg("f");
  if (!nvSafePath(p) || !isTextName(p)) { webHdr(); web->send(400, "text/plain", "bad path"); return; }
  File f = VFS().open(p);
  if (!f || f.isDirectory() || f.size() > WEB_MAX_EDIT) { webHdr(); web->send(404, "text/plain", "not found or too big"); return; }
  String body; body.reserve(f.size() + 1);
  uint8_t buf[256]; int got;
  while ((got = f.read(buf, sizeof buf)) > 0) body.concat((const char *)buf, got);
  f.close();
  String h = "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Edit</title><body style='background:#110a22;color:#eee;font-family:sans-serif'><h3>" + esc(p) + "</h3><form method=POST action='/save'><input type=hidden name=f value='" + esc(p) + "'><input type=hidden name=k value='" + webTok + "'><textarea name=t rows=26 style='width:100%;background:#1d1638;color:#eee;font-family:monospace'>" + esc(body) + "</textarea><br><button>Save</button> <a style='color:#ff2a6a' href='/?d=" + urlEnc(parentOf(p)) + "'>cancel</a></form>";
  webHdr();
  web->send(200, "text/html; charset=utf-8", h);
}
static void webSave() {
  if (!webAuth() || !webCsrf()) return;
  String p = web->arg("f");
  if (!nvSafePath(p) || !isTextName(p) || p.length() > 190) { webHdr(); web->send(400, "text/plain", "bad path"); return; }
  const String &t = web->arg("t");
  if (t.length() > WEB_MAX_EDIT * 2) { webHdr(); web->send(413, "text/plain", "too big"); return; }
  File chk = VFS().open(p); bool okTarget = chk && !chk.isDirectory(); chk.close();
  if (!okTarget) { webHdr(); web->send(404, "text/plain", "not found"); return; }
  // Write to a temp file first so a failed write cannot destroy the original.
  String tmp = p + ".nvtmp";
  File f = VFS().open(tmp, FILE_WRITE);
  if (!f) { webHdr(); web->send(500, "text/plain", "write failed"); return; }
  size_t w = f.write((const uint8_t *)t.c_str(), t.length());
  f.close();
  if (w != t.length()) { VFS().remove(tmp); webHdr(); web->send(500, "text/plain", "write failed (card full?)"); return; }
  // Keep the old file recoverable until the replacement has been installed.
  String bak = p + ".nvbak";
  if (VFS().exists(bak)) { VFS().remove(tmp); webHdr(); web->send(409, "text/plain", "backup exists; resolve .nvbak first"); return; }
  if (!VFS().rename(p, bak)) { VFS().remove(tmp); webHdr(); web->send(500, "text/plain", "cannot protect original file"); return; }
  if (!VFS().rename(tmp, p)) {
    bool restored = VFS().rename(bak, p);
    webHdr(); web->send(500, "text/plain", restored ? "replace failed; original restored" : "replace failed; original preserved as .nvbak"); return;
  }
  VFS().remove(bak);
  webBack(parentOf(p));
}
static void webUpDone() {
  if (!webAuth() || !webCsrf()) return;
  if (webUpFailed) { webUpFailed = false; webHdr(); web->send(500, "text/plain", "upload failed (too big, card full or bad name)"); return; }
  webBack(web->arg("d"));
}
static void webUpData() {
  if (!web->authenticate("nova", webPin.c_str()) || web->arg("k") != webTok) return;
  HTTPUpload &u = web->upload();
  if (u.status == UPLOAD_FILE_START) {
    webUpBad = false; webUpBytes = 0; webUpPath = "";
    String d = web->arg("d"); if (!nvSafePath(d)) d = "/";
    String nm = nvCleanName(u.filename);
    if (!nm.length()) { webUpBad = webUpFailed = true; return; }
    File dd = VFS().open(d); bool ok = dd && dd.isDirectory(); dd.close();
    if (!ok) { webUpBad = webUpFailed = true; return; }
    webUpPath = (d == "/" ? "" : d) + "/" + nm;
    webUp = VFS().open(webUpPath, FILE_WRITE);
    if (!webUp) webUpBad = webUpFailed = true;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (webUp && !webUpBad) {
      webUpBytes += u.currentSize;
      if (webUpBytes > WEB_MAX_UP || webUp.write(u.buf, u.currentSize) != u.currentSize) {
        webUpBad = webUpFailed = true; webUp.close(); VFS().remove(webUpPath);
      }
    }
  } else if (u.status == UPLOAD_FILE_END) {
    if (webUp) webUp.close();
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    if (webUp) { webUp.close(); VFS().remove(webUpPath); }
    webUpFailed = true;
  }
}

void appWebServer() {
  bool ap = false;
  if (!wifiUp()) {
    if (!confirm("No WiFi. Start AP?")) return;
    ap = true;
  }
  if (!needSD()) return;
  webPin = String(100000 + esp_random() % 900000);
  webTok = String(esp_random(), HEX) + String(esp_random(), HEX);
  String apPass = String(10000000 + esp_random() % 90000000);
  if (ap) {
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP("NovaOS", apPass.c_str(), 1, 0, 2)) { WiFi.mode(WIFI_STA); toast("AP start failed"); return; }
  }
  String ip = ap ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
  webFails = 0; webLockUntil = 0; webUpFailed = false;
  web = new WebServer(80);
  web->on("/", HTTP_GET, webIndex);
  web->on("/get", HTTP_GET, webGet);
  web->on("/edit", HTTP_GET, webEdit);
  web->on("/save", HTTP_POST, webSave);
  web->on("/del", HTTP_POST, webDel);
  web->on("/mk", HTTP_POST, webMk);
  web->on("/up", HTTP_POST, webUpDone, webUpData);
  web->begin();
  blockHeld();
  while (nvFrame()) {
    web->handleClient();
    cls(); uiBar("Web files");
    int y = 18;
    if (ap) {
      tf(4, y, C_DIM, 1, lgfx::top_left, "WiFi  NovaOS"); y += 11;
      tf(4, y, C_WARN, 1, lgfx::top_left, "pass  %s", apPass.c_str()); y += 14;
    }
    tf(4, y, C_ACC, 1, lgfx::top_left, "http://%s", ip.c_str()); y += 14;
    tf(4, y, C_DIM, 1, lgfx::top_left, "user"); tf(40, y, C_TXT, 1, lgfx::top_left, "nova"); y += 11;
    tf(4, y, C_DIM, 1, lgfx::top_left, "pass"); tf(40, y, C_TXT, 2, lgfx::top_left, "%s", webPin.c_str());
    uiHint("hold click = stop");
    nvPresent();
  }
  if (webUp) webUp.close();
  web->stop(); delete web; web = nullptr;
  webPin = ""; webTok = "";
  if (ap) { WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); }
}
