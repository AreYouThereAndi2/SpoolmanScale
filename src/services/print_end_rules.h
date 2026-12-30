#pragma once

#include <stdint.h>
#include <strings.h>

// ============================================================
//  WAITING FOR THE END OF A PRINT, before the plug is switched off
//
//  Asked for during a print it is that one, asked for before it is the next.
//  Like BamBuddy's Auto Power Off only a print that finished counts: after a
//  failed or cancelled one the printer stays on, somebody wants to look.
//  No Arduino, no network: test/test_print_end_rules.py compiles it.
// ============================================================

// A print on the printer, running, being prepared or paused. A paused one (a
// runout, a jam) cools down like a finished one, and power cut then loses it.
// The spellings the AMS view reads as well.
inline bool printStateActive(const char* st) {
  static const char* const ACTIVE[] = { "RUNNING", "PRINTING", "PREPARE", "PREPARING",
                                        "SLICING", "PAUSE", "PAUSED" };
  for (const char* a : ACTIVE)
    if (strcasecmp(st, a) == 0) return true;
  return false;
}

enum PrintEnd : uint8_t { PE_WAIT = 0, PE_DONE, PE_FAILED };

struct PrintEndWait {
  bool    seen;      // the print has been seen on the printer
  uint8_t ended;     // looks in a row that found it over
};

// One look at the printer. An end counts once two looks agree: between two
// states the printer reports something else for a moment.
inline PrintEnd printEndLook(PrintEndWait& w, bool connected, const char* state) {
  if (!connected || !state || !state[0]) return PE_WAIT;
  if (printStateActive(state)) {
    w.seen = true;
    w.ended = 0;
    return PE_WAIT;
  }
  const bool failed = strcasecmp(state, "FAILED") == 0;
  const bool done = strcasecmp(state, "FINISH") == 0 || strcasecmp(state, "IDLE") == 0;
  if (!w.seen || (!failed && !done)) return PE_WAIT;
  if (++w.ended < 2) return PE_WAIT;
  return failed ? PE_FAILED : PE_DONE;
}
