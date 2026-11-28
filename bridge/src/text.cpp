#include "text.h"

#include "font_data.h"
#include "raster.h"

int utf8Next(const char* str, size_t len, uint32_t* cp) {
  const uint8_t* s = (const uint8_t*)str;
  if (len == 0) {
    *cp = 0;
    return 0;
  }
  const uint8_t c = s[0];
  if (c < 0x80) {
    *cp = c;
    return 1;
  }
  int need;
  uint32_t v;
  if ((c & 0xE0) == 0xC0) {
    need = 1;
    v = c & 0x1F;
  } else if ((c & 0xF0) == 0xE0) {
    need = 2;
    v = c & 0x0F;
  } else if ((c & 0xF8) == 0xF0) {
    need = 3;
    v = c & 0x07;
  } else {
    *cp = 0xFFFD;
    return 1;
  }
  for (int i = 1; i <= need; i++) {
    if ((size_t)i >= len || (s[i] & 0xC0) != 0x80) {
      *cp = 0xFFFD;
      return i;
    }
    v = (v << 6) | (s[i] & 0x3F);
  }
  // Overlong forms and surrogates are malformed too.
  static const uint32_t MIN[4] = { 0, 0x80, 0x800, 0x10000 };
  if (v < MIN[need] || v > 0x10FFFF || (v >= 0xD800 && v <= 0xDFFF)) v = 0xFFFD;
  *cp = v;
  return need + 1;
}

static int findGlyph(uint32_t cp) {
  int lo = 0, hi = FONT_GLYPHS - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    const uint32_t c = FONT_TABLE[mid].cp;
    if (c == cp) return mid;
    if (c < cp) lo = mid + 1;
    else hi = mid - 1;
  }
  return -2;
}

int fontGlyphIndex(uint32_t cp) {
  if (cp == '\t') cp = ' ';
  if (cp < 0x20 || (cp >= 0x7F && cp < 0xA0)) return -1;
  if ((cp >= 0x300 && cp <= 0x36F) || cp == 0xAD || cp == 0x200B || cp == 0x200C || cp == 0x200D ||
      cp == 0xFEFF) {
    return -1;
  }
  if (cp == 0x202F || cp == 0x2009 || cp == 0x2007) cp = ' ';   // narrow and other spaces
  if (cp == 0x2212 || cp == 0x2010 || cp == 0x2011) cp = '-';   // minus, hyphens
  const int i = findGlyph(cp);
  if (i >= 0) return i;
  return findGlyph('?');
}

static int glyphAdvance(int gi, int size, bool bold) {
  return (FONT_TABLE[gi].adv + (bold ? 1 : 0)) * size;
}

int textWidth(const char* s, size_t len, int size, bool bold) {
  int w = 0;
  size_t i = 0;
  while (i < len) {
    uint32_t cp;
    i += utf8Next(s + i, len - i, &cp);
    const int gi = fontGlyphIndex(cp);
    if (gi >= 0) w += glyphAdvance(gi, size, bold);
  }
  return w;
}

static void drawGlyph(uint8_t* band, int w, int bandY, int bandH, int penX, int top, int gi, int size) {
  const FontGlyph& g = FONT_TABLE[gi];
  if (g.w == 0) return;
  const int rb = rowBytes(g.w);
  const int stride = rowBytes(w);
  const uint8_t* bits = FONT_BITS + g.off;
  for (int gy = 0; gy < g.h; gy++) {
    const uint8_t* src = bits + gy * rb;
    for (int sy = 0; sy < size; sy++) {
      const int y = top + (g.y + gy) * size + sy - bandY;
      if (y < 0 || y >= bandH) continue;
      uint8_t* row = band + (size_t)y * stride;
      for (int gx = 0; gx < g.w; gx++) {
        if (!dotGet(src, gx)) continue;
        const int x = penX + (g.x + gx) * size;
        bitsFill(row, w, x, size);
      }
    }
  }
}

void textDraw(uint8_t* band, int w, int bandY, int bandH, int x, int top, const char* s, size_t len,
              int size, bool bold) {
  // Nothing of this line in the band.
  if (top + textLineHeight(size) <= bandY || top >= bandY + bandH) return;
  size_t i = 0;
  int pen = x;
  while (i < len && pen < w) {
    uint32_t cp;
    i += utf8Next(s + i, len - i, &cp);
    const int gi = fontGlyphIndex(cp);
    if (gi < 0) continue;
    drawGlyph(band, w, bandY, bandH, pen, top, gi, size);
    if (bold) drawGlyph(band, w, bandY, bandH, pen + size, top, gi, size);
    pen += glyphAdvance(gi, size, bold);
  }
}

size_t textBreak(const char* s, size_t len, int maxW, int size, bool bold, bool wrap, size_t* lineLen) {
  int width = 0;
  size_t i = 0;
  size_t breakAt = 0;     // line end at the last chance to break
  size_t resumeAt = 0;    // where the next line starts then
  bool haveBreak = false;
  while (i < len) {
    if (s[i] == '\n') {
      size_t e = i;
      while (e > 0 && s[e - 1] == ' ') e--;
      *lineLen = e;
      return i + 1;
    }
    uint32_t cp;
    const int n = utf8Next(s + i, len - i, &cp);
    const int gi = fontGlyphIndex(cp);
    const int adv = gi >= 0 ? glyphAdvance(gi, size, bold) : 0;
    if (wrap && cp == ' ') {
      // A break before the space; the next line starts after all spaces.
      size_t e = i;
      while (e > 0 && s[e - 1] == ' ') e--;
      size_t r = i;
      while (r < len && s[r] == ' ') r++;
      breakAt = e;
      resumeAt = r;
      haveBreak = e > 0;
      if (!haveBreak) {
        // Spaces at the start of a line count as width (indentation).
      }
    }
    if (wrap && width + adv > maxW && i > 0 && cp != ' ') {
      if (haveBreak) {
        *lineLen = breakAt;
        return resumeAt;
      }
      // One word wider than the line: cut it here.
      *lineLen = i;
      return i;
    }
    width += adv;
    i += n;
    if (wrap && cp == '-' && width <= maxW) {
      breakAt = i;
      resumeAt = i;
      haveBreak = true;
    }
  }
  size_t e = len;
  while (e > 0 && s[e - 1] == ' ') e--;
  *lineLen = e;
  return len;
}
