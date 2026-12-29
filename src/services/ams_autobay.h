#pragma once

#include <stdint.h>

// ============================================================
//  AMS AUTO BAY
//
//  Watches every printer's bays while a weighed spool waits for its bay, and
//  names the one that was filled. The rules are in ams_autobay_rules.h; here
//  is only the worker that asks BamBuddy, on a task of its own like the
//  weights: a request every two seconds on the loop would hold the display.
//
//  Reads only. ams_pick.cpp decides what a finding means and assigns.
// ============================================================

struct AutoBayHit {
  int     printer_id;
  uint8_t ams_id;
  uint8_t tray_id;
  char    printer[24];   // empty with a single printer
};

// Called every pass. want: a spool waits. detect: it has left the scale and
// the question is on screen, so a bay filled from now on is its bay. Starts
// and stops the worker as needed.
void autoBayTick(bool want, bool detect);

// True once per watch, when exactly one bay was filled.
bool autoBayTake(AutoBayHit& out);
