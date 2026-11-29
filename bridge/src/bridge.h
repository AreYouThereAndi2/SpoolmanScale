#pragma once

#include <Arduino.h>

// ============================================================
//  DRUCKBRUECKE (PRINT BRIDGE)
//
//  Takes label jobs over WLAN (HTTP) and hands
//  them to a TYPONOS PM240 over Bluetooth Classic SPP. The PM240
//  prints only over classic Bluetooth; the scale (ESP32-S3) and
//  browsers have BLE at most, so this board sits near the printer
//  and does nothing but forward bytes.
// ============================================================

// Shown in /api/status, the page and to ESP Web Tools. CI compares a
// bridge-v* tag against BRIDGE_VERSION, so the two cannot drift apart.
#define BRIDGE_NAME    "Druckbrücke"
#define BRIDGE_VERSION "0.2.7"
// The API generation in /api/status ("api"); clients tell v0.1.0 by its absence.
#define BRIDGE_API     "0.2"

// Defaults for a fresh board.
#define DEFAULT_HOSTNAME    "printbridge"
#define DEFAULT_PRINTER_PIN "0000"

// Everything that survives a restart, mirrored from NVS. Written only by the
// loop task (web handlers).
struct BridgeConfig {
  String ssid;
  String pass;
  String hostname;
  String printerAddr;   // "80:52:D3:F8:B9:BC", "" when none is chosen
  String printerName;
  String printerPin;
  int    printerChannel = 0;   // RFCOMM channel that last worked, 0 = unknown
};

extern BridgeConfig cfg;

// Heap that malloc() can hand out (byte-addressable DRAM). ESP.getFreeHeap()
// and ESP.getMaxAllocHeap() count MALLOC_CAP_INTERNAL, which on the ESP32
// includes the IRAM left over after the code: 32-bit access only, no use to
// Bluedroid, WiFi or a String. Since 0.2.6 that leftover is about 33 kB
// (it was 6 kB), so the old numbers would look far better than they are.
uint32_t heapFree();
uint32_t heapLargest();
uint32_t heapMinFree();

void configLoad();
void configSaveWifi(const String& ssid, const String& pass);
void configSavePrinter(const String& addr, const String& name, const String& pin);
void configSaveHostname(const String& hostname);
void configSavePrinterChannel(int channel);

// 1..32 of a-z, 0-9 and '-', not starting or ending with '-': what mDNS and
// DHCP accept as a host label without surprises.
bool hostnameValid(const String& h);
// "AA:BB:CC:DD:EE:FF", hex digits in either case.
bool btAddressValid(const String& a);

// One line to Serial with the uptime in front, written in one call so a line
// from the Bluetooth callbacks cannot tear it.
void logLine(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
