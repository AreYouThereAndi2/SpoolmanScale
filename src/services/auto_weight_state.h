#pragma once

extern bool g_auto_weight;
extern bool g_auto_loc_popup;
extern float auto_weight_last_val;
extern unsigned long auto_weight_stable_ms;

#define AUTO_WEIGHT_STABLE_MS 3000
#define AUTO_WEIGHT_THRESH_G 0.5f

// Below this much nothing is on the pad, whatever the spool: a tag held to
// the reader alone reads a few grams of drift at most (upstream ee77f0e).
#define AUTO_WEIGHT_EMPTY_PAD_G 20.0f

// The share of the stored empty spool weight the pad must reach, and where
// that stops rising: the lightest real spools are cardboard ones of a little
// over 100 g.
#define AUTO_WEIGHT_SPOOL_BAR_SHARE 0.5f
#define AUTO_WEIGHT_SPOOL_BAR_MAX_G 100.0f

// True while the pad holds too little for this spool to be on it; nothing is
// written while this holds. The bar is half the stored empty spool weight, at
// least AUTO_WEIGHT_EMPTY_PAD_G and at most AUTO_WEIGHT_SPOOL_BAR_MAX_G. Half
// and capped, because the stored weight is often a default (BamBuddy keeps
// 250 g for every spool without its own) and a lighter cardboard spool with
// little left must still count. The 20 g floor alone let a spool tilted off
// the pad file as 0 g: 32 g gross against 207 g (upstream 2d03112f).
float autoWeightPadBar(float spool_weight_g);
bool autoWeightPadTooLight(float grams, float spool_weight_g);
