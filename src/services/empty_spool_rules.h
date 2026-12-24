#pragma once

// When a weighed spool counts as empty. No Arduino and no device state, so
// test/test_empty_spool_rules.py runs these on the host.

// Grams of filament left at or below which a spool is offered for archiving.
// A real spool is easily some grams off its stored empty weight, in both
// directions, so a negative remainder counts too.
#define EMPTY_SPOOL_MAX_G      10.0f

// After "not now" the same spool is asked about again only once its reading
// moved by this much.
#define EMPTY_SPOOL_RECHANGE_G 2.0f

// Without a stored empty weight the scale cannot tell what is left and does
// not ask.
static inline bool emptySpoolIsEmpty(float remaining_g, float spool_weight_g) {
  return spool_weight_g > 0.0f && remaining_g <= EMPTY_SPOOL_MAX_G;
}

static inline bool emptySpoolRefused(int spool_id, float gross_g,
                                     int refused_id, float refused_gross_g) {
  const float moved = gross_g > refused_gross_g ? gross_g - refused_gross_g
                                                : refused_gross_g - gross_g;
  return spool_id == refused_id && moved < EMPTY_SPOOL_RECHANGE_G;
}
