#include "bridge.h"

#include <Preferences.h>
#include <esp_heap_caps.h>
#include <stdarg.h>

BridgeConfig cfg;

uint32_t heapFree()    { return heap_caps_get_free_size(MALLOC_CAP_8BIT); }
uint32_t heapLargest() { return heap_caps_get_largest_free_block(MALLOC_CAP_8BIT); }
uint32_t heapMinFree() { return heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT); }

// One namespace for everything. NVS survives an OTA update and a web flash
// without "erase", so a board keeps WLAN, key and printer across versions.
static const char* NVS_NS = "bridge";

void configLoad() {
  Preferences p;
  // Opened for writing once, so the namespace exists: a read-only open of a
  // namespace that was never written logs "nvs_open failed: NOT_FOUND" on
  // every boot of a fresh board.
  p.begin(NVS_NS, false);
  p.end();
  p.begin(NVS_NS, true);
  // getString() logs an error for every key that was never written, which
  // filled the boot log of a fresh board; ask first.
  auto str = [&p](const char* k, const char* def) {
    return p.isKey(k) ? p.getString(k, def) : String(def);
  };
  cfg.ssid           = str("ssid", "");
  cfg.pass           = str("pass", "");
  cfg.hostname       = str("host", DEFAULT_HOSTNAME);
  cfg.printerAddr    = str("bt_addr", "");
  cfg.printerName    = str("bt_name", "");
  cfg.printerPin     = str("bt_pin", DEFAULT_PRINTER_PIN);
  cfg.printerChannel = p.isKey("bt_chan") ? p.getInt("bt_chan", 0) : 0;
  p.end();
  if (!hostnameValid(cfg.hostname)) cfg.hostname = DEFAULT_HOSTNAME;
  if (cfg.printerPin.isEmpty()) cfg.printerPin = DEFAULT_PRINTER_PIN;
}

void configSaveWifi(const String& ssid, const String& pass) {
  cfg.ssid = ssid;
  cfg.pass = pass;
  Preferences p;
  p.begin(NVS_NS, false);
  p.putString("ssid", ssid);
  p.putString("pass", pass);
  p.end();
}

void configSavePrinter(const String& addr, const String& name, const String& pin) {
  // Another printer has its own channel; SDP finds it on the next connect.
  if (addr != cfg.printerAddr) configSavePrinterChannel(0);
  cfg.printerAddr = addr;
  cfg.printerName = name;
  cfg.printerPin  = pin.isEmpty() ? String(DEFAULT_PRINTER_PIN) : pin;
  Preferences p;
  p.begin(NVS_NS, false);
  p.putString("bt_addr", cfg.printerAddr);
  p.putString("bt_name", cfg.printerName);
  p.putString("bt_pin", cfg.printerPin);
  p.end();
}

void configSavePrinterChannel(int channel) {
  if (channel == cfg.printerChannel) return;
  cfg.printerChannel = channel;
  Preferences p;
  p.begin(NVS_NS, false);
  p.putInt("bt_chan", channel);
  p.end();
}

void configSaveHostname(const String& hostname) {
  cfg.hostname = hostname;
  Preferences p;
  p.begin(NVS_NS, false);
  p.putString("host", hostname);
  p.end();
}

bool hostnameValid(const String& h) {
  if (h.length() < 1 || h.length() > 32) return false;
  if (h[0] == '-' || h[h.length() - 1] == '-') return false;
  for (size_t i = 0; i < h.length(); i++) {
    const char c = h[i];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
  }
  return true;
}

bool btAddressValid(const String& a) {
  if (a.length() != 17) return false;
  for (size_t i = 0; i < 17; i++) {
    const char c = a[i];
    if (i % 3 == 2) {
      if (c != ':') return false;
    } else if (!isxdigit((unsigned char)c)) {
      return false;
    }
  }
  return true;
}

void logLine(const char* fmt, ...) {
  char buf[256];
  const unsigned long ms = millis();
  int n = snprintf(buf, sizeof(buf), "[%6lu.%03lu] ", ms / 1000, ms % 1000);
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf + n, sizeof(buf) - n - 1, fmt, ap);
  va_end(ap);
  Serial.println(buf);
}
