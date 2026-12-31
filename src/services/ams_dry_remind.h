#pragma once

#include <stdint.h>

// ============================================================
//  AMS DRYING REMINDER (BamBuddy only)
//
//  Looks at every printer in turn and names a damp AMS whose printer is free.
//  The question itself is a step of ui/printer_popups.cpp. What was answered
//  is kept in RAM: after a restart the reminder may come once more.
// ============================================================

#define ADR_FIRST_MS  60000UL                      // after boot
#define ADR_ROUND_MS  (10UL * 60UL * 1000UL)       // between two rounds
#define ADR_STEP_MS   3000UL                       // between two printers of a round

extern uint8_t g_ams_dry_at;      // NVS "bb_dryremind", an AmsDryAt

struct AmsDryDue {
  int  printer_id;       // 0: nothing due
  int  ams_id;
  int  humidity;
  char printer[24];
  char unit[32];         // the name given on the server, may be empty
};

// From appLoop(). One request on a pass that does anything.
void amsDryRemindTick();
const AmsDryDue& amsDryRemindDue();
// The answer. until_dry: not again before it has been dry; else in 12 hours.
void amsDryRemindAnswer(bool until_dry);
