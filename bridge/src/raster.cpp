#include "raster.h"

#include <stdio.h>
#include <string.h>

void bitsOr(uint8_t* dst, int dstW, int dx, const uint8_t* src, int w) {
  int x0 = 0;
  if (dx < 0) x0 = -dx;
  int x1 = w;
  if (dx + x1 > dstW) x1 = dstW - dx;
  if (x0 >= x1) return;
  if (((dx + x0) & 7) == 0 && (x0 & 7) == 0) {
    // Byte aligned on both sides: whole bytes, then the tail.
    const int full = (x1 - x0) >> 3;
    uint8_t* d = dst + ((dx + x0) >> 3);
    const uint8_t* s = src + (x0 >> 3);
    for (int i = 0; i < full; i++) d[i] |= s[i];
    x0 += full << 3;
  }
  for (int x = x0; x < x1; x++) {
    if (dotGet(src, x)) dotSet(dst, dx + x);
  }
}

void bitsFill(uint8_t* dst, int dstW, int x, int w) {
  int a = x < 0 ? 0 : x;
  int b = x + w > dstW ? dstW : x + w;
  for (; a < b && (a & 7); a++) dotSet(dst, a);
  for (; a + 8 <= b; a += 8) dst[a >> 3] = 0xFF;
  for (; a < b; a++) dotSet(dst, a);
}

void bitsReverse(uint8_t* row, int w) {
  for (int a = 0, b = w - 1; a < b; a++, b--) {
    const bool va = dotGet(row, a);
    const bool vb = dotGet(row, b);
    const uint8_t ma = (uint8_t)(0x80 >> (a & 7));
    const uint8_t mb = (uint8_t)(0x80 >> (b & 7));
    if (vb) row[a >> 3] |= ma; else row[a >> 3] &= (uint8_t)~ma;
    if (va) row[b >> 3] |= mb; else row[b >> 3] &= (uint8_t)~mb;
  }
}

// ---------------------------------------------------------------- PBM

static bool isSpace(uint8_t c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

int pbmParseHeader(const uint8_t* buf, size_t len, int* w, int* h) {
  if (len >= 1 && buf[0] != 'P') return -1;
  if (len >= 2 && buf[1] != '4') return -1;
  size_t i = 2;
  long vals[2] = { 0, 0 };
  for (int v = 0; v < 2; v++) {
    // Whitespace and comments up to the number.
    for (;;) {
      if (i >= len) return len >= 64 ? -1 : 0;
      if (isSpace(buf[i])) {
        i++;
      } else if (buf[i] == '#') {
        while (i < len && buf[i] != '\n' && buf[i] != '\r') i++;
      } else {
        break;
      }
    }
    if (buf[i] < '0' || buf[i] > '9') return -1;
    long n = 0;
    while (i < len && buf[i] >= '0' && buf[i] <= '9') {
      n = n * 10 + (buf[i] - '0');
      if (n > 65535) return -1;
      i++;
    }
    if (i >= len) return len >= 64 ? -1 : 0;
    vals[v] = n;
  }
  // Exactly one whitespace byte between the height and the data.
  if (!isSpace(buf[i])) return -1;
  i++;
  if (vals[0] <= 0 || vals[1] <= 0) return -1;
  *w = (int)vals[0];
  *h = (int)vals[1];
  return (int)i;
}

int pbmWriteHeader(char* buf, int w, int h) {
  return snprintf(buf, 24, "P4\n%d %d\n", w, h);
}

// ---------------------------------------------------------------- sinks

bool FrameSink::row(const uint8_t* bits) {
  if (_y >= _h) return true;
  const int rb = rowBytes(_w);
  memcpy(_f + (size_t)_y * rb, bits, rb);
  _y++;
  return true;
}

void rotatedSize(int lw, int lh, int rotation, int* pw, int* ph) {
  if (rotation == 90 || rotation == 270) {
    *pw = lh;
    *ph = lw;
  } else {
    *pw = lw;
    *ph = lh;
  }
}

bool frameEmit(const uint8_t* frame, int lw, int lh, int rotation, RowSink& sink, uint8_t* rowbuf) {
  const int lrb = rowBytes(lw);
  int pw, ph;
  rotatedSize(lw, lh, rotation, &pw, &ph);
  const int prb = rowBytes(pw);
  for (int py = 0; py < ph; py++) {
    switch (rotation) {
      case 0:
        memcpy(rowbuf, frame + (size_t)py * lrb, prb);
        break;
      case 180:
        memcpy(rowbuf, frame + (size_t)(lh - 1 - py) * lrb, prb);
        bitsReverse(rowbuf, pw);
        break;
      case 90: {
        // Print row py is layout column lx = py, read bottom to top.
        memset(rowbuf, 0, prb);
        const int lx = py;
        const uint8_t mask = (uint8_t)(0x80 >> (lx & 7));
        const uint8_t* col = frame + (lx >> 3);
        for (int px = 0; px < pw; px++) {
          const int ly = pw - 1 - px;
          if (col[(size_t)ly * lrb] & mask) dotSet(rowbuf, px);
        }
        break;
      }
      case 270: {
        // Print row py is layout column lx = ph - 1 - py, read top to bottom.
        memset(rowbuf, 0, prb);
        const int lx = ph - 1 - py;
        const uint8_t mask = (uint8_t)(0x80 >> (lx & 7));
        const uint8_t* col = frame + (lx >> 3);
        for (int px = 0; px < pw; px++) {
          if (col[(size_t)px * lrb] & mask) dotSet(rowbuf, px);
        }
        break;
      }
      default:
        return false;
    }
    if (!sink.row(rowbuf)) return false;
  }
  return true;
}

// ---------------------------------------------------------------- shrink

void shrinkFactor(int srcW, int srcH, int dstW, int dstH, int* num, int* den) {
  // Width limits when dstW / srcW < dstH / srcH.
  if ((long)dstW * srcH < (long)dstH * srcW) {
    *num = dstW;
    *den = srcW;
  } else {
    *num = dstH;
    *den = srcH;
  }
  if (*num >= *den || *den <= 0) {
    *num = 1;
    *den = 1;
  }
}

ShrinkSink::ShrinkSink(RowSink& out, int srcW, int srcH, int dstW, int dstH, uint8_t* rowbuf)
    : _out(out), _srcW(srcW), _dstW(dstW), _y(0), _emitted(0), _buf(rowbuf) {
  shrinkFactor(srcW, srcH, dstW, dstH, &_num, &_den);
  _cw = (int)((long)srcW * _num / _den);
  if (_cw > dstW) _cw = dstW;
  _x0 = (dstW - _cw) / 2;
}

bool ShrinkSink::row(const uint8_t* bits) {
  const int y = _y++;
  // This source row starts a new output row when the scaled position moves.
  const long want = (long)(y + 1) * _num / _den;
  if (want <= _emitted) return true;
  _emitted++;
  memset(_buf, 0, rowBytes(_dstW));
  for (int x = 0; x < _cw; x++) {
    long sx = (long)x * _den / _num;
    if (sx >= _srcW) sx = _srcW - 1;
    if (dotGet(bits, (int)sx)) dotSet(_buf, _x0 + x);
  }
  return _out.row(_buf);
}
