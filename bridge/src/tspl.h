#pragma once

// ============================================================
//  TSPL OUTPUT
//
//  Print rows (printable_w dots, 1 = black) in, a TSPL job out:
//  SIZE, GAP (or BLINE for black-mark labels), DIRECTION, DENSITY, [SPEED], CLS, BITMAP with the
//  rows (TSPL wants 0 for a black dot), PRINT - byte for byte the
//  way the vendor app (Labelife) builds a job for the PM240:
//  sizes with one decimal, BITMAP mode 1, a blank line at the end. Continuous paper
//  ("GAP 0 mm,0 mm") is cut into pages of at most segRows rows,
//  each its own SIZE/BITMAP/PRINT, so a long receipt streams
//  through without the printer or the bridge holding it whole;
//  the extra feed to tear off comes after the last page.
//  Plain C++, no Arduino: the bytes go to a callback.
// ============================================================

#include <stddef.h>
#include <stdint.h>

#include "raster.h"

typedef bool (*TsplWriteFn)(const uint8_t* data, size_t len, void* ctx);

struct TsplParams {
  bool continuous = false;
  int  width10 = 500;      // roll width, tenths of a mm
  int  length10 = 300;     // label length, tenths of a mm (label only)
  int  gap10 = 60;         // label only
  bool mark = false;       // label only: BLINE (black mark) instead of GAP
  int  mark10 = 30;        // BLINE height of the mark
  int  markOffset10 = 0;   // BLINE extra feed
  int  density = 10;
  int  speed = 0;          // 0: printer default
  int  direction = 0;      // 0 or 1 (DIRECTION 1 turns the print by 180)
  int  xOffset = 0;        // BITMAP x
  int  printableW = 384;   // dots per row, a multiple of 8
  int  copies = 1;
  int  feedDots = 0;       // continuous: FEED after the last page
  int  segRows = 800;      // continuous: rows per page
};

#define TSPL_OUT_BUF 512

class TsplSink : public RowSink {
 public:
  // totalRows: how many rows will come (the label's printable_h, or the
  // receipt's length). Fewer rows than that are padded white by finish().
  TsplSink(const TsplParams& p, int totalRows, TsplWriteFn fn, void* ctx);
  bool row(const uint8_t* bits) override;
  bool finish();
  int pages() const { return _pages; }

 private:
  bool put(const void* data, size_t len);
  bool putf(const char* fmt, ...) __attribute__((format(printf, 2, 3)));
  bool flush();
  bool startPage();
  bool endPage();

  TsplParams _p;
  int _total, _done, _pageLeft, _pages;
  TsplWriteFn _fn;
  void* _ctx;
  uint8_t _buf[TSPL_OUT_BUF];
  size_t _n;
  bool _ok;
};
