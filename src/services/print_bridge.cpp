#include "services/print_bridge.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <string.h>

#include "hardware/sd_logger.h"
#include "services/bridge_wire.h"
#include "services/mdns_service.h"
#include "services/tspl_printer.h"

// The bridge answers a print when the bytes are out at the printer, within
// its own 30 s; a little more here so its answer, not ours, decides.
#define PB_PRINT_WAIT_MS    35000
// A status is one small JSON answer from the LAN.
#define PB_STATUS_WAIT_MS    4000
#define PB_CONNECT_MS        5000
// lwIP takes about one segment at a time on this board; smaller pieces keep
// the progress moving, larger ones gain nothing.
#define PB_CHUNK            1436
// A send that makes no headway this long is a dead link, not a slow one.
#define PB_STALL_MS         8000
// How long a .local name is asked for over mDNS when lwIP did not find it.
#define PB_MDNS_QUERY_MS    2500
// Enough for the status JSON and any error answer; the rest is dropped.
#define PB_ANSWER_MAX        768
// The roll list: about 350 bytes a roll, twenty rolls, and room to spare.
// In PSRAM, for as long as one answer is read.
#define PB_MEDIA_ANSWER_MAX  12288
// The task that asks for the rolls while a screen goes on: one plain
// request and a small document.
#define PB_ASYNC_STACK        8192
#define PB_ASYNC_PRIORITY        1
#define PB_ASYNC_CORE            0

static volatile BleSessionPhase s_phase = BLE_PHASE_IDLE;
static volatile size_t s_sent = 0, s_total = 0;

BleSessionPhase printBridgePhase() { return s_phase; }
void printBridgeBytes(size_t* sent, size_t* total) {
  if (sent) *sent = s_sent;
  if (total) *total = s_total;
}

// "printbridge.local", "192.168.0.50:8080", also "http://host/" as someone
// may paste it: the host and the port, nothing else.
static bool splitHost(const char* in, char* host, size_t n, uint16_t* port) {
  *port = 80;
  host[0] = '\0';
  if (!in) return false;
  while (*in == ' ') in++;
  if (strncmp(in, "http://", 7) == 0) in += 7;
  size_t k = 0;
  for (; *in && *in != '/' && *in != ':' && *in != ' ' && k + 1 < n; in++) host[k++] = *in;
  host[k] = '\0';
  if (*in == ':') {
    const long p = strtol(in + 1, nullptr, 10);
    if (p <= 0 || p > 65535) return false;
    *port = (uint16_t)p;
  }
  return k > 0;
}

// lwIP asks for a ".local" name over mDNS itself in this core
// (CONFIG_LWIP_DNS_SUPPORT_MDNS_QUERIES), the same lookup the backend's
// client uses. Where that comes back empty, and the scale's own responder is
// up, the responder is asked directly: it retries and listens longer, which
// a bridge that just joined the network sometimes needs.
static bool resolve(const char* host, IPAddress* ip) {
  if (ip->fromString(host)) return true;
  if (Network.hostByName(host, *ip) == 1 && *ip != IPAddress((uint32_t)0)) return true;
  const size_t n = strlen(host);
  if (n > 6 && strcasecmp(host + n - 6, ".local") == 0 && mdnsRunning()) {
    const String label = String(host).substring(0, n - 6);
    *ip = MDNS.queryHost(label, PB_MDNS_QUERY_MS);
    if (*ip != IPAddress((uint32_t)0)) {
      logSDf("Bridge: %s found over mDNS at %s", host, ip->toString().c_str());
      return true;
    }
  }
  logSDf("Bridge: %s does not resolve", host);
  return false;
}

// A body sent in chunks, "1a\r\n<26 bytes>\r\n...0\r\n\r\n", joined in
// place. The bridge's web server sends a length; this is for one behind a
// proxy that does not.
static void dechunk(char* buf) {
  char* in = buf;
  char* out = buf;
  for (;;) {
    char* end = nullptr;
    const unsigned long n = strtoul(in, &end, 16);
    if (end == in) break;
    char* data = strstr(end, "\r\n");
    if (!data || n == 0) break;
    data += 2;
    const size_t have = strlen(data);
    const size_t take = n < have ? n : have;
    memmove(out, data, take);
    out += take;
    in = data + take;
    if (take < n) break;
    if (in[0] == '\r' && in[1] == '\n') in += 2;
  }
  *out = '\0';
}

// A request outcome below the HTTP layer.
#define PB_ERR_RESOLVE  -1
#define PB_ERR_CONNECT  -2
#define PB_ERR_SEND     -3
#define PB_ERR_TIMEOUT  -4
static_assert(BRIDGE_WIRE_NOT_SENT == PB_ERR_CONNECT && BRIDGE_WIRE_BROKE_OFF == PB_ERR_SEND &&
              BRIDGE_WIRE_NO_ANSWER == PB_ERR_TIMEOUT, "the cable reports failures the same way");

// One request, Connection: close. Returns the HTTP status code or a PB_ERR_.
// The answer's body, up to out_n - 1 bytes, lands in out. progress is called
// between pieces and while waiting, so a card keeps turning. Only a request
// with progress reports its phase: a status check on the web worker must not
// move the print card of a print running at the same time.
// content_type goes with a body (octet-stream when null); extra is further
// header lines, each ending in \r\n, or null.
static int request(const char* host_in, const char* api_key, const char* method,
                   const char* path, const uint8_t* body, size_t len, uint32_t wait_ms,
                   char* out, size_t out_n, BleProgressFn progress,
                   const char* content_type = nullptr, const char* extra = nullptr) {
  if (out && out_n) out[0] = '\0';
  char host[72];   // LP_BRIDGE_HOST_LEN and then some
  uint16_t port = 80;
  if (!splitHost(host_in, host, sizeof(host), &port)) return PB_ERR_RESOLVE;
  const bool track = progress != nullptr;
  if (track) s_phase = BLE_PHASE_CONNECT;
  // The cable first. When it stays silent, nothing has been sent, and the
  // bridge is asked over the WLAN after all - unless the cable is all there is.
  if (bridgeWireUp()) {
    if (track) { s_total = len; s_sent = 0; if (len) s_phase = BLE_PHASE_SEND; }
    const int code = bridgeWireRequest(method, path, extra, body, len, wait_ms, out, out_n,
                                       track ? &s_sent : nullptr, progress);
    if (code != BRIDGE_WIRE_NOT_SENT) return code;
  }
  if (strcmp(host, BRIDGE_WIRE_HOST) == 0) return PB_ERR_CONNECT;
  if (track) s_phase = BLE_PHASE_CONNECT;
  if (progress) progress();
  IPAddress ip;
  if (!resolve(host, &ip)) return PB_ERR_RESOLVE;
  if (progress) progress();

  WiFiClient client;
  if (!client.connect(ip, port, PB_CONNECT_MS)) {
    logSDf("Bridge: no connection to %s (%s:%u)", host, ip.toString().c_str(), (unsigned)port);
    return PB_ERR_CONNECT;
  }
  client.setNoDelay(true);

  char head[384];
  int n = snprintf(head, sizeof(head),
                   "%s %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n"
                   "User-Agent: SpoolmanScale\r\n",
                   method, path, host);
  if (body) n += snprintf(head + n, sizeof(head) - n,
                          "Content-Type: %s\r\nContent-Length: %u\r\n",
                          content_type ? content_type : "application/octet-stream",
                          (unsigned)len);
  if (extra) n += snprintf(head + n, sizeof(head) - n, "%s", extra);
  if (api_key && api_key[0]) n += snprintf(head + n, sizeof(head) - n, "X-Api-Key: %s\r\n", api_key);
  n += snprintf(head + n, sizeof(head) - n, "\r\n");
  if (n <= 0 || n >= (int)sizeof(head) || client.write((const uint8_t*)head, n) != (size_t)n) {
    client.stop();
    return PB_ERR_SEND;
  }

  // The body straight out of its buffer, PSRAM included: the socket copies.
  size_t sent = 0;
  if (track) { s_total = len; s_sent = 0; }
  if (body && len) {
    if (track) s_phase = BLE_PHASE_SEND;
    unsigned long moved = millis();
    while (sent < len) {
      const size_t piece = len - sent < PB_CHUNK ? len - sent : PB_CHUNK;
      const size_t w = client.write(body + sent, piece);
      if (w > 0) { sent += w; moved = millis(); if (track) s_sent = sent; }
      else if (!client.connected() || millis() - moved > PB_STALL_MS) {
        logSDf("Bridge: send broke off at %u of %u bytes", (unsigned)sent, (unsigned)len);
        client.stop();
        return PB_ERR_SEND;
      } else delay(5);
      if (progress) progress();
    }
  }

  // The answer: status line, headers, body; the bridge closes after it.
  if (track) s_phase = BLE_PHASE_AWAIT;
  const unsigned long t0 = millis();
  char line[128];
  size_t ll = 0;
  int code = 0;
  bool in_body = false;
  bool chunked = false;
  size_t got = 0;
  while (millis() - t0 < wait_ms) {
    if (progress) progress();
    const int avail = client.available();
    if (avail <= 0) {
      if (!client.connected()) break;
      delay(10);
      continue;
    }
    const int c = client.read();
    if (c < 0) continue;
    if (in_body) {
      if (out && got + 1 < out_n) out[got++] = (char)c;
      continue;
    }
    if (c == '\n') {
      line[ll] = '\0';
      if (ll && line[ll - 1] == '\r') line[--ll] = '\0';
      if (code == 0) {
        // "HTTP/1.1 200 OK"
        const char* sp = strchr(line, ' ');
        code = sp ? atoi(sp + 1) : -1;
      } else if (ll == 0) {
        in_body = true;
      } else if (strncasecmp(line, "Transfer-Encoding:", 18) == 0 && strcasestr(line, "chunked")) {
        chunked = true;
      }
      ll = 0;
    } else if (ll + 1 < sizeof(line)) {
      line[ll++] = (char)c;
    }
  }
  client.stop();
  if (out && out_n) out[got < out_n ? got : out_n - 1] = '\0';
  if (chunked && out && out_n) dechunk(out);
  if (code <= 0) {
    logSDf("Bridge: %s %s sent, no answer in %u ms", method, path, (unsigned)(millis() - t0));
    return PB_ERR_TIMEOUT;
  }
  return code;
}

// The bridge's answer to a print, in one place for both kinds of job. A 409
// is "busy" from either version, "media mismatch" only from v0.2.0 on; a
// 400 "too large" only for a picture.
static PrintBridgeResult resultFor(int code, const char* answer) {
  switch (code) {
    case 200:            return PB_OK;
    case 401:            return PB_AUTH;
    case 403:            return PB_SCOPE;
    case 409:            return strstr(answer, "media mismatch") ? PB_MEDIA_MISMATCH : PB_BUSY;
    case 412:            return PB_NO_PRINTER;
    case 502:            return PB_PRINTER_FAILED;
    case 400:            return strstr(answer, "too large") ? PB_TOO_LARGE : PB_REFUSED;
    case 413:            return PB_TOO_LARGE;
    case PB_ERR_RESOLVE:
    case PB_ERR_CONNECT: return PB_UNREACHABLE;
    case PB_ERR_SEND:    return PB_SEND_FAILED;
    case PB_ERR_TIMEOUT: return PB_NO_ANSWER;
    default:             return PB_REFUSED;
  }
}

PrintBridgeResult printBridgePrint(const char* host, const char* api_key,
                                   const LabelRaster& image, uint16_t media_w_mm,
                                   uint16_t media_l_mm, BleProgressFn progress) {
  if (!host || !host[0]) return PB_NO_HOST;
  TsplJob job{};
  if (!tsplBuildJob(image, media_w_mm, media_l_mm, &job)) return PB_NO_MEMORY;
  const unsigned long t0 = millis();
  char answer[PB_ANSWER_MAX];
  const int code = request(host, api_key, "POST", "/api/print", job.data, job.len,
                           PB_PRINT_WAIT_MS, answer, sizeof(answer), progress);
  const size_t len = job.len;
  tsplFreeJob(&job);
  s_phase = BLE_PHASE_IDLE;
  logSDf("Bridge: print %u bytes to %s -> %d in %lu ms %s", (unsigned)len, host, code,
         millis() - t0, answer);
  return resultFor(code, answer);
}

void printBridgeStatus(const char* host, const char* api_key, PrintBridgeStatus* out) {
  if (!out) return;
  memset(out, 0, sizeof(*out));
  out->battery = -1;
  if (!host || !host[0]) return;
  char answer[PB_ANSWER_MAX];
  out->http = request(host, api_key, "GET", "/api/status", nullptr, 0, PB_STATUS_WAIT_MS,
                      answer, sizeof(answer), nullptr);
  if (out->http != 200) {
    logSDf("Bridge: status from %s -> %d", host, out->http);
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, answer)) {
    logSDf("Bridge: status from %s is not JSON", host);
    return;
  }
  out->reachable = doc["ok"] | false;
  out->busy = doc["busy"] | false;
  snprintf(out->version, sizeof(out->version), "%s", (const char*)(doc["version"] | ""));
  JsonVariantConst p = doc["printer"];
  snprintf(out->printer_name, sizeof(out->printer_name), "%s", (const char*)(p["name"] | ""));
  snprintf(out->printer_address, sizeof(out->printer_address), "%s",
           (const char*)(p["address"] | ""));
  out->printer_set = out->printer_address[0] != '\0';
  out->printer_connected = p["connected"] | false;
  out->battery = p["battery"].is<int>() ? p["battery"].as<int>() : -1;
  out->api = !doc["api"].isNull();
}

// ---- the rolls ------------------------------------------------------------

struct MediaCache {
  char host[72];
  PrintBridgeMediaState state;
  unsigned long fetched_ms;
  char loaded[PB_MEDIA_ID_LEN];
  int  count;
  PrintBridgeMedia media[PB_MEDIA_MAX];
};
// The loop prints, the web worker checks and the screen's task refreshes:
// every read and write of the cache holds the lock.
static MediaCache s_media{};
static SemaphoreHandle_t s_media_lock = nullptr;
static portMUX_TYPE s_media_init = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t s_media_gen = 0;
static char s_mismatch[PB_MEDIA_ID_LEN] = "";

static void lockMedia() {
  if (!s_media_lock) {
    // Two tasks may arrive at once; only one creates it.
    SemaphoreHandle_t m = xSemaphoreCreateMutex();
    taskENTER_CRITICAL(&s_media_init);
    if (!s_media_lock) { s_media_lock = m; m = nullptr; }
    taskEXIT_CRITICAL(&s_media_init);
    if (m) vSemaphoreDelete(m);
  }
  xSemaphoreTake(s_media_lock, portMAX_DELAY);
}
static void unlockMedia() { xSemaphoreGive(s_media_lock); }

// The host as the cache keys it: as typed, so "printbridge.local" and its IP
// are two bridges, which is the safe mistake.
static bool sameHost(const char* host) {
  return host && host[0] && strcmp(s_media.host, host) == 0;
}

static const PrintBridgeMedia* findMedia(const char* id) {
  for (int i = 0; i < s_media.count; i++)
    if (strcmp(s_media.media[i].id, id) == 0) return &s_media.media[i];
  return nullptr;
}

struct PsramAllocator : ArduinoJson::Allocator {
  void* allocate(size_t n) override {
    void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
    return p ? p : malloc(n);
  }
  void deallocate(void* p) override { heap_caps_free(p); }
  void* reallocate(void* p, size_t n) override {
    void* q = heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM);
    return q ? q : realloc(p, n);
  }
};

// One profile of the answer into the scale's terms; false for one without
// an id or a size.
static bool readProfile(JsonObjectConst p, PrintBridgeMedia* m) {
  *m = PrintBridgeMedia{};
  const char* id = p["id"] | "";
  if (!id[0]) return false;
  snprintf(m->id, sizeof(m->id), "%s", id);
  snprintf(m->name, sizeof(m->name), "%s", (const char*)(p["name"] | id));
  m->roll.continuous = strcmp(p["kind"] | "label", "continuous") == 0;
  m->roll.width_mm = (uint16_t)(p["width_mm"] | 0);
  m->roll.length_mm = p["length_mm"].is<int>() ? (uint16_t)p["length_mm"].as<int>() : 0;
  m->roll.rotation = (uint16_t)(p["rotation"] | 0);
  m->roll.layout_w = p["layout_w_dots"].is<int>() ? (uint16_t)p["layout_w_dots"].as<int>() : 0;
  m->roll.layout_h = p["layout_h_dots"].is<int>() ? (uint16_t)p["layout_h_dots"].as<int>() : 0;
  return m->roll.width_mm || m->roll.layout_w;
}

static int fetchMedia(const char* host, const char* api_key, BleProgressFn progress) {
  if (!host || !host[0]) return PB_ERR_RESOLVE;
  char* answer = (char*)heap_caps_malloc(PB_MEDIA_ANSWER_MAX, MALLOC_CAP_SPIRAM);
  if (!answer) return PB_ERR_SEND;
  const int code = request(host, api_key, "GET", "/api/media", nullptr, 0, PB_STATUS_WAIT_MS,
                           answer, PB_MEDIA_ANSWER_MAX, progress);
  if (progress) s_phase = BLE_PHASE_IDLE;
  // Parsed outside the lock, swapped in under it.
  MediaCache* next = (MediaCache*)heap_caps_calloc(1, sizeof(MediaCache), MALLOC_CAP_SPIRAM);
  if (!next) { heap_caps_free(answer); return PB_ERR_SEND; }
  snprintf(next->host, sizeof(next->host), "%s", host);
  next->fetched_ms = millis();
  if (code == 404) {
    // A v0.1.0 bridge: it knows no rolls.
    next->state = PBM_LEGACY;
  } else if (code == 200) {
    JsonDocument filter;
    filter["loaded"] = true;
    JsonObject f = filter["media"].add<JsonObject>();
    for (const char* k : { "id", "name", "kind", "width_mm", "length_mm", "rotation",
                           "layout_w_dots", "layout_h_dots" })
      f[k] = true;
    PsramAllocator alloc;
    JsonDocument doc(&alloc);
    if (deserializeJson(doc, answer, DeserializationOption::Filter(filter))) {
      logSDf("Bridge: the roll list from %s is not JSON", host);
    } else {
      snprintf(next->loaded, sizeof(next->loaded), "%s", (const char*)(doc["loaded"] | ""));
      for (JsonObjectConst p : doc["media"].as<JsonArrayConst>()) {
        if (next->count >= PB_MEDIA_MAX) break;
        if (readProfile(p, &next->media[next->count])) next->count++;
      }
      next->state = next->count ? PBM_READY : PBM_UNKNOWN;
    }
  }
  heap_caps_free(answer);
  lockMedia();
  // An answer that says nothing keeps what the cache knew of this host:
  // a bridge that did not answer once has not changed its roll.
  if (next->state != PBM_UNKNOWN || !sameHost(host)) {
    s_media = *next;
    s_media_gen = s_media_gen + 1;
  }
  const MediaCache& m = s_media;
  const PrintBridgeMedia* cur = findMedia(m.loaded);
  logSDf("Bridge: rolls from %s -> %d, %s, %d rolls, loaded %s (%ux%u)", host, code,
         m.state == PBM_READY ? "ready" : m.state == PBM_LEGACY ? "v0.1 (none)" : "unknown",
         m.count, m.loaded[0] ? m.loaded : "-", cur ? (unsigned)cur->roll.layout_w : 0,
         cur ? (unsigned)cur->roll.layout_h : 0);
  unlockMedia();
  heap_caps_free(next);
  return code;
}

int printBridgeFetchMedia(const char* host, const char* api_key, BleProgressFn progress) {
  return fetchMedia(host, api_key, progress);
}

PrintBridgeMediaState printBridgeMediaState(const char* host, bool* fresh) {
  lockMedia();
  const bool mine = sameHost(host);
  const PrintBridgeMediaState st = mine ? s_media.state : PBM_UNKNOWN;
  if (fresh) *fresh = mine && st != PBM_UNKNOWN && millis() - s_media.fetched_ms < PB_MEDIA_MAX_AGE_MS;
  unlockMedia();
  return st;
}

bool printBridgeLoadedMedia(const char* host, PrintBridgeMedia* out) {
  lockMedia();
  const PrintBridgeMedia* m = sameHost(host) && s_media.state == PBM_READY
                                ? findMedia(s_media.loaded) : nullptr;
  if (m && out) *out = *m;
  unlockMedia();
  return m != nullptr;
}

static void jsonQuoted(String& out, const char* s) {
  out += '"';
  for (; s && *s; s++) {
    if (*s == '"' || *s == '\\') { out += '\\'; out += *s; }
    else if ((unsigned char)*s < 0x20) out += ' ';
    else out += *s;
  }
  out += '"';
}

void printBridgeMediaJson(const char* host, String& out) {
  lockMedia();
  const bool mine = sameHost(host);
  const PrintBridgeMediaState st = mine ? s_media.state : PBM_UNKNOWN;
  out += F("{\"state\":\"");
  out += st == PBM_READY ? F("ready") : st == PBM_LEGACY ? F("legacy") : F("unknown");
  out += F("\",\"loaded\":");
  jsonQuoted(out, st == PBM_READY ? s_media.loaded : "");
  out += F(",\"list\":[");
  for (int i = 0; st == PBM_READY && i < s_media.count; i++) {
    const PrintBridgeMedia& m = s_media.media[i];
    uint16_t w = 0, h = 0;
    const bool ok = labelLayoutForRoll(m.roll, &w, &h);
    if (i) out += ',';
    out += F("{\"id\":");
    jsonQuoted(out, m.id);
    out += F(",\"name\":");
    jsonQuoted(out, m.name);
    out += F(",\"cont\":");
    out += m.roll.continuous ? F("true") : F("false");
    out += F(",\"wmm\":");
    out += String((unsigned)m.roll.width_mm);
    out += F(",\"lmm\":");
    out += String((unsigned)m.roll.length_mm);
    out += F(",\"rot\":");
    out += String((unsigned)m.roll.rotation);
    // The size the scale lays the label out at, which is what the preview
    // and the size line show.
    out += F(",\"w\":");
    out += String(ok ? (unsigned)w : 0u);
    out += F(",\"h\":");
    out += String(ok ? (unsigned)h : 0u);
    out += '}';
  }
  out += F("]}");
  unlockMedia();
}

uint32_t printBridgeMediaGeneration() { return s_media_gen; }

static volatile bool s_async_busy = false;
static char s_async_host[72];
static char s_async_key[64];

static void asyncFetch() { fetchMedia(s_async_host, s_async_key, nullptr); }

static void asyncTask(void*) {
  asyncFetch();
  s_async_busy = false;
  vTaskDelete(NULL);
}

void printBridgeMediaRefreshAsync(const char* host, const char* api_key) {
  if (!host || !host[0] || s_async_busy) return;
  s_async_busy = true;
  snprintf(s_async_host, sizeof(s_async_host), "%s", host);
  snprintf(s_async_key, sizeof(s_async_key), "%s", api_key ? api_key : "");
  if (xTaskCreatePinnedToCore(asyncTask, "bridgemedia", PB_ASYNC_STACK, nullptr,
                              PB_ASYNC_PRIORITY, nullptr, PB_ASYNC_CORE) != pdPASS) {
    s_async_busy = false;
    logSD("Bridge: no task for the roll list");
  }
}

int printBridgeSetLoaded(const char* host, const char* api_key, const char* id) {
  if (!host || !host[0] || !id || !id[0]) return PB_ERR_RESOLVE;
  char body[64];
  const int n = snprintf(body, sizeof(body), "{\"id\":\"%s\"}", id);
  if (n <= 0 || n >= (int)sizeof(body)) return PB_ERR_SEND;
  char answer[PB_ANSWER_MAX];
  const int code = request(host, api_key, "POST", "/api/media/loaded", (const uint8_t*)body,
                           (size_t)n, PB_STATUS_WAIT_MS, answer, sizeof(answer), nullptr,
                           "application/json");
  logSDf("Bridge: load roll %s on %s -> %d %s", id, host, code, answer);
  // Asked again whatever the answer: the list says what is loaded now.
  if (code > 0) fetchMedia(host, api_key, nullptr);
  return code;
}

void printBridgeMismatchName(char* out, size_t n) {
  if (!out || !n) return;
  lockMedia();
  const PrintBridgeMedia* m = findMedia(s_media.loaded[0] ? s_media.loaded : s_mismatch);
  snprintf(out, n, "%s", m ? m->name : s_mismatch[0] ? s_mismatch : "?");
  unlockMedia();
}

// A media id goes into the query unescaped: the bridge's slugs are
// [a-z0-9-], anything else is refused here rather than sent.
static bool slugOk(const char* id) {
  if (!id || !id[0] || strlen(id) >= PB_MEDIA_ID_LEN) return false;
  for (const char* p = id; *p; p++)
    if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '-')) return false;
  return true;
}

PrintBridgeResult printBridgePrintBitmap(const char* host, const char* api_key,
                                         const char* media_id, const LabelRaster& image,
                                         BleProgressFn progress) {
  if (!host || !host[0]) return PB_NO_HOST;
  if (!labelRasterValid(image) || !slugOk(media_id)) return PB_NO_MEMORY;
  // The label's own dots, without the rest of the print row: the bridge
  // centres and turns them for the roll.
  const uint16_t w = image.content_width ? image.content_width : image.width;
  const uint16_t row = (w + 7) / 8;
  const size_t len = size_t(row) * image.height;
  uint8_t* bits = (uint8_t*)heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
  if (!bits) bits = (uint8_t*)malloc(len);
  if (!bits) return PB_NO_MEMORY;
  for (uint16_t y = 0; y < image.height; y++)
    memcpy(bits + size_t(y) * row, image.pixels + size_t(y) * image.row_bytes, row);
  // The dots past the width in the last byte of a row are white already:
  // the renderer sets none beyond the label.
  char path[96];
  snprintf(path, sizeof(path), "/api/print/bitmap?media=%s", media_id);
  char extra[64];
  snprintf(extra, sizeof(extra), "X-Width: %u\r\nX-Height: %u\r\n", (unsigned)w,
           (unsigned)image.height);
  const unsigned long t0 = millis();
  char answer[PB_ANSWER_MAX];
  const int code = request(host, api_key, "POST", path, bits, len, PB_PRINT_WAIT_MS, answer,
                           sizeof(answer), progress, nullptr, extra);
  free(bits);   // heap_caps_malloc memory goes back through free() too
  s_phase = BLE_PHASE_IDLE;
  logSDf("Bridge: picture %ux%u (%u bytes) for %s to %s -> %d in %lu ms %s", (unsigned)w,
         (unsigned)image.height, (unsigned)len, media_id, host, code, millis() - t0, answer);
  const PrintBridgeResult r = resultFor(code, answer);
  if (r == PB_MEDIA_MISMATCH) {
    // Another roll went in since the list was read: the answer names it, the
    // list asked again names it properly, and the next print lays out for it.
    s_mismatch[0] = '\0';
    JsonDocument doc;
    if (!deserializeJson(doc, answer))
      snprintf(s_mismatch, sizeof(s_mismatch), "%s", (const char*)(doc["loaded"] | ""));
    fetchMedia(host, api_key, progress);
  }
  return r;
}
