#pragma once

#include <stdint.h>

// ============================================================
//  "DRY THIS AMS", when to say it
//
//  A P1S takes a drying command from outside and ignores it, so all the scale
//  can do is say that it is time. No Arduino, no network:
//  test/test_ams_dry_rules.py compiles it.
// ============================================================

#define ADR_UNITS     16
#define ADR_LOOKS     2                            // damp looks in a row
#define ADR_REARM_PCT 5                            // this far below counts as dry again
#define ADR_AGAIN_MS  (12UL * 60UL * 60UL * 1000UL)

// The setting, as stored: the humidity it speaks up at. 0 is off.
enum AmsDryAt : uint8_t { ADR_OFF = 0, ADR_40, ADR_50, ADR_60, ADR_COUNT };
inline int amsDryPercent(uint8_t at) {
  return at == ADR_40 ? 40 : at == ADR_50 ? 50 : at == ADR_60 ? 60 : 0;
}

struct AmsDryLook {
  int  printer_id;
  int  ams_id;
  int  humidity;      // percent, below 0 unknown
  bool can_dry;       // an AMS 2 Pro or an AMS HT
  bool holds_spool;
  bool drying;
  bool printer_free;  // connected and not at a print
};

struct AmsDryUnit {
  int           printer_id;   // 0: free
  int           ams_id;
  uint8_t       damp;         // looks in a row
  bool          quiet;        // told, or just dried
  bool          until_dry;    // quiet for good, until it has been dry once
  unsigned long quiet_ms;
};

struct AmsDryWatch {
  AmsDryUnit unit[ADR_UNITS];
};

inline AmsDryUnit* amsDryUnit(AmsDryWatch& w, int printer_id, int ams_id, bool add) {
  AmsDryUnit* free_one = nullptr;
  for (AmsDryUnit& u : w.unit) {
    if (u.printer_id == printer_id && u.ams_id == ams_id) return &u;
    if (!u.printer_id && !free_one) free_one = &u;
  }
  if (!add || !free_one) return nullptr;
  *free_one = AmsDryUnit{};
  free_one->printer_id = printer_id;
  free_one->ams_id     = ams_id;
  return free_one;
}

inline void amsDryQuiet(AmsDryUnit& u, bool until_dry, unsigned long now) {
  u.damp      = 0;
  u.quiet     = true;
  u.until_dry = until_dry;
  u.quiet_ms  = now;
}

// Whether a reminder for this unit still holds, for one that is on screen.
inline bool amsDryStillDue(const AmsDryLook& l, int percent) {
  return percent > 0 && l.can_dry && l.holds_spool && l.printer_free && !l.drying &&
         l.humidity >= percent;
}

// One look at one unit. True when it is time to say it. An opened lid lets
// room air in for a while, so one damp look is not enough.
inline bool amsDryLook(AmsDryWatch& w, const AmsDryLook& l, int percent, unsigned long now) {
  if (!l.can_dry || percent <= 0) return false;
  AmsDryUnit* u = amsDryUnit(w, l.printer_id, l.ams_id, true);
  if (!u) return false;
  if (l.drying) {
    // The reading right after a cycle is not worth a second reminder.
    amsDryQuiet(*u, false, now);
    return false;
  }
  if (l.humidity >= 0 && l.humidity <= percent - ADR_REARM_PCT) {
    *u = AmsDryUnit{l.printer_id, l.ams_id, 0, false, false, 0};
    return false;
  }
  if (u->quiet && (u->until_dry || now - u->quiet_ms < ADR_AGAIN_MS)) return false;
  u->quiet = false;
  if (!amsDryStillDue(l, percent)) {
    u->damp = 0;
    return false;
  }
  if (u->damp < ADR_LOOKS) u->damp++;
  return u->damp >= ADR_LOOKS;
}
