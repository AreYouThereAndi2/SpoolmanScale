#pragma once

// ============================================================
//  FLASH SCRATCH (the 128 kB "spiffs" partition, no file system)
//
//  The board has about 35 kB of free heap with WiFi and Classic
//  Bluetooth up, 23 kB in one piece: a turned label (712 x 288
//  dots = 25.6 kB for the Dymo 99012) does not fit in RAM. It is
//  written to flash row by row and read back through the cache
//  (mmap) a column at a time. The same goes for the body of a
//  document job, so a Base64 image in it never sits in RAM.
//
//  Two regions, each used as a ring so the erases spread over
//  the sectors: BODY (32 kB) and FRAME (96 kB). The ring
//  positions survive a restart (NVS).
// ============================================================

#include <Arduino.h>

#include "raster.h"

enum ScratchRegion : uint8_t { SCRATCH_BODY = 0, SCRATCH_FRAME = 1 };

struct ScratchArea {
  uint32_t off = 0;     // in the partition
  uint32_t size = 0;    // bytes asked for
};

void   scratchBegin();
// Erases enough sectors for size bytes. False when there is no partition or
// the region is too small.
bool   scratchAlloc(ScratchRegion r, size_t size, ScratchArea* a);
size_t scratchSize(ScratchRegion r);
bool   scratchWrite(const ScratchArea& a, size_t pos, const void* data, size_t len);
// Maps the area for reading; scratchUnmap() when done.
const uint8_t* scratchMap(const ScratchArea& a, uint32_t* handle);
void   scratchUnmap(uint32_t handle);

// Rows into a scratch area (stride rowBytes(w)), in pieces of 512 bytes.
class ScratchFrameSink : public RowSink {
 public:
  ScratchFrameSink(const ScratchArea& a, int w, int h) : _a(a), _w(w), _h(h) {}
  bool row(const uint8_t* bits) override;
  // Pads the frame with white rows to h and writes the rest out.
  bool finish();

 private:
  bool flush();
  ScratchArea _a;
  int _w, _h, _y = 0;
  size_t _pos = 0, _n = 0;
  bool _ok = true;
  uint8_t _buf[512];
};
