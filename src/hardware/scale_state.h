#pragma once

#include <stdint.h>

void saveCalFactor(float factor);
void saveBagWeight(float weight);
// Every new zero writes one log line with `source` (plain ASCII, e.g. "TARE
// button") and the grams it takes away, so a zero that holds a spool can be
// traced to the moment it was set (upstream c71ae4a).
void saveTareOffset(int32_t offset, const char *source);
// The same with the zero it replaces named by the caller: auto-zero moves
// zero_offset in RAM first and stores it later, so by then the stored value,
// not the one in RAM, is what the new one replaces.
void saveTareOffsetFrom(int32_t offset, int32_t old_zero, const char *source);
void resetScaleFilter();

// The one writer of "this device has a load cell". Both switches - the row in
// the scale menu and /api/scalefitted in the browser - go through here so the
// clean-up cannot be forgotten on one of them.
//
// Turning it off drops the readings on the spot. Without that scl_ok freezes
// at whatever it last was: the 5 s refresher is skipped once the switch is
// off, and the 200 ms loss detector needs scale_ready. On hardware where the
// NAU7802 really is wired that left a green SCL in the header until the next
// restart.
//
// What it cannot do is rearrange the home screen - that is read once while the
// interface is built, which is why both callers still ask for a restart.
void setScaleFitted(bool fitted);
