#pragma once

#include <ArduinoJson.h>
#include <stddef.h>
#include <stdint.h>

#include "services/ams_slots.h"

// ============================================================
//  BAMBUDDY REST CLIENT
//
//  Same job as filaman_api: talk to one backend and hand the
//  answer back in the Spoolman JSON shape, so the UI never
//  learns there is a third backend. No LVGL, no lang.h.
//
//  Every function returns the HTTP status code, with two
//  exceptions that predate any request:
//    -1  the request could not be built (no base url, bad id)
//    -2  the answer was not parsable JSON, or a read modify
//        write was aborted rather than risk losing data
//
//  BamBuddy answers two very different questions on the same
//  server, and both are used:
//
//    /api/v1/spoolbuddy/*   the device protocol its own scale
//                           speaks. Presence, tag events, live
//                           weight, and the weight write back.
//    /api/v1/inventory/*    the spool data our own display needs.
//
//  Verified against BamBuddy 1.2.5.3 on 21.08.2026, see
//  Notes/SpoolmanScale_BamBuddy_Integration.md.
// ============================================================

// Inventory mode. BamBuddy either keeps its own database or proxies to a
// Spoolman server, and the two answer under different path prefixes while
// returning the same field names. Everything else in this module is written
// once and works in both.
enum BbInventoryMode : uint8_t {
  BB_INV_LOCAL    = 0,   // /api/v1/inventory
  BB_INV_SPOOLMAN = 1    // /api/v1/spoolman/inventory
};

// --- setup ---------------------------------------------------

// Asks GET /api/v1/settings/spoolman which mode the server runs in and
// remembers the answer, along with the Spoolman url when there is one. Call
// once after connecting; without an answer the mode of the last one
// stands, and LOCAL before any, the default of a fresh BamBuddy install.
// Returns the HTTP code. 403 means the API key lacks "Read Status".
int  bbDetectInventoryMode(const char* base_url, const char* api_key,
       uint32_t timeout_ms = 5000);

// Keeps BamBuddy's last answer across a restart (NVS "bb_last"), and brings
// it back at boot for the same address. Until the first answer the scale
// otherwise took the local inventory for granted, and an AMS page opened in
// that half minute showed every bay as empty. Loop task only: it writes flash.
void bbRememberMode(const char* base_url);
void bbRecallMode(const char* base_url);

BbInventoryMode bbInventoryMode();

// Which inventory is used: asked of BamBuddy (the default), or set by hand.
// The question needs the API key's "Read Status"; a key without it is
// refused with 403 and the guess is local, which is wrong behind Spoolman.
// A hand-set choice counts only while BamBuddy refuses the question: when it
// answers, its inventory is used (the device calls follow it anyway), and
// bbChoiceOverruled() says so. NVS "bb_inv".
enum BbInventoryChoice : uint8_t {
  BB_CHOICE_AUTO     = 0,
  BB_CHOICE_LOCAL    = 1,
  BB_CHOICE_SPOOLMAN = 2
};
BbInventoryChoice bbInventoryChoice();
void bbSetInventoryChoice(BbInventoryChoice choice);
// HTTP code of the last mode question, 0 before the first, -1 transport.
int bbLastModeProbe();

// Path prefix of the active inventory mode, without a trailing slash.
const char* bbInventoryBase();

// Url of the Spoolman server behind BamBuddy, empty in local mode. Reported
// by BamBuddy with a trailing slash, which is stripped here. Used by the
// drying date side channel, which writes extra.last_dried straight to
// Spoolman because BamBuddy has no field for it.
const char* bbSpoolmanUrl();

// The Spoolman address set on the scale for BamBuddy's Spoolman mode, ""
// for BamBuddy's own. Needed when BamBuddy reaches its Spoolman under a name
// the scale cannot (a Docker service name). NVS "bb_sm_url".
const char* bbSpoolmanUrlOverride();
void bbSetSpoolmanUrlOverride(const char* url);
// True when BamBuddy answered with the other inventory than the one set by
// hand here: BamBuddy's is used, and the settings page says so.
bool bbChoiceOverruled();

// Stable device id derived from the MAC, "ssc-<12 hex>", mirroring the
// "sb-<mac>" of BamBuddy's own daemon. Needs no NVS entry.
const char* bbDeviceId();

// --- reading -------------------------------------------------

// Reachability in two steps, because BamBuddy has no /health endpoint at all
// (404 in 1.2.5.3) and everything else needs the key:
//   GET /api/v1/updates/version   public, proves the server is there
//   GET /api/v1/system/info       proves the key is accepted
// Returns 200 when both pass, 401/403 when the server answers but rejects
// the key, and the transport error otherwise. That lets the connection test
// tell a wrong key from a dead server, which neither other backend can.
int  bbGetHealthCode(const char* base_url, const char* api_key,
       uint32_t timeout_ms = 4000);

bool bbGetVersion(const char* base_url, const char* api_key,
       char* out_version, size_t out_size, uint32_t timeout_ms = 4000);

// Reads a spool exactly as BamBuddy stores it, skipping the Spoolman shaping
// mapSpool() applies. Only spool creation needs this: subtype and color_name
// are folded into filament.name by the mapping and rgba loses its alpha, so a
// copy built from the mapped form would come out poorer than its template.
int  bbGetSpoolRawJson(const char* base_url, const char* api_key, int spool_id,
       JsonDocument& doc, uint32_t timeout_ms = 8000,
       DeserializationError* out_err = nullptr);

// Single spool, translated into the Spoolman shape.
int  bbGetSpoolJson(const char* base_url, const char* api_key, int spool_id,
       JsonDocument& doc, uint32_t timeout_ms = 8000,
       DeserializationError* out_err = nullptr);

// Whole inventory as a Spoolman shaped array. BamBuddy sends no count header
// and has no page size, so this is the expensive call - the tag lookup does
// not use it.
int  bbGetSpoolListJson(const char* base_url, const char* api_key,
       bool allow_archived, JsonDocument& doc, uint32_t timeout_ms = 15000,
       DeserializationError* out_err = nullptr);

// Storage locations, as a Spoolman shaped array of names.
int  bbGetLocationsJson(const char* base_url, const char* api_key,
       JsonDocument& doc, uint32_t timeout_ms = 8000,
       DeserializationError* out_err = nullptr);

// Counts active spools by fetching the list with a filter that keeps only
// the ids. Returns the count, or a negative HTTP/parse error.
int  bbCountActiveSpools(const char* base_url, const char* api_key,
       uint32_t timeout_ms = 10000);

// Tag lookup. Goes through the device protocol rather than the inventory
// API, for three reasons: it is the only path that exists in both inventory
// modes, the server decides where to search, and it makes the BamBuddy web
// interface react to a scan on this scale.
//
// The identifier is normalised to plain hex before asking, because that is
// what BamBuddy stores. A spool tagged by an older SpoolmanScale carries
// separators in Spoolman's extra.tag and would be missed, so a failed lookup
// is retried once with the string exactly as the caller supplied it.
//
// chip_uid is the chip of a Bambu tag on the reader, tagNativeUid(): it goes
// out beside the tray uuid, see the definition.
//
// Returns a Spoolman shaped array with one entry, or an empty array when
// nothing matched.
int  bbFindSpoolByTag(const char* base_url, const char* api_key,
       const char* tag, JsonDocument& doc, uint32_t timeout_ms = 10000,
       DeserializationError* out_err = nullptr, const char* chip_uid = nullptr);

// --- writing -------------------------------------------------

// The weight write back. weight_grams is the GROSS weight including the
// spool core: BamBuddy subtracts core_weight itself and derives weight_used
// from it. Handing it the remaining weight would subtract the core twice.
// Goes through the device protocol, which routes to the right inventory mode
// on the server side and works in both.
int  bbUpdateSpoolWeight(const char* base_url, const char* api_key,
       int spool_id, float gross_grams, uint32_t timeout_ms = 8000);

// Links a tag to a spool. Both identifiers must be plain uppercase hex:
// the Spoolman mode endpoint validates against ^[0-9A-Fa-f]+$ and answers
// 422 for anything with separators. Pass tray_uuid for Bambu spools (32
// chars) and tag_uid for everything else (8 to 30).
int  bbLinkTag(const char* base_url, const char* api_key, int spool_id,
       const char* tag_uid, const char* tray_uuid, uint32_t timeout_ms = 8000);

// Removes the tag from a spool. Not the link endpoint in reverse: that one
// only ever writes. Both inventory modes take an explicit null on the plain
// PATCH instead, and BamBuddy tells "sent as null" from "not sent" - an
// omitted field means "leave alone", so the nulls have to be in the body.
int  bbUnlinkTag(const char* base_url, const char* api_key, int spool_id,
       uint32_t timeout_ms = 8000);

int  bbArchiveSpool(const char* base_url, const char* api_key, int spool_id,
       uint32_t timeout_ms = 5000);

// Brings an archived spool back. The counterpart to bbArchiveSpool(); BamBuddy
// keeps both under the same inventory base.
int  bbRestoreSpool(const char* base_url, const char* api_key, int spool_id,
       uint32_t timeout_ms = 8000);

// Writes a "[dried:YYYY-MM-DD]" marker into the note field, the only free
// text BamBuddy offers. Read modify write: the rest of the note has to
// survive, so a failed read means no write at all rather than an overwrite.
// iso may be longer than the date, only the first ten characters are used.
// Writes "[drying:<value>]" into the spool's note, replacing an earlier one.
int  bbPatchDryingNote(const char* base_url, const char* api_key, int spool_id,
                       const char* value, uint32_t timeout_ms);
int  bbPatchDriedNote(const char* base_url, const char* api_key, int spool_id,
       const char* iso, uint32_t timeout_ms = 8000);

// Reads extra.last_dried straight from the Spoolman server behind BamBuddy.
// Needed because the proxy does not pass extra through, and possible because
// the spool id is the same on both sides. Empty when there is none.
bool bbGetDriedFromSpoolman(int spool_id, char* out_iso, size_t out_size,
       uint32_t timeout_ms = 6000);

// Generic PATCH on the spool for the plain fields. Pass nullptr / a negative
// number to leave a field untouched. Note that BamBuddy treats null as
// "unchanged" and an empty string as "clear".
int  bbPatchSpoolFields(const char* base_url, const char* api_key, int spool_id,
       const int* label_weight, const int* core_weight, const float* weight_used,
       const char* storage_location, const char* note, uint32_t timeout_ms = 8000);

// Resolves a colour value into BamBuddy's catalogue name, e.g. F75403 plus
// "PETG HF" into "Orange". out_name is left empty when the colour is unknown,
// which is a normal answer rather than a failure.
int  bbLookupColorName(const char* base_url, const char* api_key, const char* hex6,
       const char* material, char* out_name, size_t out_size,
       uint32_t timeout_ms = 6000);

// Fields for a new spool. material is the only one BamBuddy insists on;
// everything else may stay empty or zero and is then left off the request.
struct BbNewSpool {
  const char* material        = nullptr;  // required
  const char* subtype         = nullptr;
  const char* brand           = nullptr;
  const char* color_name      = nullptr;
  const char* rgba            = nullptr;  // RRGGBBAA
  int         label_weight    = 0;
  int         core_weight     = 0;
  float       weight_used     = 0.0f;     // consumption, not remaining
  int         nozzle_temp_min = 0;
  int         nozzle_temp_max = 0;
  float       cost_per_kg     = 0.0f;     // 0 leaves the price unset
  // A filament in the user's Spoolman the spool is made on, with all it
  // carries. Spoolman mode only; 0 lets BamBuddy find or make one.
  int         spoolman_filament_id = 0;
  // The slicer profile: a local preset's id ("50") and its name. Both
  // inventories take them; nullptr leaves the spool without one.
  const char* slicer_filament      = nullptr;
  const char* slicer_filament_name = nullptr;
};

// Creates a spool in whichever inventory is active.
//
// Deliberately no tag: the built-in inventory would take tag_uid and
// tray_uuid right here, but the Spoolman proxy has neither field in its
// create schema and drops them without an error - the spool would come back
// with HTTP 200 and no tag at all. Both modes therefore link afterwards
// through bbLinkTag(), the one place that already tells them apart.
int  bbCreateSpool(const char* base_url, const char* api_key,
       const BbNewSpool& spool, int* out_spool_id,
       uint32_t timeout_ms = 8000);

// --- ams slots -----------------------------------------------

// Live AMS state of one printer, filtered down to the twelve fields the view
// shows. PrinterStatus carries 66 of them, including camera paths, HMS
// errors and every temperature, so the filter here is not an optimisation
// but the difference between a small document and the free heap.
//
// Clears out before the request. Answers 200 for a printer without an AMS as
// well: ams_exists is then false and only the external holder is filled.
// A printer id of 0 or less never leaves the device, it returns -1.
int  bbGetAmsState(const char* base_url, const char* api_key, int printer_id,
       AmsSlotState& out, uint32_t timeout_ms = 8000);

// Only which bays hold a spool. Bays without the printer's own word on it
// (an old BamBuddy) are left out.
int  bbGetAmsPresence(const char* base_url, const char* api_key, int printer_id,
       AmsBayPresence& out, uint32_t timeout_ms = 4000);

// Every configured printer. The response schema of this endpoint is empty in
// BamBuddy's own OpenAPI, so the shape is not guessed: a bare array, and an
// object carrying "printers" or "items", are all accepted and the form that
// arrived is logged once.
int  bbListPrinters(const char* base_url, const char* api_key,
       AmsPrinterList& out, uint32_t timeout_ms = 8000);

// Pins a spool to a bay. The two inventory modes take different routes and
// different key names for the same thing, and they are not a prefix apart:
// local is /inventory/assignments with spool_id, behind Spoolman it is
// /spoolman/inventory/slot-assignments with spoolman_spool_id.
//
// All four values are mandatory on both. BamBuddy validates tray_id to 0..3
// and ams_id to 0..255, so the external holder is checked before the request
// rather than after, to keep a 422 from reading like a broken server.
//
// The POST also configures the bay on the printer over MQTT, which is a side
// effect on hardware that weighing never had before. A disconnected printer
// is worth telling the user about first.
int  bbAssignSlot(const char* base_url, const char* api_key, int spool_id,
       int printer_id, int ams_id, int tray_id, uint32_t timeout_ms = 8000);

// Releases a bay. The asymmetry is BamBuddy's: locally an assignment is
// addressed by the bay it sits in, behind Spoolman by the spool that holds
// it. A caller that knows only the spool therefore needs the bay as well for
// the local mode, and passes what it has.
int  bbUnassignSlot(const char* base_url, const char* api_key, int spool_id,
       int printer_id, int ams_id, int tray_id, uint32_t timeout_ms = 6000);

// Where this spool currently sits, or ams -1 when nowhere. Reads the whole
// assignment list of the printer: neither mode has a by-spool lookup, and
// the enriched list behind Spoolman is the narrower of the two answers.
int  bbFindSpoolSlot(const char* base_url, const char* api_key, int spool_id,
       int printer_id, int* out_ams, int* out_tray, uint32_t timeout_ms = 8000);

// The other direction: which spool sits in this bay. Returns the id, 0 when
// the bay carries no assignment, or a negative code. FilaMan needs no
// counterpart - its display answer names the spool per bay, BamBuddy's does
// not, and this is the only route that closes that gap.
int  bbFindBaySpool(const char* base_url, const char* api_key, int printer_id,
       int ams_id, int tray_id, uint32_t timeout_ms = 8000);

// Every assignment of a printer, from one request. For the AMS view, which
// wants a weight per bay and would otherwise ask per bay. Returns 200 and
// fills out_count, or a negative code.
int  bbFindPrinterSpools(const char* base_url, const char* api_key, int printer_id,
       AmsSlotSpool* out, uint8_t max, uint8_t* out_count, uint32_t timeout_ms = 8000);

// Every bay of one unit at once, from the same single request: out_by_tray[i]
// is the spool in bay i, 0 where none is assigned. For the card's "all spools
// in this unit" drying answer, which needs the whole unit before it can say
// how many spools it would write. Returns 200 or a negative code.
int  bbFindUnitSpools(const char* base_url, const char* api_key, int printer_id,
       int ams_id, int* out_by_tray, uint8_t n, uint32_t timeout_ms = 8000);

// --- device protocol -----------------------------------------

// Registers the scale so it shows up under Settings > SpoolBuddy. The
// calibration values are reported for display only; the answer's tare_offset
// and calibration_factor are deliberately ignored by the caller, ours are
// measured locally on the factor screen.
int  bbRegisterDevice(const char* base_url, const char* api_key,
       const char* ip, const char* firmware, int32_t tare_offset,
       float calibration_factor, uint32_t timeout_ms = 8000);

// Heartbeat. Must run at least every 30 s or BamBuddy shows the scale as
// offline (OFFLINE_THRESHOLD_SECONDS). Writes any queued command into
// out_command, which is empty when there is nothing to do. A 404 means the
// device was removed in the web interface and has to register again.
// out_write_spool_id receives the spool a queued "write_tag" command refers
// to, so that command can be declined by id. 0 when there is none.
int  bbHeartbeat(const char* base_url, const char* api_key, bool nfc_ok,
       bool scale_ok, uint32_t uptime_s, const char* ip, const char* firmware,
       char* out_command, size_t out_command_size, int* out_write_spool_id = nullptr,
       uint32_t timeout_ms = 5000);

// Reports a scanned tag and returns the spool BamBuddy matched it to, or 0
// when it knows none. This is also the tag lookup: it is the only path that
// works in both inventory modes, and it makes the web interface react to
// scans on our scale.
int  bbTagScanned(const char* base_url, const char* api_key,
       const char* tag_uid, const char* tray_uuid, int* out_spool_id,
       uint32_t timeout_ms = 8000);

int  bbTagRemoved(const char* base_url, const char* api_key,
       const char* tag_uid, uint32_t timeout_ms = 4000);

// Live weight for the web interface. Throttled by the caller: at most once a
// second, on a change of 2 g or more or when the load came to rest
// (bb_weight_report.h).
int  bbScaleReading(const char* base_url, const char* api_key,
       float grams, bool stable, int32_t raw_adc, uint32_t timeout_ms = 4000);

// Answer to a queued "tare" command.
int  bbSetTare(const char* base_url, const char* api_key, int32_t tare_offset,
       uint32_t timeout_ms = 5000);

// Answers to the queued commands this scale cannot serve. Leaving one
// unanswered leaves BamBuddy's interface waiting, so every command gets a
// reply even when the reply is "no".
int  bbCommandResult(const char* base_url, const char* api_key,
       const char* command, bool success, const char* message,
       uint32_t timeout_ms = 5000);

int  bbDiagnosticResult(const char* base_url, const char* api_key,
       const char* diagnostic, bool success, const char* output,
       int exit_code, uint32_t timeout_ms = 5000);

int  bbWriteTagResult(const char* base_url, const char* api_key, int spool_id,
       const char* tag_uid, bool success, const char* message,
       uint32_t timeout_ms = 5000);

// --- printer control ----------------------------------------
// The printer's main smart plug, the way BamBuddy's printer card picks it,
// and what Auto Power Off is set to on it. API key: "Read Status" to read,
// "Control Printer" to switch.

struct BbPlug {
  int  id;
  bool found;            // the printer has a plug at all
  bool controllable;     // not an MQTT plug, which only reports
  bool state_known;
  bool on;
  bool reachable;
  bool auto_off;         // BamBuddy switches it off after a print itself
  bool off_by_temp;      // ... once the bed is below off_temp_c
  int  off_temp_c;
  char name[32];
};

// 200 with found false for a printer that has no plug.
int bbGetPrinterPlug(const char* base_url, const char* api_key, int printer_id,
                     BbPlug& out, uint32_t timeout_ms = 6000);
// Switches at once. BamBuddy has no cooldown on a manual off; waiting for it
// is the caller's business (services/printer_watch.h).
int bbSwitchPlug(const char* base_url, const char* api_key, int plug_id, bool on,
                 uint32_t timeout_ms = 8000);

struct BbPrinterLive {
  bool  valid;
  // False only when BamBuddy says so; a server that leaves the field out
  // reads as connected, as before the cooldown asked.
  bool  connected;
  bool  awaiting_plate_clear;
  char  state[16];       // Bambu's gcode_state: IDLE, RUNNING, FINISH, FAILED...
  int   progress;        // percent, -1 unknown
  float nozzle_c;        // -1 unknown
  float bed_c;
};
int bbGetPrinterLive(const char* base_url, const char* api_key, int printer_id,
                     BbPrinterLive& out, uint32_t timeout_ms = 6000);

// The newest print archive of a printer: BamBuddy writes one per job, with
// the outcome and, once someone gave it, the verdict.
struct BbJob {
  int   id;              // 0 = no job at all
  bool  finished;        // completed_at is set
  bool  has_verdict;
  float grams;
  char  status[16];      // printing, completed, failed, stopped, cancelled...
  char  name[48];
};
int bbGetLastJob(const char* base_url, const char* api_key, int printer_id,
                 BbJob& out, uint32_t timeout_ms = 6000);
// The answer to "did it work": user_verdict good or reject. API key: "Manage
// Archives".
int bbSetJobVerdict(const char* base_url, const char* api_key, int job_id, bool good,
                    uint32_t timeout_ms = 6000);
