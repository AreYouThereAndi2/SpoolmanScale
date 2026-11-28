#pragma once

// ============================================================
//  1-BIT RASTERS
//
//  Rows of dots, MSB first, 1 = black, every row padded to whole
//  bytes (what PBM P4 stores). Plain C++ without Arduino, so the
//  host tests in test/test_bridge_raster.py compile it as it is.
//
//  The two orientations: clients lay a label out as it is READ
//  (layout_w x layout_h); the printer takes rows across its head
//  in feed order (printable_w wide). A profile's rotation says
//  how one turns into the other; rows travel through RowSinks
//  so a long receipt never has to be in RAM as a whole.
// ============================================================

#include <stddef.h>
#include <stdint.h>

static inline int rowBytes(int w) {
  return (w + 7) >> 3;
}
static inline bool dotGet(const uint8_t* row, int x) {
  return (row[x >> 3] >> (7 - (x & 7))) & 1;
}
static inline void dotSet(uint8_t* row, int x) {
  row[x >> 3] |= (uint8_t)(0x80 >> (x & 7));
}

// ORs w dots of src (starting at dot 0) into dst at dot dx. Dots that fall
// outside [0, dstW) are dropped.
void bitsOr(uint8_t* dst, int dstW, int dx, const uint8_t* src, int w);
// Sets the dots [x, x + w) of a row, clipped to [0, dstW).
void bitsFill(uint8_t* dst, int dstW, int x, int w);
// Reverses the order of the first w dots of a row in place.
void bitsReverse(uint8_t* row, int w);

// Reads a PBM P4 header ("P4", width, height, comments allowed, one
// whitespace byte before the data). Returns the header length, 0 when more
// bytes are needed (give at most 64), -1 when it is not a valid P4 header.
int pbmParseHeader(const uint8_t* buf, size_t len, int* w, int* h);
// Writes "P4\n<w> <h>\n"; returns its length (buf needs 24 bytes).
int pbmWriteHeader(char* buf, int w, int h);

// Takes rows one by one, top to bottom. False stops the producer (the
// printer link broke, the client went away).
class RowSink {
 public:
  virtual ~RowSink() {}
  virtual bool row(const uint8_t* bits) = 0;
};

// Collects rows into a frame of w x h (stride rowBytes(w)). Rows after the
// h-th are dropped.
class FrameSink : public RowSink {
 public:
  FrameSink(uint8_t* frame, int w, int h) : _f(frame), _w(w), _h(h), _y(0) {}
  bool row(const uint8_t* bits) override;
  int rows() const { return _y; }

 private:
  uint8_t* _f;
  int _w, _h, _y;
};

// Size of the printed raster for a layout frame and rotation.
void rotatedSize(int lw, int lh, int rotation, int* pw, int* ph);

// Turns a frame in reading orientation into print rows: rotation 0, 90
// (clockwise), 180 or 270 (counterclockwise). rowbuf holds one print row
// (rowBytes(pw) bytes). False when the sink stopped.
//   90:  layout dot (lx, ly) -> print dot (pw - 1 - ly, lx)
//   270: layout dot (lx, ly) -> print dot (ly, ph - 1 - lx)
bool frameEmit(const uint8_t* frame, int lw, int lh, int rotation, RowSink& sink, uint8_t* rowbuf);

// Shrinks rows of srcW x srcH to fit dstW x dstH (same factor both ways,
// nearest dot, centered across). Rows that the factor drops are skipped;
// the output is shorter than dstH by up to one row, so a frame sink below
// should be cleared first.
class ShrinkSink : public RowSink {
 public:
  // rowbuf: rowBytes(dstW) bytes.
  ShrinkSink(RowSink& out, int srcW, int srcH, int dstW, int dstH, uint8_t* rowbuf);
  bool row(const uint8_t* bits) override;
  // The factor as num / den (num <= den).
  int num() const { return _num; }
  int den() const { return _den; }

 private:
  RowSink& _out;
  int _srcW, _dstW, _num, _den, _x0, _cw, _y, _emitted;
  uint8_t* _buf;
};

// The factor ShrinkSink uses: min(dstW / srcW, dstH / srcH), never above 1.
void shrinkFactor(int srcW, int srcH, int dstW, int dstH, int* num, int* den);
