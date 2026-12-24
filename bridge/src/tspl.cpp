#include "tspl.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

TsplSink::TsplSink(const TsplParams& p, int totalRows, TsplWriteFn fn, void* ctx)
    : _p(p), _total(totalRows), _done(0), _pageLeft(0), _pages(0), _fn(fn), _ctx(ctx), _n(0), _ok(true) {
  if (_p.segRows < 8) _p.segRows = 8;
  if (_p.copies < 1) _p.copies = 1;
}

bool TsplSink::flush() {
  if (_n && _ok) _ok = _fn(_buf, _n, _ctx);
  _n = 0;
  return _ok;
}

bool TsplSink::put(const void* data, size_t len) {
  const uint8_t* d = (const uint8_t*)data;
  while (len && _ok) {
    size_t k = TSPL_OUT_BUF - _n;
    if (k > len) k = len;
    memcpy(_buf + _n, d, k);
    _n += k;
    d += k;
    len -= k;
    if (_n == TSPL_OUT_BUF) flush();
  }
  return _ok;
}

bool TsplSink::putf(const char* fmt, ...) {
  char line[96];
  va_list ap;
  va_start(ap, fmt);
  const int n = vsnprintf(line, sizeof(line), fmt, ap);
  va_end(ap);
  if (n < 0 || n >= (int)sizeof(line)) return _ok = false;
  return put(line, (size_t)n);
}

// "50.0 mm", as the vendor app writes it.
static void mm(char* out, size_t len, int tenths) {
  snprintf(out, len, "%d.%d mm", tenths / 10, tenths % 10);
}

bool TsplSink::startPage() {
  const int rows = _p.continuous ? (_total - _done < _p.segRows ? _total - _done : _p.segRows) : _total;
  _pageLeft = rows;
  _pages++;
  char w[24], l[24], g[24];
  mm(w, sizeof(w), _p.width10);
  // Continuous: the page is as long as its rows, rounded up to 0.1 mm.
  mm(l, sizeof(l), _p.continuous ? (rows * 10 + 7) / 8 : _p.length10);
  putf("SIZE %s,%s\r\n", w, l);
  if (_p.mark && !_p.continuous) {
    // Black mark on the back: BLINE <mark height>,<extra feed>.
    char o[24];
    mm(g, sizeof(g), _p.mark10);
    mm(o, sizeof(o), _p.markOffset10);
    putf("BLINE %s,%s\r\n", g, o);
  } else {
    mm(g, sizeof(g), _p.continuous ? 0 : _p.gap10);
    putf("GAP %s,0 mm\r\n", g);
  }
  // Always 0: what has to be turned arrives turned.
  putf("DIRECTION 0,0\r\nDENSITY %d\r\n", _p.density);
  if (_p.speed > 0) putf("SPEED %d\r\n", _p.speed);
  return putf("CLS\r\nBITMAP %d,0,%d,%d,1,", _p.xOffset, _p.printableW / 8, rows);
}

bool TsplSink::endPage() {
  // Copies only for a job of one page: a receipt of several pages cannot be
  // repeated from here (the caller sends it again instead).
  const int copies = _pages == 1 && _done >= _total ? _p.copies : 1;
  // The blank line after PRINT is what the vendor app sends too.
  putf("\r\nPRINT %d\r\n\r\n", copies);
  return _ok;
}

bool TsplSink::row(const uint8_t* bits) {
  if (!_ok) return false;
  if (_done >= _total) return true;
  if (_pageLeft == 0 && !startPage()) return false;
  const int rb = _p.printableW / 8;
  uint8_t inv[64];
  for (int i = 0; i < rb; i += (int)sizeof(inv)) {
    const int k = rb - i < (int)sizeof(inv) ? rb - i : (int)sizeof(inv);
    for (int j = 0; j < k; j++) inv[j] = (uint8_t)~bits[i + j];
    put(inv, (size_t)k);
  }
  _done++;
  if (--_pageLeft == 0) endPage();
  return _ok;
}

bool TsplSink::finish() {
  if (_done < _total) {
    uint8_t blank[48];
    memset(blank, 0, sizeof(blank));
    // Rows wider than 48 bytes do not happen: the head has 384 dots.
    while (_done < _total && _ok) row(blank);
  }
  if (_p.continuous && _p.feedDots > 0) putf("FEED %d\r\n", _p.feedDots);
  return flush();
}
