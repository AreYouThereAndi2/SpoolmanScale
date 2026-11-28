#pragma once

// ============================================================
//  DOCUMENTS (POST /api/print/document)
//
//  A list of items (text, columns, line, feed, QR, barcode,
//  image) laid out top to bottom at a given width. Two passes:
//  docLayout() measures every item, so the height is known
//  before the first row goes out (the TSPL BITMAP header needs
//  it); docRender() then draws a band of rows at a time and
//  hands the rows to a RowSink. Only one band is in RAM, so a
//  receipt can be any length.
//  Plain C++, no Arduino: test/test_bridge_raster.py compiles it.
// ============================================================

#include <stddef.h>
#include <stdint.h>

#include "raster.h"

enum DocType : uint8_t { DOC_TEXT, DOC_COLUMNS, DOC_LINE, DOC_FEED, DOC_QR, DOC_BARCODE, DOC_IMAGE };
enum DocAlign : uint8_t { DOC_LEFT, DOC_CENTER, DOC_RIGHT };
enum DocBarcode : uint8_t { DOC_CODE128, DOC_EAN13 };

#define DOC_MAX_ITEMS     64
#define DOC_QR_MAX_VERSION 15     // 77 x 77 modules, up to 412 bytes at level M

// An image's rows, top to bottom, w dots each (rowBytes(w) bytes). rewind()
// starts again from the top; the renderer reads every row once per pass.
class DocImage {
 public:
  virtual ~DocImage() {}
  virtual bool rewind() = 0;
  virtual bool nextRow(uint8_t* row) = 0;
  int w = 0, h = 0;
};

struct DocItem {
  uint8_t type = DOC_TEXT;
  uint8_t size = 1;          // text size 1..3
  uint8_t align = DOC_LEFT;
  bool    bold = false;
  bool    wrap = true;
  bool    hrText = false;    // barcode: digits under the bars
  bool    dashed = false;    // line
  uint8_t format = DOC_CODE128;
  uint8_t ecc = 1;           // QR: 0 L, 1 M, 2 Q, 3 H
  uint8_t module = 0;        // barcode: dots per module, 0 = as wide as fits (max 3)
  const char* text = "";     // text, columns left, QR / barcode data (NUL terminated)
  const char* right = "";    // columns right
  int     dots = 0;          // feed: rows; line: thickness; barcode: bar height; QR: size
  DocImage* image = nullptr;
  // Filled by docLayout():
  int y = 0;
  int h = 0;
  int mod = 0;               // QR / barcode module size in dots
  int boxW = 0;              // QR / barcode width in dots
  uint8_t* qr = nullptr;     // the encoded QR (malloc'd, docFree() releases it)
};

// Lays the items out at width w. Returns the total height in dots, or -1
// with a short English error text in err (what the API returns as "error").
int docLayout(DocItem* items, int n, int w, char* err, size_t errLen);

// Draws rows [0, height) of the laid-out document into sink. band is
// bandRows * rowBytes(w) bytes; imgRow rowBytes(w) bytes.
bool docRender(DocItem* items, int n, int w, int height, RowSink& sink, uint8_t* band, int bandRows,
               uint8_t* imgRow);

// Frees what docLayout() allocated.
void docFree(DocItem* items, int n);

enum DocValign : uint8_t { DOC_TOP, DOC_MIDDLE, DOC_BOTTOM };

// The whole output of a document: for a label (targetH > 0) exactly targetH
// rows (content placed per valign, shrunk to fit when shrink is set and it
// is taller); for continuous media (targetH <= 0) contentH rows.
// shrinkBuf: rowBytes(w) bytes, only used when shrinking.
bool docEmit(DocItem* items, int n, int w, int contentH, int targetH, uint8_t valign, bool shrink,
             RowSink& sink, uint8_t* band, int bandRows, uint8_t* imgRow, uint8_t* shrinkBuf);

// Base64 (standard alphabet, padding optional; whitespace and '\' are
// skipped, so "\/" from JSON encoders that escape slashes works) decoded a
// little at a time from a buffer that stays put (flash or RAM).
class Base64Reader {
 public:
  Base64Reader() {}
  Base64Reader(const char* s, size_t len) : _s(s), _len(len) {}
  void reset() { _pos = 0; _acc = 0; _bits = 0; _end = false; }
  // Up to n decoded bytes; returns how many (less at the end or on garbage).
  size_t read(uint8_t* out, size_t n);

 private:
  const char* _s = nullptr;
  size_t _len = 0, _pos = 0;
  uint32_t _acc = 0;
  int _bits = 0;
  bool _end = false;
};

// A PBM P4 image inside a Base64 string. open() reads the header.
class DocPbmBase64 : public DocImage {
 public:
  DocPbmBase64(const char* s, size_t len) : _r(s, len) {}
  bool open();
  bool rewind() override;
  bool nextRow(uint8_t* row) override;

 private:
  Base64Reader _r;
  int _hdr = 0;
};
