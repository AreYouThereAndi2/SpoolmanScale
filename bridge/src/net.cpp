#include "net.h"

#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>

#include "bridge.h"

// Credentials that have not connected for this long bring the setup access
// point up next to the station.
#define PORTAL_AFTER_MS      30000
// While the access point has nobody on it, the station tries again this
// often. Not while someone is on it: a connect attempt hops channels and the
// setup page would stall for the phone using it.
#define PORTAL_RETRY_MS      60000
// Once the station is up, the access point stays this long, so the setup
// page can still show the new address to the phone that sent the password.
#define PORTAL_LINGER_MS     120000
#define SCAN_MAX             20

static DNSServer s_dns;
static bool      s_portal          = false;
static uint32_t  s_portalSince     = 0;
static uint32_t  s_lastTry         = 0;
static uint32_t  s_downSince       = 0;
static uint32_t  s_upSince         = 0;
static bool      s_wasUp           = false;
static bool      s_mdnsUp          = false;
static bool      s_pendingBegin    = false;
static uint32_t  s_pendingAt       = 0;

// ---------------------------------------------------------------- helpers

String netApName() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char name[24];
  snprintf(name, sizeof(name), "Druckbruecke-%02X%02X", mac[4], mac[5]);
  return String(name);
}

bool netConnected() {
  return WiFi.status() == WL_CONNECTED;
}

String netIp() {
  return netConnected() ? WiFi.localIP().toString() : String("");
}

String netSsid() {
  return netConnected() ? WiFi.SSID() : String("");
}

int netRssi() {
  return netConnected() ? WiFi.RSSI() : 0;
}

bool netPortalActive() {
  return s_portal;
}

static void startMdns() {
  if (s_mdnsUp) MDNS.end();
  s_mdnsUp = MDNS.begin(cfg.hostname.c_str());
  if (!s_mdnsUp) {
    logLine("mDNS: start failed");
    return;
  }
  MDNS.addService("http", "tcp", 80);
  logLine("mDNS: %s.local", cfg.hostname.c_str());
}

void netHostnameChanged() {
  WiFi.setHostname(cfg.hostname.c_str());
  if (netConnected()) startMdns();
}

static void startPortal() {
  if (s_portal) return;
  const String name = netApName();
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(name.c_str());
  s_dns.setErrorReplyCode(DNSReplyCode::NoError);
  s_dns.start(53, "*", WiFi.softAPIP());
  s_portal = true;
  s_portalSince = millis();
  logLine("WiFi: setup access point \"%s\" at %s", name.c_str(), WiFi.softAPIP().toString().c_str());
}

static void stopPortal() {
  if (!s_portal) return;
  s_dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  s_portal = false;
  logLine("WiFi: setup access point closed");
}

static void beginStation() {
  if (cfg.ssid.isEmpty()) return;
  logLine("WiFi: connecting to \"%s\"", cfg.ssid.c_str());
  WiFi.setHostname(cfg.hostname.c_str());
  WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
  s_lastTry = millis();
}

// ---------------------------------------------------------------- scan

void netScanJson(JsonArray out) {
  int n = WiFi.scanNetworks(false, false);
  if (n < 0) {
    // A station stuck in a failed connect refuses to scan; stopping the
    // attempt frees the radio. The reconnect logic starts it again.
    WiFi.disconnect(false, false);
    delay(100);
    n = WiFi.scanNetworks(false, false);
  }
  if (n < 0) {
    logLine("WiFi: scan failed (%d)", n);
    return;
  }
  // Strongest first, each SSID once, hidden ones left out.
  int order[64];
  int count = 0;
  for (int i = 0; i < n && count < 64; i++) {
    const String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    bool dup = false;
    for (int k = 0; k < count; k++) {
      if (WiFi.SSID(order[k]) == ssid) {
        if (WiFi.RSSI(i) > WiFi.RSSI(order[k])) order[k] = i;
        dup = true;
        break;
      }
    }
    if (!dup) order[count++] = i;
  }
  for (int a = 1; a < count; a++) {
    const int v = order[a];
    int b = a - 1;
    while (b >= 0 && WiFi.RSSI(order[b]) < WiFi.RSSI(v)) {
      order[b + 1] = order[b];
      b--;
    }
    order[b + 1] = v;
  }
  for (int k = 0; k < count && k < SCAN_MAX; k++) {
    JsonObject o = out.add<JsonObject>();
    o["ssid"] = WiFi.SSID(order[k]);
    o["rssi"] = WiFi.RSSI(order[k]);
    o["open"] = WiFi.encryptionType(order[k]) == WIFI_AUTH_OPEN;
  }
  WiFi.scanDelete();
}

void netSetCredentials(const String& ssid, const String& pass) {
  configSaveWifi(ssid, pass);
  s_pendingBegin = true;
  s_pendingAt = millis() + 500;
}

// ---------------------------------------------------------------- main

void netBegin() {
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    logLine("WiFi: disconnected (reason %u)", (unsigned)info.wifi_sta_disconnected.reason);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.persistent(false);   // NVS of our own; the driver's copy only goes stale
  WiFi.setHostname(cfg.hostname.c_str());
  WiFi.mode(WIFI_STA);
  // Modem sleep makes the bridge miss and delay packets (DNS, mDNS, the first
  // bytes of a job). It is powered by USB, so the radio stays on.
  WiFi.setSleep(false);
  s_downSince = millis();
  if (cfg.ssid.isEmpty()) {
    logLine("WiFi: no network stored");
    startPortal();
  } else {
    beginStation();
  }
}

void netLoop() {
  if (s_portal) s_dns.processNextRequest();

  if (s_pendingBegin && (int32_t)(millis() - s_pendingAt) >= 0) {
    s_pendingBegin = false;
    if (!s_portal) startPortal();   // keeps the page reachable whatever happens
    WiFi.disconnect(false, false);
    beginStation();
  }

  const bool up = netConnected();
  if (up && !s_wasUp) {
    logLine("WiFi: connected to \"%s\", IP %s, RSSI %d", WiFi.SSID().c_str(),
            WiFi.localIP().toString().c_str(), WiFi.RSSI());
    s_upSince = millis();
    startMdns();
    // The clock, only for "created" and "last used" of the API keys.
    static bool s_ntp = false;
    if (!s_ntp) {
      s_ntp = true;
      configTime(0, 0, "pool.ntp.org", "time.google.com");
    }
  } else if (!up && s_wasUp) {
    s_downSince = millis();
  }
  s_wasUp = up;

  if (up) {
    if (s_portal && millis() - s_upSince > PORTAL_LINGER_MS && millis() - s_portalSince > PORTAL_LINGER_MS) {
      stopPortal();
    }
    return;
  }
  if (!s_portal && millis() - s_downSince > PORTAL_AFTER_MS) startPortal();
  if (s_portal && !cfg.ssid.isEmpty() && WiFi.softAPgetStationNum() == 0 &&
      millis() - s_lastTry > PORTAL_RETRY_MS) {
    beginStation();
  }
}
