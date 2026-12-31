#include "wire.h"

#include <Arduino.h>
#include <ArduinoJson.h>

#include "bridge.h"
#include "buzzer.h"
#include "dht11.h"
#include "jobs.h"
#include "light.h"
#include "media.h"
#include "printer.h"
#include "web.h"
#include "wire_frame.h"

#define WIRE_RX 16
#define WIRE_TX 17
// A frame and a repeat of it, while a print holds the loop.
#define WIRE_RX_BUFFER   1100
// The scale has gone quiet in the middle of a request.
#define WIRE_BODY_WAIT_MS 6000UL
// How long the scale has for its A to a piece of the answer.
#define WIRE_ACK_WAIT_MS  500UL
#define WIRE_TRIES        5
// No word from the scale for this long: it is off, and so is the light.
#define WIRE_QUIET_MS     10000UL
#define WIRE_BODY_MAX     (256 * 1024)

static HardwareSerial& s_uart = Serial2;
static WireParser s_in;
static uint8_t    s_out[WIRE_PAYLOAD_MAX + WIRE_OVERHEAD];
static uint32_t   s_helloAt = 0, s_heardAt = 0;
static bool       s_heard = false;
static uint32_t   s_lastRequest = 0;
static uint8_t    s_txSeq = 0;

static void sendFrame(uint8_t type, uint8_t seq, const void* data, size_t len) {
  const size_t n = wireEncode(type, seq, data, len, s_out);
  if (n) s_uart.write(s_out, n);
}

// The next whole frame within wait ms. A damaged one is asked for again.
static bool nextFrame(uint32_t wait) {
  const uint32_t t0 = millis();
  for (;;) {
    while (s_uart.available() > 0) {
      const WireFeed f = s_in.feed((uint8_t)s_uart.read(), millis());
      if (f == WIRE_FRAME) {
        s_heardAt = millis();
        return true;
      }
      if (f == WIRE_DAMAGED) sendFrame(WIRE_NAK, 0, nullptr, 0);
    }
    if (millis() - t0 >= wait) return false;
    delay(1);
  }
}

// ---------------------------------------------------------------- answer

static bool sendAcked(uint8_t type, const void* data, size_t len) {
  const uint8_t seq = ++s_txSeq;
  for (int i = 0; i < WIRE_TRIES; i++) {
    sendFrame(type, seq, data, len);
    const uint32_t t0 = millis();
    while (millis() - t0 < WIRE_ACK_WAIT_MS) {
      if (!nextFrame(20)) continue;
      if (s_in.type == WIRE_ACK && s_in.seq == seq) return true;
      if (s_in.type == WIRE_NAK) break;
      // A repeat of the request's last piece: its A was lost.
      if (s_in.type == WIRE_DATA || s_in.type == WIRE_REQUEST) sendFrame(WIRE_ACK, s_in.seq, nullptr, 0);
    }
  }
  return false;
}

class WirePrint : public Print {
 public:
  explicit WirePrint(int code) {
    const uint8_t c[2] = { (uint8_t)code, (uint8_t)(code >> 8) };
    _ok = sendAcked(WIRE_REPLY, c, sizeof(c));
  }
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* d, size_t n) override {
    for (size_t i = 0; i < n; i++) {
      _buf[_n++] = d[i];
      if (_n == sizeof(_buf)) flush();
    }
    return n;
  }
  void flush() override {
    if (_n && _ok) _ok = sendAcked(WIRE_DATA, _buf, _n);
    _n = 0;
  }
  void end() {
    flush();
    if (_ok) _ok = sendAcked(WIRE_END, nullptr, 0);
    if (!_ok) logLine("Cable: the scale did not take the answer");
  }

 private:
  uint8_t _buf[256];
  size_t _n = 0;
  bool _ok = true;
};

static void answer(int code, const JsonDocument& doc) {
  WirePrint out(code);
  serializeJson(doc, out);
  out.end();
}

static void answerError(int code, const char* error) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = error;
  answer(code, doc);
}

// ---------------------------------------------------------------- request

// The body, piece by piece into take(). An A goes back once a piece is dealt
// with, so the scale waits while the printer is slower than the cable.
template <typename F>
static bool readBody(size_t len, F take) {
  size_t got = 0;
  int last = -1;
  while (got < len) {
    if (!nextFrame(WIRE_BODY_WAIT_MS)) {
      logLine("Cable: the scale stopped after %u of %u bytes", (unsigned)got, (unsigned)len);
      return false;
    }
    if (s_in.type == WIRE_REQUEST) {
      uint32_t id;
      memcpy(&id, s_in.payload, sizeof(id));
      if (id != s_lastRequest) return false;   // the scale has started over
      sendFrame(WIRE_ACK, s_in.seq, nullptr, 0);
      continue;
    }
    if (s_in.type != WIRE_DATA) continue;
    const uint8_t seq = s_in.seq;
    if (seq != last) {
      if (s_in.len > len - got) return false;
      take(s_in.payload, s_in.len);
      got += s_in.len;
      last = seq;
    }
    sendFrame(WIRE_ACK, seq, nullptr, 0);
  }
  return true;
}

static void printRaw(size_t len) {
  if (len == 0) return answerError(400, "empty");
  const JobStatus st = jobBegin();
  const bool whole = readBody(len, [&](const uint8_t* d, size_t n) {
    if (st == JOB_OK) jobWrite(d, n);
  });
  JobResult r = { st, 0, 0 };
  if (st == JOB_OK) r = jobEnd(!whole);
  if (!whole) return;
  if (r.status != JOB_OK) return answerError(jobHttpStatus(r.status), jobErrorText(r.status));
  JsonDocument doc;
  doc["ok"] = true;
  doc["bytes"] = r.bytes;
  doc["ms"] = r.ms;
  answer(200, doc);
}

static int headerInt(const char* head, const char* name) {
  const char* p = strstr(head, name);
  return p ? atoi(p + strlen(name)) : 0;
}

static void printBitmap(const String& media, const String& head, size_t len) {
  MediaProfile m;
  const int mc = jobMedia(media, &m);
  const int w = headerInt(head.c_str(), "X-Width: "), h = headerInt(head.c_str(), "X-Height: ");
  const bool good = mc == 0 && len > 0 && w > 0 && h > 0;
  if (good) bitmapStart(m, 1, w, h, (int)len);
  const bool whole = readBody(len, [&](const uint8_t* d, size_t n) {
    if (good) bitmapData(d, n);
  });
  if (!whole) {
    if (good) bitmapAbort();
    return;
  }
  if (good) bitmapEnd();
  JsonDocument doc;
  if (good) {
    jobReplyJson(bitmapReply(), m, doc.to<JsonObject>());
    return answer(bitmapReply().code, doc);
  }
  if (mc == 0) return answerError(400, "bad size");
  doc["ok"] = false;
  doc["error"] = mc == 404 ? "unknown media" : "media mismatch";
  doc["loaded"] = mediaLoadedId();
  doc["requested"] = media;
  answer(mc, doc);
}

static void setLoaded(size_t len) {
  char body[96];
  if (len >= sizeof(body)) return answerError(400, "bad json");
  size_t n = 0;
  if (!readBody(len, [&](const uint8_t* d, size_t k) { memcpy(body + n, d, k); n += k; })) return;
  JsonDocument in, out;
  if (deserializeJson(in, body, n)) return answerError(400, "bad json");
  if (!mediaSetLoaded(in["id"] | "")) return answerError(404, "unknown media");
  out["ok"] = true;
  out["loaded"] = mediaLoadedId();
  answer(200, out);
}

// "POST /api/print/bitmap?media=typonos-50x30\n11520\nX-Width: 384\r\n..."
static void handleRequest() {
  if (s_in.len < 5) return;
  uint32_t id;
  memcpy(&id, s_in.payload, sizeof(id));
  sendFrame(WIRE_ACK, s_in.seq, nullptr, 0);
  if (id == s_lastRequest) return;   // done already, only its A was lost
  s_lastRequest = id;
  const String text((const char*)s_in.payload + 4);
  const int nl = text.indexOf('\n');
  const int nl2 = text.indexOf('\n', nl + 1);
  if (nl < 0 || nl2 < 0) return answerError(400, "empty");
  const String what = text.substring(0, nl);
  const long len = text.substring(nl + 1, nl2).toInt();
  if (len < 0 || len > WIRE_BODY_MAX) return answerError(413, "too large");
  logLine("Cable: %s, %ld bytes", what.c_str(), len);
  static const char BITMAP[] = "POST /api/print/bitmap?media=";
  if (what == "GET /api/status") {
    JsonDocument doc;
    webStatusJson(doc);
    answer(200, doc);
  } else if (what == "GET /api/media") {
    WirePrint out(200);
    webMediaList(out);
    out.end();
  } else if (what == "POST /api/media/loaded") {
    setLoaded((size_t)len);
  } else if (what == "POST /api/print") {
    printRaw((size_t)len);
  } else if (what.startsWith(BITMAP)) {
    printBitmap(what.substring(sizeof(BITMAP) - 1), text.substring(nl2 + 1), (size_t)len);
  } else {
    answerError(404, "not found");
  }
}

// ---------------------------------------------------------------- loop

static void sendHello() {
  WireHello h = {};
  h.protocol = WIRE_PROTOCOL;
  Dht11Reading r;
  if (dht11Latest(&r)) {
    h.climate = true;
    h.temp_deci = r.temp_deci;
    h.rh_deci = r.rh_deci;
  }
  snprintf(h.version, sizeof(h.version), "%s", BRIDGE_VERSION);
  uint8_t p[WIRE_HELLO_MIN + sizeof(h.version)];
  sendFrame(WIRE_HELLO, 0, p, wireHelloPack(h, p));
}

void wireBegin() {
  s_uart.setRxBufferSize(WIRE_RX_BUFFER);
  s_uart.begin(WIRE_BAUD, SERIAL_8N1, WIRE_RX, WIRE_TX);
}

void wireLoop() {
  while (s_uart.available() > 0) {
    if (s_in.feed((uint8_t)s_uart.read(), millis()) != WIRE_FRAME) continue;
    s_heardAt = millis();
    if (!s_heard) {
      s_heard = true;
      logLine("Cable: the scale is there");
    }
    if (s_in.type == WIRE_LIGHT && s_in.len >= 2)
      lightSet(s_in.payload[0], s_in.payload[1], s_in.len >= 3 ? s_in.payload[2] : 0);
    else if (s_in.type == WIRE_SOUND && s_in.len >= 2) buzzerPlay(s_in.payload[0], s_in.payload[1]);
    else if (s_in.type == WIRE_REQUEST) handleRequest();
  }
  if (s_heard && millis() - s_heardAt > WIRE_QUIET_MS) {
    s_heard = false;
    lightSet(LIGHT_OFF, 0);
    logLine("Cable: nothing from the scale any more");
  }
  if (millis() - s_helloAt >= WIRE_HELLO_MS) {
    s_helloAt = millis();
    sendHello();
  }
}
