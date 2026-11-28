#pragma once

// ============================================================
//  MEDIA GEOMETRY ("Rollen")
//
//  The sizes a profile implies, in dots at 203 dpi (8 per mm).
//  Plain C++, no Arduino: the host tests compile it.
// ============================================================

#include <stdint.h>
#include <string.h>

#define HEAD_DOTS 384        // TYPONOS PM240: 48 mm
#define DOTS_PER_MM 8

enum MediaKind : uint8_t { MEDIA_LABEL = 0, MEDIA_CONTINUOUS = 1 };

struct MediaGeom {
  int printable_w;   // across the head, a multiple of 8
  int printable_h;   // along the feed; -1 for continuous
  int layout_w;      // reading orientation
  int layout_h;      // -1 for continuous (any length)
  int x_offset;      // where the printable area starts on the head
};

// Lengths are in tenths of a millimetre. xOffset < 0 means "centered".
static inline MediaGeom mediaGeom(uint8_t kind, int width10, int length10, int rotation, int xOffset) {
  MediaGeom g;
  int pw = width10 * DOTS_PER_MM / 10;
  if (pw > HEAD_DOTS) pw = HEAD_DOTS;
  pw &= ~7;
  if (pw < 8) pw = 8;
  g.printable_w = pw;
  if (kind == MEDIA_CONTINUOUS) {
    g.printable_h = -1;
    g.layout_w = pw;
    g.layout_h = -1;
  } else {
    g.printable_h = length10 * DOTS_PER_MM / 10;
    const bool swap = rotation == 90 || rotation == 270;
    g.layout_w = swap ? g.printable_h : pw;
    g.layout_h = swap ? pw : g.printable_h;
  }
  if (xOffset < 0) {
    g.x_offset = ((HEAD_DOTS - pw) / 2) & ~7;
  } else {
    g.x_offset = xOffset;
  }
  return g;
}

static inline bool mediaRotationValid(uint8_t kind, int rotation) {
  if (kind == MEDIA_CONTINUOUS) return rotation == 0 || rotation == 180;
  return rotation == 0 || rotation == 90 || rotation == 180 || rotation == 270;
}

// [a-z0-9-]{1,24}
static inline bool mediaIdValid(const char* id) {
  const size_t n = strlen(id);
  if (n < 1 || n > 24) return false;
  for (size_t i = 0; i < n; i++) {
    const char c = id[i];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
  }
  return true;
}

// An id from a display name: lower case, umlauts spelled out (ä -> ae,
// ß -> ss), everything else that is not a-z or 0-9 becomes one '-', no '-'
// at either end, at most 24 characters. "rolle" when nothing is left.
// out needs 25 bytes.
static inline void mediaSlug(const char* name, char* out) {
  size_t n = 0;
  bool dash = false;
  auto put = [&](char c) {
    if (c == '-') {
      if (n > 0) dash = true;
      return;
    }
    if (dash && n < 24) out[n++] = '-';
    dash = false;
    if (n < 24) out[n++] = c;
  };
  const unsigned char* s = (const unsigned char*)name;
  while (*s) {
    const unsigned char c = *s;
    if (c >= 'A' && c <= 'Z') { put((char)(c + 32)); s++; continue; }
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) { put((char)c); s++; continue; }
    if (c == 0xC3 && s[1]) {
      const unsigned char d = s[1];
      const char* r = nullptr;
      switch (d) {
        case 0xA4: case 0x84: r = "ae"; break;   // ä Ä
        case 0xB6: case 0x96: r = "oe"; break;   // ö Ö
        case 0xBC: case 0x9C: r = "ue"; break;   // ü Ü
        case 0x9F: r = "ss"; break;              // ß
        default: r = "-"; break;
      }
      for (; *r; r++) put(*r);
      s += 2;
      continue;
    }
    put('-');
    s++;
    // The rest of a multi-byte sign.
    while ((*s & 0xC0) == 0x80) s++;
  }
  while (n > 0 && out[n - 1] == '-') n--;
  out[n] = '\0';
  if (n == 0) strcpy(out, "rolle");
}
