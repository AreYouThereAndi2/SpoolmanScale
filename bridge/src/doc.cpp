#include "doc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "barcode.h"
#include "qrcodegen.h"
#include "text.h"

#define LINE_PAD     4    // above and below a line item
#define BARCODE_PAD  4    // above and below the bars
#define BARCODE_GAP  2    // between the bars and their digits
#define COLUMN_GAP   12   // between left and right of a columns item, times the size

static int alignX(uint8_t align, int w, int boxW) {
  if (align == DOC_CENTER) return (w - boxW) / 2;
  if (align == DOC_RIGHT) return w - boxW;
  return 0;
}

static void setErr(char* err, size_t len, const char* fmt, int a = 0) {
  if (err && len) snprintf(err, len, fmt, a);
}

// Quiet zones (in modules) left and right of the bars.
static void quietZones(uint8_t format, int* l, int* r) {
  if (format == DOC_EAN13) {
    *l = 11;
    *r = 7;
  } else {
    *l = 10;
    *r = 10;
  }
}

static int barcodeModules(const DocItem& it, uint8_t* mods, size_t cap, char* digits) {
  if (it.format == DOC_EAN13) return ean13Encode(it.text, mods, cap, digits);
  return code128Encode(it.text, mods, cap);
}

static int textLines(const char* s, int w, int size, bool bold, bool wrap) {
  const size_t len = strlen(s);
  int lines = 0;
  size_t i = 0;
  do {
    size_t ll;
    const size_t step = textBreak(s + i, len - i, w, size, bold, wrap, &ll);
    i += step;
    lines++;
    if (step == 0) break;
  } while (i < len);
  return lines;
}

int docLayout(DocItem* items, int n, int w, char* err, size_t errLen) {
  if (n > DOC_MAX_ITEMS) {
    setErr(err, errLen, "too many items");
    return -1;
  }
  int y = 0;
  for (int k = 0; k < n; k++) {
    DocItem& it = items[k];
    it.y = y;
    it.h = 0;
    switch (it.type) {
      case DOC_TEXT:
      case DOC_COLUMNS: {
        if (it.size < 1 || it.size > 3) {
          setErr(err, errLen, "item %d: size", k);
          return -1;
        }
        int textW = w;
        if (it.type == DOC_COLUMNS) {
          const int rw = textWidth(it.right, strlen(it.right), it.size, it.bold);
          textW = w - rw - COLUMN_GAP * it.size;
          if (textW < w / 4) {
            setErr(err, errLen, "item %d: right column too wide", k);
            return -1;
          }
        }
        it.h = textLines(it.text, textW, it.size, it.bold, it.type == DOC_COLUMNS ? true : it.wrap) *
               textLineHeight(it.size);
        break;
      }
      case DOC_LINE:
        if (it.dots <= 0) it.dots = 2;
        if (it.dots > 32) it.dots = 32;
        it.h = it.dots + 2 * LINE_PAD;
        break;
      case DOC_FEED:
        if (it.dots < 0) it.dots = 0;
        it.h = it.dots;
        break;
      case DOC_QR: {
        uint8_t temp[qrcodegen_BUFFER_LEN_FOR_VERSION(DOC_QR_MAX_VERSION)];
        it.qr = (uint8_t*)malloc(qrcodegen_BUFFER_LEN_FOR_VERSION(DOC_QR_MAX_VERSION));
        if (!it.qr) {
          setErr(err, errLen, "no memory");
          return -1;
        }
        static const qrcodegen_Ecc ECC[4] = { qrcodegen_Ecc_LOW, qrcodegen_Ecc_MEDIUM,
                                              qrcodegen_Ecc_QUARTILE, qrcodegen_Ecc_HIGH };
        if (!it.text[0] ||
            !qrcodegen_encodeText(it.text, temp, it.qr, ECC[it.ecc & 3], 1, DOC_QR_MAX_VERSION,
                                  qrcodegen_Mask_AUTO, true)) {
          setErr(err, errLen, "item %d: qr data too long", k);
          return -1;
        }
        const int size = qrcodegen_getSize(it.qr);
        int target = it.dots > 0 ? it.dots : 160;
        if (target > w) target = w;
        it.mod = target / size;
        if (it.mod < 1) {
          // Smaller than asked rather than unreadable: one dot per module
          // still needs the full width.
          if (size > w) {
            setErr(err, errLen, "item %d: qr too wide", k);
            return -1;
          }
          it.mod = 1;
        }
        it.boxW = size * it.mod;
        it.h = it.boxW + 4 * it.mod;
        break;
      }
      case DOC_BARCODE: {
        uint8_t mods[BARCODE_MAX_MODULES / 8 + 1];
        char digits[14];
        const int nm = barcodeModules(it, mods, sizeof(mods), digits);
        if (nm <= 0) {
          setErr(err, errLen, "item %d: barcode data", k);
          return -1;
        }
        int ql, qr;
        quietZones(it.format, &ql, &qr);
        const int total = ql + nm + qr;
        int mod = it.module;
        if (mod == 0) {
          mod = w / total;
          if (mod > 3) mod = 3;
        }
        if (mod < 1 || total * mod > w) {
          setErr(err, errLen, "item %d: barcode too wide", k);
          return -1;
        }
        it.mod = mod;
        it.boxW = total * mod;
        if (it.dots <= 0) it.dots = 80;
        it.h = 2 * BARCODE_PAD + it.dots + (it.hrText ? BARCODE_GAP + textLineHeight(1) : 0);
        break;
      }
      case DOC_IMAGE:
        if (!it.image || it.image->w <= 0 || it.image->h <= 0) {
          setErr(err, errLen, "item %d: image", k);
          return -1;
        }
        if (it.image->w > w) {
          setErr(err, errLen, "item %d: image too wide", k);
          return -1;
        }
        it.boxW = it.image->w;
        it.h = it.image->h;
        break;
      default:
        setErr(err, errLen, "item %d: type", k);
        return -1;
    }
    y += it.h;
  }
  return y;
}

void docFree(DocItem* items, int n) {
  for (int k = 0; k < n; k++) {
    free(items[k].qr);
    items[k].qr = nullptr;
  }
}

// ---------------------------------------------------------------- render

static void drawText(const DocItem& it, int w, int textW, uint8_t* band, int by, int bh) {
  const size_t len = strlen(it.text);
  const int lh = textLineHeight(it.size);
  const bool wrap = it.type == DOC_COLUMNS ? true : it.wrap;
  size_t i = 0;
  int top = it.y;
  do {
    size_t ll;
    const size_t step = textBreak(it.text + i, len - i, textW, it.size, it.bold, wrap, &ll);
    if (top + lh > by && top < by + bh) {
      int x = 0;
      if (it.type == DOC_TEXT) x = alignX(it.align, w, textWidth(it.text + i, ll, it.size, it.bold));
      if (x < 0) x = 0;
      textDraw(band, w, by, bh, x, top, it.text + i, ll, it.size, it.bold);
    }
    if (top >= by + bh) break;
    top += lh;
    i += step;
    if (step == 0) break;
  } while (i < len);
}

bool docRender(DocItem* items, int n, int w, int height, RowSink& sink, uint8_t* band, int bandRows,
               uint8_t* imgRow) {
  const int rb = rowBytes(w);
  for (int k = 0; k < n; k++) {
    if (items[k].type == DOC_IMAGE && items[k].image && !items[k].image->rewind()) return false;
  }
  for (int by = 0; by < height; by += bandRows) {
    const int bh = height - by < bandRows ? height - by : bandRows;
    memset(band, 0, (size_t)bh * rb);
    for (int k = 0; k < n; k++) {
      const DocItem& it = items[k];
      if (it.y >= by + bh || it.y + it.h <= by || it.h == 0) continue;
      const int r0 = it.y > by ? it.y : by;                       // canvas rows of this
      const int r1 = it.y + it.h < by + bh ? it.y + it.h : by + bh;  // item in this band
      switch (it.type) {
        case DOC_TEXT:
          drawText(it, w, w, band, by, bh);
          break;
        case DOC_COLUMNS: {
          const int rw = textWidth(it.right, strlen(it.right), it.size, it.bold);
          drawText(it, w, w - rw - COLUMN_GAP * it.size, band, by, bh);
          textDraw(band, w, by, bh, w - rw, it.y, it.right, strlen(it.right), it.size, it.bold);
          break;
        }
        case DOC_LINE:
          for (int y = r0; y < r1; y++) {
            const int ly = y - it.y - LINE_PAD;
            if (ly < 0 || ly >= it.dots) continue;
            uint8_t* row = band + (size_t)(y - by) * rb;
            if (!it.dashed) {
              bitsFill(row, w, 0, w);
            } else {
              for (int x = 0; x < w; x += 16) bitsFill(row, w, x, 8);
            }
          }
          break;
        case DOC_FEED:
          break;
        case DOC_QR: {
          const int size = qrcodegen_getSize(it.qr);
          const int x0 = alignX(it.align, w, it.boxW);
          const int top = it.y + 2 * it.mod;
          for (int y = r0; y < r1; y++) {
            const int my = (y - top) >= 0 ? (y - top) / it.mod : -1;
            if (my < 0 || my >= size) continue;
            uint8_t* row = band + (size_t)(y - by) * rb;
            for (int mx = 0; mx < size; mx++) {
              if (qrcodegen_getModule(it.qr, mx, my)) bitsFill(row, w, x0 + mx * it.mod, it.mod);
            }
          }
          break;
        }
        case DOC_BARCODE: {
          uint8_t mods[BARCODE_MAX_MODULES / 8 + 1];
          char digits[14];
          const int nm = barcodeModules(it, mods, sizeof(mods), digits);
          int ql, qr;
          quietZones(it.format, &ql, &qr);
          const int box = alignX(it.align, w, it.boxW);
          const int x0 = box + ql * it.mod;
          const int barTop = it.y + BARCODE_PAD;
          for (int y = r0; y < r1; y++) {
            if (y < barTop || y >= barTop + it.dots) continue;
            uint8_t* row = band + (size_t)(y - by) * rb;
            for (int m = 0; m < nm; m++) {
              if (dotGet(mods, m)) bitsFill(row, w, x0 + m * it.mod, it.mod);
            }
          }
          if (it.hrText) {
            const char* t = it.format == DOC_EAN13 ? digits : it.text;
            const int tw = textWidth(t, strlen(t), 1, false);
            int tx = box + (it.boxW - tw) / 2;
            if (tx < 0) tx = 0;
            textDraw(band, w, by, bh, tx, barTop + it.dots + BARCODE_GAP, t, strlen(t), 1, false);
          }
          break;
        }
        case DOC_IMAGE: {
          const int x0 = alignX(it.align, w, it.boxW);
          for (int y = r0; y < r1; y++) {
            memset(imgRow, 0, rowBytes(it.image->w));
            if (!it.image->nextRow(imgRow)) return false;
            bitsOr(band + (size_t)(y - by) * rb, w, x0, imgRow, it.image->w);
          }
          break;
        }
      }
    }
    for (int r = 0; r < bh; r++) {
      if (!sink.row(band + (size_t)r * rb)) return false;
    }
  }
  return true;
}

// Emits blank rows.
static bool blankRows(RowSink& sink, int n, uint8_t* row, int w) {
  memset(row, 0, rowBytes(w));
  for (int i = 0; i < n; i++) {
    if (!sink.row(row)) return false;
  }
  return true;
}

bool docEmit(DocItem* items, int n, int w, int contentH, int targetH, uint8_t valign, bool shrink,
             RowSink& sink, uint8_t* band, int bandRows, uint8_t* imgRow, uint8_t* shrinkBuf) {
  if (targetH <= 0) return docRender(items, n, w, contentH, sink, band, bandRows, imgRow);
  if (contentH > targetH) {
    if (!shrink) return false;
    int num, den;
    shrinkFactor(w, contentH, w, targetH, &num, &den);
    const int outH = (int)((long)contentH * num / den);
    const int top = valign == DOC_MIDDLE ? (targetH - outH) / 2 : valign == DOC_BOTTOM ? targetH - outH : 0;
    // The blank rows use the image row buffer: imgRow is free between items.
    if (!blankRows(sink, top, imgRow, w)) return false;
    ShrinkSink s(sink, w, contentH, w, targetH, shrinkBuf);
    if (!docRender(items, n, w, contentH, s, band, bandRows, imgRow)) return false;
    return blankRows(sink, targetH - top - outH, imgRow, w);
  }
  const int spare = targetH - contentH;
  const int top = valign == DOC_MIDDLE ? spare / 2 : valign == DOC_BOTTOM ? spare : 0;
  if (!blankRows(sink, top, imgRow, w)) return false;
  if (!docRender(items, n, w, contentH, sink, band, bandRows, imgRow)) return false;
  return blankRows(sink, spare - top, imgRow, w);
}

// ---------------------------------------------------------------- base64

static int b64Value(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+' || c == '-') return 62;
  if (c == '/' || c == '_') return 63;
  return -1;
}

size_t Base64Reader::read(uint8_t* out, size_t n) {
  size_t got = 0;
  while (got < n) {
    if (_bits >= 8) {
      _bits -= 8;
      out[got++] = (uint8_t)(_acc >> _bits);
      continue;
    }
    if (_end || _pos >= _len) break;
    const char c = _s[_pos++];
    if (c == '=' ) {
      _end = true;
      continue;
    }
    const int v = b64Value(c);
    if (v < 0) {
      if (c == ' ' || c == '\n' || c == '\r' || c == '\t' || c == '\\') continue;
      _end = true;
      continue;
    }
    _acc = (_acc << 6) | (uint32_t)v;
    _bits += 6;
  }
  return got;
}

bool DocPbmBase64::open() {
  uint8_t head[64];
  _r.reset();
  const size_t n = _r.read(head, sizeof(head));
  int pw = 0, ph = 0;
  const int len = pbmParseHeader(head, n, &pw, &ph);
  if (len <= 0) return false;
  w = pw;
  h = ph;
  _hdr = len;
  return rewind();
}

bool DocPbmBase64::rewind() {
  _r.reset();
  uint8_t skip[64];
  return _hdr > 0 && _r.read(skip, (size_t)_hdr) == (size_t)_hdr;
}

bool DocPbmBase64::nextRow(uint8_t* row) {
  const size_t rb = (size_t)rowBytes(w);
  return _r.read(row, rb) == rb;
}
