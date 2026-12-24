#pragma once

#include <stddef.h>
#include <stdint.h>

#include <WString.h>

#include "services/ble_service.h"
#include "services/label_layout_rules.h"
#include "services/label_raster.h"

// ============================================================
//  THE PRINT BRIDGE
//
//  An ESP32 with classic Bluetooth next to a printer that only
//  prints over SPP (the TYPONOS PM240): it takes a job over the
//  WLAN, or over a cable (services/bridge_wire.h), and hands it on. Its firmware and setup live in bridge/
//  of this repository; this is the scale's side of its HTTP API.
//
//    GET  /api/status   reachable? which printer, busy?
//    POST /api/print    body = the raw TSPL job, answered when the
//                       bytes are out (up to 30 s)
//
//  From bridge v0.2.0 on (its status carries "api") the bridge
//  keeps roll profiles, and the scale prints a picture instead:
//
//    GET  /api/media           the rolls and which one is loaded
//    POST /api/media/loaded    {"id":...}: another roll is loaded
//                              (needs a key with the admin scope)
//    POST /api/print/bitmap?media=<id>
//                              the label as 1-bit rows in reading
//                              orientation, X-Width/X-Height; the
//                              bridge turns it for the roll and
//                              builds the TSPL itself
//
//  The rolls are kept here for a minute (PB_MEDIA_MAX_AGE_MS) and
//  asked again by "Verbindung prüfen", by the printer screen and
//  after the bridge refused a job for another roll. A v0.1.0
//  bridge answers 404 for /api/media and gets the TSPL job of
//  before, 50 x 30 (services/tspl_printer.h). An API key, when one
//  is set on the bridge, goes in X-Api-Key.
//
//  Plain sockets rather than HTTPClient: the print blocks the loop
//  for seconds, and the print card has to keep turning while the
//  body goes out and while the bridge talks to the printer, which
//  HTTPClient's blocking send and header wait would not allow.
// ============================================================

enum PrintBridgeResult : uint8_t {
  PB_OK = 0,
  PB_NO_HOST,         // no address set
  PB_NO_MEMORY,       // the job could not be built
  PB_UNREACHABLE,     // the name did not resolve, or no connection
  PB_SEND_FAILED,     // the connection dropped while the job went out
  PB_NO_ANSWER,       // all sent, no answer in time
  PB_NO_PRINTER,      // 412: no printer chosen on the bridge
  PB_PRINTER_FAILED,  // 502: the bridge could not reach or write the printer
  PB_AUTH,            // 401: API key wrong or missing
  PB_BUSY,            // 409: another job is running
  PB_REFUSED,         // any other answer
  PB_MEDIA_MISMATCH,  // 409 "media mismatch": another roll is loaded
  PB_SCOPE,           // 403: the key may not print
  PB_TOO_LARGE,       // 400 "too large": the picture exceeds the roll
};

// Blocking, from appLoop(): builds the TSPL job for the raster and posts it.
// progress keeps the print card turning; printBridgePhase() says where it is.
PrintBridgeResult printBridgePrint(const char* host, const char* api_key,
                                   const LabelRaster& image, uint16_t media_w_mm,
                                   uint16_t media_l_mm, BleProgressFn progress);

// The same label as a picture for the loaded roll of a v0.2.0 bridge: the
// raster's first content_width dots of every row go out as they are.
PrintBridgeResult printBridgePrintBitmap(const char* host, const char* api_key,
                                         const char* media_id, const LabelRaster& image,
                                         BleProgressFn progress);

// Where a print stands, in the BLE session's terms so the print card needs
// no second table: CONNECT, SEND (with printBridgeBytes), AWAIT. IDLE outside.
BleSessionPhase printBridgePhase();
void printBridgeBytes(size_t* sent, size_t* total);

// What GET /api/status said. Blocking for up to a few seconds; safe on the
// web job task (it touches no LVGL, no NVS).
struct PrintBridgeStatus {
  int  http;               // the HTTP code, or <= 0 when there was no answer
  bool reachable;          // answered with ok:true
  bool printer_set;        // the bridge has a printer chosen
  bool printer_connected;  // its SPP link is up right now
  bool busy;
  int  battery;            // percent, -1 when unknown
  char version[16];
  char printer_name[32];
  char printer_address[18];
  bool api;                // "api" in the answer: a bridge with rolls (v0.2.0 on)
};
void printBridgeStatus(const char* host, const char* api_key, PrintBridgeStatus* out);

// ---- the rolls ("Rollen") of a v0.2.0 bridge ------------------------------

#define PB_MEDIA_ID_LEN    25
#define PB_MEDIA_NAME_LEN  33
// Four built-ins and up to sixteen of the user's own.
#define PB_MEDIA_MAX       20
// How long the list counts as current before a print asks again.
#define PB_MEDIA_MAX_AGE_MS 60000UL

struct PrintBridgeMedia {
  char id[PB_MEDIA_ID_LEN];
  char name[PB_MEDIA_NAME_LEN];
  LabelRollSpec roll;
};

enum PrintBridgeMediaState : uint8_t {
  PBM_UNKNOWN = 0,   // not asked yet, or no usable answer
  PBM_LEGACY,        // v0.1.0: no rolls, the raw TSPL job at 50 x 30
  PBM_READY,         // the list and the loaded roll are known
};

// Blocking: GET /api/media, the cache refreshed with the answer. The HTTP
// code, or <= 0 when there was none. Safe on any task: the cache has a lock.
// progress, when given, keeps the print card turning.
int printBridgeFetchMedia(const char* host, const char* api_key, BleProgressFn progress);
// What the cache knows of this host: PBM_UNKNOWN for another host. fresh,
// when given, says whether the answer is younger than PB_MEDIA_MAX_AGE_MS.
PrintBridgeMediaState printBridgeMediaState(const char* host, bool* fresh);
// The loaded roll; false when the cache has none for this host.
bool printBridgeLoadedMedia(const char* host, PrintBridgeMedia* out);
// The cache as JSON for the browser: {"state":..,"loaded":..,"list":[..]}.
void printBridgeMediaJson(const char* host, String& out);
// Counts every change of the cache, so a screen can tell it is out of date.
uint32_t printBridgeMediaGeneration();
// Asks GET /api/media on a task of its own, for a screen that must not wait;
// nothing when one is already asking.
void printBridgeMediaRefreshAsync(const char* host, const char* api_key);
// Blocking: POST /api/media/loaded, then the list asked again. The HTTP code.
int printBridgeSetLoaded(const char* host, const char* api_key, const char* id);
// The roll the bridge named when it refused a job for another one, by its
// name where the list knows it.
void printBridgeMismatchName(char* out, size_t n);
