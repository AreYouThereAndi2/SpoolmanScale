// Druckbruecke: WLAN or a cable from the scale -> Bluetooth Classic SPP, for
// the TYPONOS PM240.
// See bridge.h for the why and README.md for the API.

#include <Arduino.h>

#include "auth.h"
#include "bridge.h"
#include "button.h"
#include "buzzer.h"
#include "dht11.h"
#include "keys.h"
#include "light.h"
#include "media.h"
#include "net.h"
#include "printer.h"
#include "scratch.h"
#include "web.h"
#include "wire.h"

// How often the free heap goes to the log. Without PSRAM it is the number to
// watch, and a slow leak shows up here long before a crash.
#define HEAP_LOG_MS (5UL * 60 * 1000)

static uint32_t s_heapLog = 0;

void setup() {
  Serial.begin(115200);
  delay(200);
  logLine("%s %s, reset reason %d", BRIDGE_NAME, BRIDGE_VERSION, (int)esp_reset_reason());
  configLoad();
  keysBegin();
  authBegin();
  buttonBegin();
  mediaBegin();
  scratchBegin();
  logLine("Printer: %s, hostname %s", cfg.printerAddr.isEmpty() ? "none" : cfg.printerAddr.c_str(),
          cfg.hostname.c_str());
  // Bluetooth first: its controller memory is taken in one block, which is
  // easier before WiFi has spread its buffers over the heap.
  printerBegin();
  netBegin();
  webBegin();
  dht11Begin();
  lightBegin();
  buzzerBegin();
  wireBegin();
  logLine("Heap: %u free, %u largest block, IRAM %u more (32-bit only)", (unsigned)heapFree(),
          (unsigned)heapLargest(), (unsigned)(ESP.getFreeHeap() - heapFree()));
}

void loop() {
  netLoop();
  webLoop();
  printerLoop();
  keysLoop();
  buttonLoop();
  dht11Loop();
  wireLoop();
  if (millis() - s_heapLog > HEAP_LOG_MS) {
    s_heapLog = millis();
    logLine("Heap: %u free, %u min, %u largest block", (unsigned)heapFree(),
            (unsigned)heapMinFree(), (unsigned)heapLargest());
  }
  delay(2);
}
