#pragma once

#include <stdint.h>
#include <string.h>

// ============================================================
//  WHICH BAY WAS JUST FILLED
//
//  The printer says per bay whether a spool is in it. This turns a row of
//  such readings into one answer: the bay that was empty and now holds a
//  spool. Pure logic, no Arduino, so test/test_ams_autobay_rules.py can run
//  it on a PC.
//
//  A wrong answer books a spool into the wrong bay, no answer costs one tap.
//  So every doubt ends in no answer:
//   - a bay counts as empty only after it was read empty for a while, and
//     much longer when several bays went empty in one reading: an idle X1C
//     was seen clearing a whole unit for a moment (BamBuddy #3186), and the
//     spools "coming back" were never touched. BamBuddy waits 120 s there.
//   - a bay counts as filled only when two readings in a row say so.
//   - two bays filled at once is a question for the user.
// ============================================================

// Four units of four bays on each of the eight printers the picker offers.
#define AUTOBAY_MAX             128
#define AUTOBAY_EMPTY_MS        4000
#define AUTOBAY_EMPTY_BLANK_MS  120000

enum AutoBayPhase : uint8_t {
  AB_FULL = 0,
  AB_EMPTYING,   // read empty, not for long enough yet
  AB_EMPTY,      // really empty: a spool showing up here was put in
  AB_ARRIVING,   // one reading with a spool
  AB_ARRIVED     // two
};

struct AutoBay {
  uint32_t     since_ms;
  uint32_t     need_ms;
  int          printer_id;
  uint8_t      ams_id;
  uint8_t      tray_id;
  AutoBayPhase phase;
  bool         fresh_empty;   // went from full to empty in this reading
};

struct AutoBayWatch {
  AutoBay bay[AUTOBAY_MAX];
  uint8_t count;
};

enum AutoBayVerdict : uint8_t { ABV_NONE = 0, ABV_ONE, ABV_SEVERAL };

inline void autoBayReset(AutoBayWatch& w) { w.count = 0; }

// A printer that went offline or did not answer: what it said before proves
// nothing about what happened meanwhile.
inline void autoBayForget(AutoBayWatch& w, int printer_id) {
  uint8_t keep = 0;
  for (uint8_t i = 0; i < w.count; i++) {
    if (w.bay[i].printer_id != printer_id) w.bay[keep++] = w.bay[i];
  }
  w.count = keep;
}

// One bay of one reading. detect is false while the spool still lies on the
// scale: whatever goes into the printer then is another one.
inline void autoBayFeed(AutoBayWatch& w, int printer_id, uint8_t ams_id,
                        uint8_t tray_id, bool exists, uint32_t now, bool detect) {
  AutoBay* b = nullptr;
  for (uint8_t i = 0; i < w.count; i++) {
    AutoBay& c = w.bay[i];
    if (c.printer_id == printer_id && c.ams_id == ams_id && c.tray_id == tray_id) {
      b = &c;
      break;
    }
  }
  if (!b) {
    if (w.count >= AUTOBAY_MAX) return;
    b = &w.bay[w.count++];
    *b = AutoBay{now, AUTOBAY_EMPTY_MS, printer_id, ams_id, tray_id,
                 exists ? AB_FULL : AB_EMPTYING, false};
    return;
  }

  b->fresh_empty = false;
  if (!exists) {
    switch (b->phase) {
      case AB_FULL:
        b->phase       = AB_EMPTYING;
        b->since_ms    = now;
        b->need_ms     = AUTOBAY_EMPTY_MS;
        b->fresh_empty = true;
        break;
      case AB_EMPTYING:
        if (now - b->since_ms >= b->need_ms) b->phase = AB_EMPTY;
        break;
      default:
        b->phase = AB_EMPTY;
        break;
    }
    return;
  }

  switch (b->phase) {
    case AB_EMPTY:    b->phase = detect ? AB_ARRIVING : AB_FULL; break;
    case AB_ARRIVING: b->phase = detect ? AB_ARRIVED  : AB_FULL; break;
    case AB_ARRIVED:  if (!detect) b->phase = AB_FULL;           break;
    default:          b->phase = AB_FULL;                        break;
  }
}

// After all bays of one printer's reading. Nobody takes two spools out within
// one reading, so that is the printer clearing its report.
inline void autoBayReadDone(AutoBayWatch& w, int printer_id) {
  uint8_t gone = 0;
  for (uint8_t i = 0; i < w.count; i++) {
    if (w.bay[i].printer_id == printer_id && w.bay[i].fresh_empty) gone++;
  }
  for (uint8_t i = 0; i < w.count; i++) {
    AutoBay& b = w.bay[i];
    if (b.printer_id != printer_id) continue;
    if (gone >= 2 && b.fresh_empty) b.need_ms = AUTOBAY_EMPTY_BLANK_MS;
    b.fresh_empty = false;
  }
}

inline AutoBayVerdict autoBayVerdict(const AutoBayWatch& w, const AutoBay** out) {
  const AutoBay* hit = nullptr;
  uint8_t moving = 0, arrived = 0;
  for (uint8_t i = 0; i < w.count; i++) {
    const AutoBay& b = w.bay[i];
    if (b.phase == AB_ARRIVING) moving++;
    if (b.phase == AB_ARRIVED) { arrived++; hit = &b; }
  }
  if (arrived == 0) return ABV_NONE;
  if (arrived > 1)  return ABV_SEVERAL;
  // A second bay is about to be confirmed: the next reading decides.
  if (moving > 0)   return ABV_NONE;
  if (out) *out = hit;
  return ABV_ONE;
}
