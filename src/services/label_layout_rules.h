#pragma once

#include <stdint.h>

// ============================================================
//  WHICH SIZE A LABEL IS LAID OUT AT, AND IN WHICH SHAPE
//
//  A print bridge from v0.2.0 on keeps roll profiles ("Rollen"):
//  the roll that is loaded says how large the label is in the
//  orientation it is read in, and the bridge turns the picture
//  for the head itself. The scale lays the label out at that
//  size: 384 x 240 dots for the TYPONOS 50 x 30 (the head's 48 mm
//  of it), 712 x 288 for a Dymo 99012 read landscape, 384 x 560 for
//  a Dymo 99015. A
//  receipt roll has no label length; the spool label goes on it
//  30 mm long.
//
//  The shape then says how the layout uses the room: the header
//  across and the code beside or under the facts (what 50 x 30
//  always had), or on a long flat label the code in a column of
//  its own on the right. Larger type from 300 dots both ways, or
//  on a flat label from 34 mm height; extra fact lines only on a
//  label with clearly more room than 50 x 30, so that label stays
//  exactly as it printed before.
//
//  Pure logic, tested in test/test_label_layout_rules.py.
// ============================================================

// The PM240's head, 48 mm at 8 dots to the millimetre.
constexpr uint16_t LABEL_HEAD_DOTS        = 384;
constexpr uint16_t LABEL_DOTS_PER_MM      = 8;
// The spool label on a receipt roll: 30 mm, as long as the TYPONOS label.
constexpr uint16_t LABEL_CONTINUOUS_DOTS  = 240;
// The raster's widest row (label_raster.h) and the most dots a label may
// have: the canvas behind it takes two bytes a dot in PSRAM, 660 kB here,
// on a board with 2 MB of it. A larger custom roll gets a label of this
// size, which the bridge centres on it.
constexpr uint16_t LABEL_LAYOUT_MAX_W     = 1024;
constexpr uint32_t LABEL_LAYOUT_MAX_DOTS  = 330000;
// Below this either way there is no room for a code and a line.
constexpr uint16_t LABEL_LAYOUT_MIN       = 64;
// A flat label: at least twice as wide as tall, and this tall.
constexpr uint16_t LABEL_SIDE_MIN_H       = 200;
// Larger type: both ways at least this, or a flat label this tall.
constexpr uint16_t LABEL_TALL_PX          = 300;
constexpr uint16_t LABEL_SIDE_TALL_PX     = 272;
// Extra fact lines from this many dots on; 50 x 30 has 96 000.
constexpr uint32_t LABEL_ROOMY_DOTS       = 150000;

// A roll as the bridge describes it. layout_w/layout_h are what it derived;
// 0 where it did not say, and the size is worked out the way it does.
struct LabelRollSpec {
  bool     continuous;
  uint16_t width_mm, length_mm;   // length 0 for a continuous roll
  uint16_t rotation;              // 0, 90, 180, 270
  uint16_t layout_w, layout_h;    // dots in reading orientation
};

// The bridge's own derivation: across the head the roll's width, at most
// the head, in whole bytes; along the feed its length. Turned by 90 or 270
// the two swap.
inline void labelRollDerive(const LabelRollSpec& r, uint16_t* w, uint16_t* h) {
  uint32_t across = uint32_t(r.width_mm) * LABEL_DOTS_PER_MM;
  if (across > LABEL_HEAD_DOTS) across = LABEL_HEAD_DOTS;
  across &= ~uint32_t(7);
  const uint32_t along = r.continuous ? 0 : uint32_t(r.length_mm) * LABEL_DOTS_PER_MM;
  const bool swap = !r.continuous && (r.rotation == 90 || r.rotation == 270);
  *w = uint16_t(swap ? along : across);
  *h = uint16_t(swap ? across : along);
}

// The size the label is drawn at. False when the roll leaves no usable label.
inline bool labelLayoutForRoll(const LabelRollSpec& r, uint16_t* w, uint16_t* h) {
  uint16_t dw = 0, dh = 0;
  labelRollDerive(r, &dw, &dh);
  uint32_t lw = r.layout_w ? r.layout_w : dw;
  uint32_t lh = r.continuous ? LABEL_CONTINUOUS_DOTS : (r.layout_h ? r.layout_h : dh);
  // On paper without an end the label is read across the roll.
  if (r.continuous && lw > LABEL_HEAD_DOTS) lw = LABEL_HEAD_DOTS;
  if (lw > LABEL_LAYOUT_MAX_W) lw = LABEL_LAYOUT_MAX_W;
  if (lw && lw * lh > LABEL_LAYOUT_MAX_DOTS) lh = LABEL_LAYOUT_MAX_DOTS / lw;
  if (lw < LABEL_LAYOUT_MIN || lh < LABEL_LAYOUT_MIN) return false;
  *w = uint16_t(lw);
  *h = uint16_t(lh);
  return true;
}

struct LabelShape {
  bool side;    // the code in a column of its own on the right, full height
  bool tall;    // the larger band, title and fact type
  bool roomy;   // fact lines beyond the four of 50 x 30, where they fit
  uint8_t small;  // steps the maker and the title start below their largest type
};

inline LabelShape labelShapeFor(uint16_t w, uint16_t h) {
  LabelShape s{};
  const uint32_t dots = uint32_t(w) * h;
  s.side = w >= 2u * h && h >= LABEL_SIDE_MIN_H && dots >= LABEL_ROOMY_DOTS;
  s.tall = (w >= LABEL_TALL_PX && h >= LABEL_TALL_PX) || (s.side && h >= LABEL_SIDE_TALL_PX);
  s.roomy = dots >= LABEL_ROOMY_DOTS;
  return s;
}

// ---- how much of the label the print takes ---------------------------------
// The layout grows with the label, so a Dymo 99012 came out filled to the edge
// with very large type. A smaller print is laid out in a smaller box in the
// middle of the label: a picture scaled down would leave the code's modules
// too fine to read.
enum LabelFit : uint8_t {
  LABEL_FIT_FILL = 0,
  LABEL_FIT_90,
  LABEL_FIT_80,
  LABEL_FIT_70,
  LABEL_FIT_50X30,    // the type and the code as on a 50 x 30 label
  LABEL_FIT_COUNT
};

// What a box has to keep for a readable code: on a flat label, where the code
// has the full height, and with the code under or beside the facts.
constexpr uint16_t LABEL_FIT_SIDE_MIN_H  = 200;
constexpr uint16_t LABEL_FIT_STACK_MIN_W = 320;
constexpr uint16_t LABEL_FIT_STACK_MIN_H = 240;
constexpr uint16_t LABEL_FIT_NORMAL_W    = 400;
constexpr uint16_t LABEL_FIT_NORMAL_H    = 240;

struct LabelBox {
  uint16_t w, h, x, y;    // dots, x and y from the label's corner
  LabelShape shape;
};

inline uint16_t labelFitSide(uint16_t full, uint16_t want, uint16_t least) {
  if (want < least) want = least;
  want &= ~uint16_t(7);   // whole millimetres, what filament_to_bambuddy is asked for
  return want < full ? want : full;
}

inline LabelBox labelFitBox(uint16_t w, uint16_t h, uint8_t fit) {
  LabelBox b{};
  b.w = w;
  b.h = h;
  b.shape = labelShapeFor(w, h);
  if (fit == LABEL_FIT_50X30) {
    b.w = labelFitSide(w, LABEL_FIT_NORMAL_W, 0);
    b.h = labelFitSide(h, LABEL_FIT_NORMAL_H, 0);
    b.shape = labelShapeFor(b.w, b.h);
  } else if (fit >= LABEL_FIT_90 && fit <= LABEL_FIT_70) {
    const uint32_t pct = fit == LABEL_FIT_90 ? 90 : fit == LABEL_FIT_80 ? 80 : 70;
    const bool side = b.shape.side;
    b.w = labelFitSide(w, uint16_t(w * pct / 100), side ? 0 : LABEL_FIT_STACK_MIN_W);
    b.h = labelFitSide(h, uint16_t(h * pct / 100), side ? LABEL_FIT_SIDE_MIN_H : LABEL_FIT_STACK_MIN_H);
    // The arrangement stays the label's own, only the type follows the box.
    b.shape.small = fit - LABEL_FIT_90;
    b.shape.tall = !b.shape.small && ((b.w >= LABEL_TALL_PX && b.h >= LABEL_TALL_PX) ||
                   (side && b.h >= LABEL_SIDE_TALL_PX));
  }
  b.x = (w - b.w) / 2;
  b.y = (h - b.h) / 2;
  return b;
}
