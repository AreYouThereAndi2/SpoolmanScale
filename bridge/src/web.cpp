#include "web.h"

#include <ArduinoJson.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <errno.h>
#include <lwip/sockets.h>
#include <uri/UriBraces.h>

#include "assets_gz.h"
#include "auth.h"
#include "auth_util.h"
#include "bridge.h"
#include "jobs.h"
#include "keys.h"
#include "media.h"
#include "net.h"
#include "printer.h"

// The largest job /api/print takes. The body is streamed to the printer as it
// arrives, so this is a sanity limit, not a buffer: a 50 x 30 mm label is
// about 12 kB, a 100 x 150 mm one about 70 kB.
#define MAX_JOB_BYTES (256 * 1024)
// /api/print/bitmap: a 2 m receipt at 384 dots is 96 kB.
#define MAX_BITMAP_BYTES (128 * 1024)
// A client that takes nothing for this long is dropped (a phone that left
// the setup access point, a tab that was closed).
#define SEND_STALL_MS 3000
#define SEND_PIECE 1436

static WebServer server(80);
static uint32_t  s_restartAt = 0;

// ---------------------------------------------------------------- sending

// Writes the body straight to the socket, in pieces of one TCP segment,
// without blocking: NetworkClient::write() retries a full send buffer ten
// times a second apart and logs every try, which held the loop for 10 s
// per write when a phone had gone away. Here a client that takes nothing
// for SEND_STALL_MS is closed instead.
static bool sendRaw(const uint8_t* data, size_t len) {
  NetworkClient& c = server.client();
  const int fd = c.fd();
  if (fd < 0) return false;
  uint32_t last = millis();
  while (len > 0) {
    const size_t k = len < SEND_PIECE ? len : SEND_PIECE;
    const int n = ::send(fd, data, k, MSG_DONTWAIT);
    if (n > 0) {
      data += n;
      len -= n;
      last = millis();
      continue;
    }
    if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) break;
    if (millis() - last > SEND_STALL_MS) break;
    delay(5);
  }
  if (len > 0) {
    logLine("HTTP: client %s stopped taking data, closed", c.remoteIP().toString().c_str());
    c.stop();
    return false;
  }
  return true;
}

// Every answer carries this: the scale and the filament_to_bambuddy page call
// from other origins, and a browser would otherwise hide the answer from them.
static void cors() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
}

// Status line and headers through WebServer (small), the body through
// sendRaw().
static void beginBody(int code, const char* type, size_t len, bool gzip) {
  cors();
  server.sendHeader("Cache-Control", gzip ? "max-age=300" : "no-store");
  if (gzip) server.sendHeader("Content-Encoding", "gzip");
  server.setContentLength(len);
  server.send(code, type, "");
}

// Collects output in 512 byte pieces for sendRaw(): JSON is written
// straight out, never built as one String (the heap has no large blocks).
class RawPrint : public Print {
 public:
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* d, size_t n) override {
    for (size_t i = 0; i < n; i++) {
      _buf[_n++] = d[i];
      if (_n == sizeof(_buf)) flush();
    }
    return n;
  }
  void flush() override {
    if (_n && _ok) _ok = sendRaw(_buf, _n);
    _n = 0;
  }
  bool ok() const { return _ok; }

 private:
  uint8_t _buf[512];
  size_t _n = 0;
  bool _ok = true;
};

static void sendJson(int code, const JsonDocument& doc) {
  beginBody(code, "application/json", measureJson(doc), false);
  RawPrint out;
  serializeJson(doc, out);
  out.flush();
}

// field: which input was wrong (media profiles), nullptr for none.
static void sendError(int code, const char* error, const char* field = nullptr) {
  if (code == 429) server.sendHeader("Retry-After", String(authRetryAfter() ? authRetryAfter() : 1));
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = error;
  if (field) doc["field"] = field;
  sendJson(code, doc);
}

static void sendOk() {
  JsonDocument doc;
  doc["ok"] = true;
  sendJson(200, doc);
}

// ---------------------------------------------------------------- auth

static String clientIp() {
  return server.client().remoteIP().toString();
}

// 0 when the request may do what scope needs: an API key with the scope, or
// (when one is set) the admin password as "Authorization: Basic", which
// counts as admin. No password and no key: open. 401, 403 or 429 (wrong
// passwords locked out) otherwise.
static int authCode(uint8_t scope) {
  const bool pw = authHasPassword();
  if (!pw && keysCount() == 0) return 0;
  const String key = server.header("X-Api-Key");
  int c = 401;
  if (!key.isEmpty()) {
    c = keysCheck(key, scope);
    if (c == 0) return 0;
  }
  if (pw) {
    const String basic = server.header("Authorization");
    if (!basic.isEmpty()) {
      const int b = authCheckBasic(basic, clientIp());
      if (b == 0) return 0;
      // A key that was right but lacks the scope says more than a lockout.
      if (c != 403) c = b;
    }
  }
  return c;
}

static const char* authError(int code) {
  return code == 401 ? "api key" : code == 429 ? "too many attempts" : "scope";
}

static bool require(uint8_t scope) {
  const int c = authCode(scope);
  if (c == 0) return true;
  sendError(c, authError(c));
  return false;
}

static bool parseBody(JsonDocument& doc) {
  if (deserializeJson(doc, server.arg("plain")) != DeserializationError::Ok || !doc.is<JsonObject>()) {
    sendError(400, "bad json");
    return false;
  }
  return true;
}

static void sendJobResult(const JobResult& r) {
  if (r.status != JOB_OK) {
    JsonDocument doc;
    doc["ok"] = false;
    doc["error"] = jobErrorText(r.status);
    sendJson(jobHttpStatus(r.status), doc);
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["bytes"] = r.bytes;
  doc["ms"] = r.ms;
  sendJson(200, doc);
}

// 404 "unknown media" / 409 "media mismatch" with the ids.
static void sendMediaError(int code, const String& requested) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = code == 404 ? "unknown media" : "media mismatch";
  doc["loaded"] = mediaLoadedId();
  doc["requested"] = requested;
  sendJson(code, doc);
}

static void sendReply(const JobReply& r, const MediaProfile& m, const String& requested) {
  if (r.code == 409 && !strcmp(r.error, "media mismatch")) {
    sendMediaError(409, requested);
    return;
  }
  JsonDocument doc;
  jobReplyJson(r, m, doc.to<JsonObject>());
  sendJson(r.code, doc);
}

static String localIp() {
  return netConnected() ? netIp() : WiFi.softAPIP().toString();
}

// ---------------------------------------------------------------- status

static void handleStatus() {
  JsonDocument doc;
  doc["ok"] = true;
  doc["name"] = BRIDGE_NAME;
  doc["version"] = BRIDGE_VERSION;
  doc["api"] = BRIDGE_API;
  printerStatusJson(doc["printer"].to<JsonObject>());
  doc["busy"] = printerBusy();
  doc["jobs"] = printerJobCount();
  if (!printerLastJobJson(doc["last"].to<JsonObject>())) doc["last"] = nullptr;
  MediaProfile m;
  mediaLoaded(&m);
  const MediaGeom g = mediaGeomOf(m);
  JsonObject mo = doc["media"].to<JsonObject>();
  mo["loaded"] = m.id;
  mo["name"] = m.name;
  mo["kind"] = m.kind == MEDIA_LABEL ? "label" : "continuous";
  mo["layout_w_dots"] = g.layout_w;
  if (m.kind == MEDIA_LABEL) mo["layout_h_dots"] = g.layout_h;
  else mo["layout_h_dots"] = nullptr;
  doc["keys"] = keysCount();
  // Beyond the spec, for the page: what it shows and fills in.
  doc["hostname"] = cfg.hostname;
  doc["auth"] = keysCount() > 0 || authHasPassword();
  doc["password"] = authHasPassword();
  doc["uptime"] = millis() / 1000;
  JsonObject w = doc["wifi"].to<JsonObject>();
  w["ssid"] = netSsid();
  w["ip"] = netIp();
  w["rssi"] = netRssi();
  w["ap"] = netPortalActive();
  w["ap_name"] = netPortalActive() ? netApName() : String("");
  doc["heap"] = heapFree();
  doc["heap_largest"] = heapLargest();
  sendJson(200, doc);
}

// ---------------------------------------------------------------- raw TSPL

// The body of /api/print is not collected: WebServer hands it over in pieces
// of up to 1436 bytes (its "raw" mode for bodies that are not forms), and each
// piece goes to the printer before the next is read. TCP holds the sender
// back while the printer is slower than the network.
struct RawJob {
  bool        started;
  bool        active;
  int         code;
  const char* error;
  JobResult   result;
};
static RawJob s_raw;

static void printBody() {
  // Also called for a multipart upload; that is not a job.
  if (!server.hasRaw()) return;
  HTTPRaw& raw = server.raw();
  switch (raw.status) {
    case RAW_START: {
      s_raw = RawJob();
      s_raw.started = true;
      const int len = server.clientContentLength();
      logLine("HTTP: print job, %d bytes from %s", len, server.client().remoteIP().toString().c_str());
      const int auth = authCode(SCOPE_PRINT);
      if (auth) {
        s_raw.code = auth;
        s_raw.error = authError(auth);
      } else if (len <= 0) {
        s_raw.code = 400;
        s_raw.error = "empty";
      } else if (len > MAX_JOB_BYTES) {
        s_raw.code = 413;
        s_raw.error = "too large";
      } else {
        const JobStatus st = jobBegin();
        if (st == JOB_OK) {
          s_raw.active = true;
        } else {
          s_raw.code = jobHttpStatus(st);
          s_raw.error = jobErrorText(st);
        }
      }
      break;
    }
    case RAW_WRITE:
      // A failed write marks the job; the rest of the body is read and
      // dropped so the answer can still be sent.
      if (s_raw.active) jobWrite(raw.buf, raw.currentSize);
      break;
    case RAW_END:
      if (s_raw.active) {
        s_raw.active = false;
        s_raw.result = jobEnd(false);
        s_raw.code = jobHttpStatus(s_raw.result.status);
        s_raw.error = jobErrorText(s_raw.result.status);
      }
      break;
    case RAW_ABORTED:
      if (s_raw.active) {
        s_raw.active = false;
        s_raw.result = jobEnd(true);
      }
      // WebServer sends no answer after an abort, so nothing reads this.
      s_raw.started = false;
      break;
  }
}

static void handlePrint() {
  if (!s_raw.started) {
    // No Content-Length (chunked) or a form: nothing came through raw mode.
    if (require(SCOPE_PRINT)) sendError(400, "empty");
    return;
  }
  s_raw.started = false;
  if (s_raw.code == 200) {
    sendJobResult(s_raw.result);
  } else {
    sendError(s_raw.code, s_raw.error);
  }
}

// ---------------------------------------------------------------- bitmap

// Errors found before the body is taken; the body is then read and dropped.
struct PreCheck {
  bool        started = false;
  int         code = 0;
  const char* error = "";
  String      requested;
  MediaProfile m;
};
static PreCheck s_pre;

// Auth and media for a print request with a body. False with s_pre set when
// it may not go ahead.
static bool preCheck(bool mediaFromQuery) {
  s_pre = PreCheck();
  s_pre.started = true;
  const int auth = authCode(SCOPE_PRINT);
  if (auth) {
    s_pre.code = auth;
    s_pre.error = authError(auth);
    return false;
  }
  if (mediaFromQuery) {
    s_pre.requested = server.arg("media");
    const int mc = jobMedia(s_pre.requested, &s_pre.m);
    if (mc) {
      s_pre.code = mc;
      s_pre.error = mc == 404 ? "unknown media" : "media mismatch";
      return false;
    }
  }
  return true;
}

static void sendPreError() {
  if (s_pre.code == 404 || s_pre.code == 409) {
    if (!strcmp(s_pre.error, "unknown media") || !strcmp(s_pre.error, "media mismatch")) {
      sendMediaError(s_pre.code, s_pre.requested);
      return;
    }
  }
  sendError(s_pre.code, s_pre.error);
}

static void bitmapBody() {
  if (!server.hasRaw()) return;
  HTTPRaw& raw = server.raw();
  switch (raw.status) {
    case RAW_START: {
      if (!preCheck(true)) break;
      const int len = server.clientContentLength();
      const int copies = server.hasArg("copies") ? server.arg("copies").toInt() : 1;
      const int rw = server.header("X-Width").toInt();
      const int rh = server.header("X-Height").toInt();
      logLine("HTTP: bitmap, %d bytes, media %s, %d cop%s", len, s_pre.m.id, copies, copies == 1 ? "y" : "ies");
      if (len <= 0) {
        s_pre.code = 400;
        s_pre.error = "empty";
      } else if (len > MAX_BITMAP_BYTES) {
        s_pre.code = 413;
        s_pre.error = "too large";
      } else if (copies < 1 || copies > 20) {
        s_pre.code = 400;
        s_pre.error = "copies";
      } else if ((rw > 0) != (rh > 0)) {
        s_pre.code = 400;
        s_pre.error = "bad size";
      } else {
        bitmapStart(s_pre.m, copies, rw, rh, len);
      }
      break;
    }
    case RAW_WRITE:
      if (s_pre.code == 0) bitmapData(raw.buf, raw.currentSize);
      break;
    case RAW_END:
      if (s_pre.code == 0) bitmapEnd();
      break;
    case RAW_ABORTED:
      if (s_pre.code == 0) bitmapAbort();
      s_pre.started = false;
      break;
  }
}

static void handleBitmap() {
  if (!s_pre.started) {
    if (require(SCOPE_PRINT)) sendError(400, "empty");
    return;
  }
  s_pre.started = false;
  if (s_pre.code) {
    sendPreError();
    return;
  }
  sendReply(bitmapReply(), s_pre.m, s_pre.requested);
}

// ---------------------------------------------------------------- document

static void documentBody() {
  if (!server.hasRaw()) return;
  HTTPRaw& raw = server.raw();
  switch (raw.status) {
    case RAW_START:
      if (preCheck(false)) docBodyStart(server.clientContentLength());
      break;
    case RAW_WRITE:
      if (s_pre.code == 0) docBodyData(raw.buf, raw.currentSize);
      break;
    case RAW_END:
      if (s_pre.code == 0) docBodyEnd();
      break;
    case RAW_ABORTED:
      if (s_pre.code == 0) docBodyAbort();
      s_pre.started = false;
      break;
  }
}

// Rows of the preview as PBM, straight to the client.
class PbmSink : public RowSink {
 public:
  explicit PbmSink(int w) : _rb(rowBytes(w)) {}
  bool row(const uint8_t* bits) override { return _out.write(bits, _rb), _out.ok(); }
  bool done() {
    _out.flush();
    return _out.ok();
  }

 private:
  int _rb;
  RawPrint _out;
};

static void runDocument(bool preview) {
  if (!s_pre.started) {
    if (require(SCOPE_PRINT)) sendError(400, "empty");
    return;
  }
  s_pre.started = false;
  if (s_pre.code) {
    sendPreError();
    return;
  }
  if (docBodyReply().code != 200) {
    const JobReply& r = docBodyReply();
    sendError(r.code, r.error);
    return;
  }
  MediaProfile m;
  int w = 0, h = 0;
  const String requested = server.arg("media");
  const JobReply prep = docPrepare(requested, &m, &w, &h);
  if (prep.code != 200) {
    docFinish();
    sendReply(prep, m, requested.isEmpty() ? String(m.id) : requested);
    return;
  }
  if (preview) {
    char hdr[24];
    const int hl = pbmWriteHeader(hdr, w, h);
    server.sendHeader("X-Media", m.id);
    beginBody(200, "image/x-portable-bitmap", (size_t)hl + (size_t)rowBytes(w) * h, false);
    if (sendRaw((const uint8_t*)hdr, hl)) {
      PbmSink sink(w);
      if (!docPreview(sink) || !sink.done()) logLine("HTTP: preview cut short");
    }
    docFinish();
    return;
  }
  const JobReply r = docPrint();
  docFinish();
  sendReply(r, m, requested);
}

static void handleDocument() {
  runDocument(server.arg("preview") == "1" || server.arg("preview") == "true");
}

static void handlePreview() {
  runDocument(true);
}

// ---------------------------------------------------------------- test

static void handleTest() {
  if (!require(SCOPE_PRINT)) return;
  const String requested = server.arg("media");
  MediaProfile m;
  const int mc = jobMedia(requested, &m);
  if (mc) {
    sendMediaError(mc, requested);
    return;
  }
  logLine("HTTP: test label for %s", m.id);
  sendReply(jobTestLabel(m, localIp(), cfg.hostname), m, requested);
}

// ---------------------------------------------------------------- media

static void handleMediaList() {
  if (!require(SCOPE_PRINT)) return;
  // One profile at a time, measured first, so no large buffer is needed.
  static const char HEAD1[] = "{\"ok\":true,\"loaded\":\"";
  static const char HEAD2[] = "\",\"media\":[";
  static const char TAIL[] = "]}";
  const char* loaded = mediaLoadedId();
  size_t len = strlen(HEAD1) + strlen(loaded) + strlen(HEAD2) + strlen(TAIL);
  MediaProfile p;
  int count = 0;
  for (int i = 0; mediaAt(i, &p); i++, count++) {
    JsonDocument d;
    mediaToJson(p, d.to<JsonObject>());
    len += measureJson(d) + (i ? 1 : 0);
  }
  beginBody(200, "application/json", len, false);
  RawPrint out;
  out.print(HEAD1);
  out.print(loaded);
  out.print(HEAD2);
  for (int i = 0; i < count && mediaAt(i, &p); i++) {
    JsonDocument d;
    mediaToJson(p, d.to<JsonObject>());
    if (i) out.print(',');
    serializeJson(d, out);
  }
  out.print(TAIL);
  out.flush();
}

static void sendProfile(int code, const MediaProfile& p) {
  JsonDocument d;
  JsonObject o = d.to<JsonObject>();
  o["ok"] = true;
  mediaToJson(p, o);
  sendJson(code, d);
}

static bool findOr404(const String& id, MediaProfile* p) {
  if (mediaFind(id.c_str(), p)) return true;
  sendError(404, "unknown media");
  return false;
}

static void handleMediaGet() {
  if (!require(SCOPE_PRINT)) return;
  MediaProfile p;
  if (findOr404(server.pathArg(0), &p)) sendProfile(200, p);
}

static void handleMediaCreate() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  if (!parseBody(doc)) return;
  MediaProfile p;
  memset(&p, 0, sizeof(p));
  p.kind = MEDIA_LABEL;
  p.gap10 = 30;
  p.density = 10;
  p.xOffset = -1;
  p.feed10 = 50;
  p.sensor = SENSOR_GAP;
  p.mark10 = MEDIA_MARK_DEFAULT10;
  if (doc["kind"] == "continuous") p.kind = MEDIA_CONTINUOUS;
  const char* error = "";
  const char* field = nullptr;
  int c = mediaApplyJson(p, doc.as<JsonObjectConst>(), true, &error, &field);
  if (c) {
    sendError(c, error, field);
    return;
  }
  c = mediaCreate(p, &error);
  if (c) {
    sendError(c, error);
    return;
  }
  sendProfile(201, p);
}

static void handleMediaUpdate() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  if (!parseBody(doc)) return;
  MediaProfile p;
  if (!findOr404(server.pathArg(0), &p)) return;
  const char* error = "";
  const char* field = nullptr;
  const int c = mediaApplyJson(p, doc.as<JsonObjectConst>(), false, &error, &field);
  if (c) {
    sendError(c, error, field);
    return;
  }
  if (!mediaUpdate(p)) {
    sendError(507, "storage full");
    return;
  }
  logLine("Media: \"%s\" changed", p.id);
  sendProfile(200, p);
}

static void handleMediaDelete() {
  if (!require(SCOPE_ADMIN)) return;
  const int c = mediaDelete(server.pathArg(0).c_str());
  if (c == 404) sendError(404, "unknown media");
  else if (c == 409) sendError(409, "builtin");
  else sendOk();
}

static void handleMediaReset() {
  if (!require(SCOPE_ADMIN)) return;
  MediaProfile p;
  const int c = mediaReset(server.pathArg(0).c_str(), &p);
  if (c == 404) sendError(404, "unknown media");
  else if (c == 409) sendError(409, "not builtin");
  else sendProfile(200, p);
}

static void handleMediaLoaded() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  if (!parseBody(doc)) return;
  const char* id = doc["id"] | "";
  if (!mediaSetLoaded(id)) {
    sendError(404, "unknown media");
    return;
  }
  JsonDocument out;
  out["ok"] = true;
  out["loaded"] = mediaLoadedId();
  sendJson(200, out);
}

// ---------------------------------------------------------------- keys

static void handleKeysList() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  doc["ok"] = true;
  keysListJson(doc["keys"].to<JsonArray>());
  sendJson(200, doc);
}

static void handleKeysCreate() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument in;
  if (!parseBody(in)) return;
  JsonDocument out;
  out["ok"] = true;
  const char* error = "";
  const int c = keysCreate(in.as<JsonObjectConst>(), out.as<JsonObject>(), &error);
  if (c) sendError(c, error);
  else sendJson(201, out);
}

static void handleKeysUpdate() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument in;
  if (!parseBody(in)) return;
  JsonDocument out;
  out["ok"] = true;
  const char* error = "";
  const int c = keysUpdate(server.pathArg(0).c_str(), in.as<JsonObjectConst>(), out.as<JsonObject>(), &error);
  if (c) sendError(c, error);
  else sendJson(200, out);
}

static void handleKeysDelete() {
  if (!require(SCOPE_ADMIN)) return;
  const char* error = "";
  const int c = keysDelete(server.pathArg(0).c_str(), &error);
  if (c) sendError(c, error);
  else sendOk();
}

// ---------------------------------------------------------------- password

// {"password": "new"} sets or changes it, {"password": null} removes it.
// With a password set, "current" (the password now) or an admin key is
// needed as well: a browser that is merely signed in does not suffice.
static void handlePassword() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  if (!parseBody(doc)) return;
  bool present = false;
  for (JsonPairConst kv : doc.as<JsonObjectConst>())
    if (!strcmp(kv.key().c_str(), "password")) present = true;
  JsonVariantConst v = doc["password"];
  if (!present || (!v.isNull() && !v.is<const char*>())) {
    sendError(400, "password");
    return;
  }
  if (authHasPassword() && keysCheck(server.header("X-Api-Key"), SCOPE_ADMIN) != 0) {
    const int c = authCheckPassword(doc["current"] | "", clientIp());
    if (c) {
      // 403, not 401: the request itself was signed in, the proof is missing.
      sendError(c == 429 ? 429 : 403, c == 429 ? "too many attempts" : "current password");
      return;
    }
  }
  if (v.isNull()) {
    if (authHasPassword()) {
      // Without the password, only an admin key could still manage the keys.
      if (keysCount() > 0 && keysAdminCount() == 0) {
        sendError(409, "no admin key");
        return;
      }
      authClearPassword();
    }
  } else {
    const char* pw = v.as<const char*>();
    if (!passwordValid(pw)) {
      sendError(400, "password");
      return;
    }
    if (!authSetPassword(pw)) {
      sendError(507, "storage full");
      return;
    }
  }
  JsonDocument out;
  out["ok"] = true;
  out["password"] = authHasPassword();
  sendJson(200, out);
}

// ---------------------------------------------------------------- printer

static void handleScan() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  doc["ok"] = true;
  if (!printerScan(doc["devices"].to<JsonArray>())) {
    sendError(409, "busy");
    return;
  }
  sendJson(200, doc);
}

static void handlePrinter() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  if (!parseBody(doc)) return;
  if (!doc["address"].is<const char*>()) {
    sendError(400, "address");
    return;
  }
  String addr = doc["address"].as<String>();
  addr.trim();
  addr.toUpperCase();
  if (!addr.isEmpty() && !btAddressValid(addr)) {
    sendError(400, "address");
    return;
  }
  String name = addr.isEmpty() ? String("") : String(doc["name"] | "");
  String pin = addr.isEmpty() ? String(DEFAULT_PRINTER_PIN) : String(doc["pin"] | DEFAULT_PRINTER_PIN);
  name.trim();
  pin.trim();
  if (name.length() > 48) name = name.substring(0, 48);
  if (pin.isEmpty()) pin = DEFAULT_PRINTER_PIN;
  if (pin.length() > 16) {
    sendError(400, "pin");
    return;
  }
  if (!printerSetConfig(addr, name, pin)) {
    sendError(409, "busy");
    return;
  }
  logLine("Printer: %s", addr.isEmpty() ? "forgotten" : (addr + " \"" + name + "\"").c_str());
  sendOk();
}

// ---------------------------------------------------------------- settings

static void handleSettings() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  if (!parseBody(doc)) return;
  String host = cfg.hostname;
  if (doc["hostname"].is<const char*>()) {
    host = doc["hostname"].as<String>();
    host.trim();
    host.toLowerCase();
    if (!hostnameValid(host)) {
      sendError(400, "hostname");
      return;
    }
  }
  if (doc["api_key"].is<const char*>()) {
    // v0.1.0's single key: now the admin key "Standard".
    String key = doc["api_key"].as<String>();
    key.trim();
    if (key.length() > 64) {
      sendError(400, "api_key");
      return;
    }
    const int c = keysSetLegacy(key);
    if (c) {
      sendError(c, c == 409 && !key.isEmpty() ? "too many" : "last admin key");
      return;
    }
    logLine("Settings: API key \"Standard\" %s", key.isEmpty() ? "removed" : "set");
  }
  const bool hostChanged = host != cfg.hostname;
  if (hostChanged) configSaveHostname(host);
  // Answered first: the new mDNS name takes a moment, the page is waiting.
  sendOk();
  if (hostChanged) {
    logLine("Settings: hostname %s", host.c_str());
    netHostnameChanged();
  }
}

static void handleWifiScan() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  doc["ok"] = true;
  netScanJson(doc["networks"].to<JsonArray>());
  sendJson(200, doc);
}

static void handleWifi() {
  if (!require(SCOPE_ADMIN)) return;
  JsonDocument doc;
  if (!parseBody(doc)) return;
  const String ssid = doc["ssid"] | "";
  const String pass = doc["pass"] | "";
  if (ssid.isEmpty() || ssid.length() > 32 || pass.length() > 64) {
    sendError(400, "ssid");
    return;
  }
  logLine("Settings: WLAN \"%s\"", ssid.c_str());
  sendOk();
  netSetCredentials(ssid, pass);
}

// ---------------------------------------------------------------- update

static bool   s_updAllowed = false;
static bool   s_updSeen = false;
static int    s_updAuth = 0;
static String s_updError;
static bool   s_updFirst = false;

static void updStart(const String& name) {
  s_updSeen = true;
  s_updError = "";
  s_updAuth = authCode(SCOPE_ADMIN);
  s_updAllowed = s_updAuth == 0;
  if (!s_updAllowed) return;
  logLine("Update: %s", name.c_str());
  s_updFirst = true;
  // Bluetooth first: with it running the heap was down to an 8 kB block on
  // the user's board (29.11.), too little for the update buffer.
  if (!printerStopForUpdate()) {
    s_updError = "Ein Druckauftrag laeuft gerade - gleich noch einmal versuchen";
    return;
  }
  if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
    s_updError = String(Update.errorString()) +
                 " - Druckbruecke neu starten und das Update gleich danach hochladen";
  }
}

static void updData(const uint8_t* buf, size_t len) {
  if (!s_updAllowed || !s_updError.isEmpty()) return;
  if (s_updFirst) {
    s_updFirst = false;
    // An app image starts with 0xE9. The full image for the first flash
    // (Druckbruecke.bin, written at 0x0) starts with the bootloader's
    // padding instead, and Update reported that as "Decryption error".
    if (len == 0 || buf[0] != 0xE9) {
      s_updError = "Das ist nicht die App-Datei. Fuer das Update Druckbruecke_app.bin nehmen "
                   "(Druckbruecke.bin ist nur fuer das erste Flashen per USB).";
      Update.abort();
      logLine("Update: refused, not an app image (first byte 0x%02X)", len ? buf[0] : 0);
      return;
    }
  }
  if (Update.write(const_cast<uint8_t*>(buf), len) != len) s_updError = Update.errorString();
}

static void updEnd(size_t total) {
  if (!s_updAllowed || !s_updError.isEmpty()) return;
  if (Update.end(true)) logLine("Update: %u bytes written", (unsigned)total);
  else s_updError = Update.errorString();
}

static void updAbort() {
  if (s_updAllowed) Update.abort();
  s_updSeen = false;
  // Bluetooth is gone; a restart brings it back.
  if (s_updAllowed) s_restartAt = millis() + 1000;
}

// The page sends the file as the raw body: a multipart form makes the web
// server allocate its form fields first, which failed on a tight heap
// ("Failed to allocate post arguments"). Multipart still works for curl -F.
static void updateBody() {
  if (server.hasRaw()) {
    HTTPRaw& raw = server.raw();
    switch (raw.status) {
      case RAW_START:   updStart("raw body"); break;
      case RAW_WRITE:   updData(raw.buf, raw.currentSize); break;
      case RAW_END:     updEnd(raw.totalSize); break;
      case RAW_ABORTED: updAbort(); break;
    }
    return;
  }
  if (!server.hasUpload()) return;
  HTTPUpload& up = server.upload();
  switch (up.status) {
    case UPLOAD_FILE_START:   updStart(up.filename); break;
    case UPLOAD_FILE_WRITE:   updData(up.buf, up.currentSize); break;
    case UPLOAD_FILE_END:     updEnd(up.totalSize); break;
    case UPLOAD_FILE_ABORTED: updAbort(); break;
  }
}

static void handleUpdate() {
  const bool seen = s_updSeen;
  s_updSeen = false;
  if (!seen) {
    if (require(SCOPE_ADMIN)) sendError(400, "no file");
    return;
  }
  if (!s_updAllowed) {
    sendError(s_updAuth, authError(s_updAuth));
    return;
  }
  if (!s_updError.isEmpty()) {
    logLine("Update: failed, %s", s_updError.c_str());
    sendError(500, s_updError.c_str());
    // Bluetooth was stopped for the update; the restart brings it back.
    if (s_updAuth == 0) s_restartAt = millis() + 1500;
    return;
  }
  sendOk();
  // A moment for the answer to leave before the restart cuts the link.
  s_restartAt = millis() + 1000;
}

// ---------------------------------------------------------------- rest

static void handleNotFound() {
  if (server.method() == HTTP_OPTIONS) {
    // CORS preflight: a page elsewhere asking whether it may POST with
    // X-Api-Key. Chrome also asks before a public page reaches into the LAN
    // (Private Network Access); the extra header says yes to that.
    cors();
    server.sendHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Content-Type, X-Api-Key, Authorization, X-Width, X-Height");
    server.sendHeader("Access-Control-Max-Age", "600");
    if (server.header("Access-Control-Request-Private-Network") == "true") {
      server.sendHeader("Access-Control-Allow-Private-Network", "true");
    }
    server.send(204);
    return;
  }
  // Captive portal: a phone on the setup access point probes some well-known
  // address; sending it here makes it open the setup page by itself.
  if (netPortalActive()) {
    const String host = server.hostHeader();
    const String ap = WiFi.softAPIP().toString();
    if (host != ap && host != netIp() && host != cfg.hostname + ".local") {
      server.sendHeader("Location", "http://" + ap + "/");
      server.send(302, "text/plain", "");
      return;
    }
  }
  if (server.uri().startsWith("/api/")) {
    sendError(404, "not found");
    return;
  }
  server.send(404, "text/plain", "Nicht gefunden");
}

static void handleRoot() {
  // With a password the page asks for it through the browser's own prompt
  // (its password manager can keep it). Without one, the page is open and
  // asks for an admin key itself once keys exist, as before 0.2.8.
  if (authHasPassword()) {
    const int c = authCode(SCOPE_ADMIN);
    if (c) {
      const uint32_t wait = c == 429 ? authRetryAfter() : 0;
      server.sendHeader("WWW-Authenticate", "Basic realm=\"Druckbruecke\", charset=\"UTF-8\"");
      server.sendHeader("Cache-Control", "no-store");
      String body = F("<!doctype html><meta charset=utf-8><title>Druckbr&uuml;cke</title><p>");
      if (wait) body += "Zu viele falsche Passw&ouml;rter. Bitte " + String(wait) + " s warten und die Seite neu laden.";
      else body += F("Anmeldung n&ouml;tig: Benutzer <b>admin</b> und das Passwort der Druckbr&uuml;cke.");
      body += F("<p>Passwort vergessen? Die BOOT-Taste der Druckbr&uuml;cke 10 s gedr&uuml;ckt halten: "
                "Passwort und API-Schl&uuml;ssel werden gel&ouml;scht, alles andere bleibt.");
      server.send(401, "text/html; charset=utf-8", body);
      return;
    }
  }
  beginBody(200, "text/html; charset=utf-8", sizeof(WEB_PAGE_GZ), true);
  sendRaw(WEB_PAGE_GZ, sizeof(WEB_PAGE_GZ));
}

// The API description (and openapi.yaml) lives on GitHub, not in the flash.
#define API_DOC_URL "https://github.com/AreYouThereAndi2/SpoolmanScale/blob/main/docs/druckbruecke-api.md"

static void handleApiPage() {
  cors();
  server.sendHeader("Location", API_DOC_URL);
  server.send(302, "text/plain", API_DOC_URL);
}

void webBegin() {
  static const char* headers[] = { "X-Api-Key", "Authorization", "Access-Control-Request-Private-Network", "X-Width", "X-Height" };
  server.collectHeaders(headers, sizeof(headers) / sizeof(headers[0]));
  server.on("/", HTTP_GET, handleRoot);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204); });
  server.on("/api", HTTP_GET, handleApiPage);
  server.on("/api/", HTTP_GET, handleApiPage);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/print", HTTP_POST, handlePrint, printBody);
  server.on("/api/print/bitmap", HTTP_POST, handleBitmap, bitmapBody);
  server.on("/api/print/document", HTTP_POST, handleDocument, documentBody);
  server.on("/api/preview/document", HTTP_POST, handlePreview, documentBody);
  server.on("/api/test", HTTP_POST, handleTest);
  server.on("/api/media", HTTP_GET, handleMediaList);
  server.on("/api/media", HTTP_POST, handleMediaCreate);
  server.on("/api/media/loaded", HTTP_POST, handleMediaLoaded);
  server.on(UriBraces("/api/media/{}/reset"), HTTP_POST, handleMediaReset);
  server.on(UriBraces("/api/media/{}"), HTTP_GET, handleMediaGet);
  server.on(UriBraces("/api/media/{}"), HTTP_PUT, handleMediaUpdate);
  server.on(UriBraces("/api/media/{}"), HTTP_DELETE, handleMediaDelete);
  server.on("/api/password", HTTP_POST, handlePassword);
  server.on("/api/keys", HTTP_GET, handleKeysList);
  server.on("/api/keys", HTTP_POST, handleKeysCreate);
  server.on(UriBraces("/api/keys/{}"), HTTP_PUT, handleKeysUpdate);
  server.on(UriBraces("/api/keys/{}"), HTTP_DELETE, handleKeysDelete);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/printer", HTTP_POST, handlePrinter);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
  server.on("/api/wifi", HTTP_POST, handleWifi);
  server.on("/update", HTTP_POST, handleUpdate, updateBody);
  server.onNotFound(handleNotFound);
  server.begin();
  logLine("HTTP: port 80");
}

void webLoop() {
  server.handleClient();
  if (s_restartAt && (int32_t)(millis() - s_restartAt) >= 0) {
    logLine("Restarting");
    Serial.flush();
    ESP.restart();
  }
}
