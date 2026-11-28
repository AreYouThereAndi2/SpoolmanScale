#pragma once

// ============================================================
//  TEXT WITH THE BUILT-IN FONT (font_data.h)
//
//  UTF-8 in, dots out. One font of 24 dots per line, drawn 1x,
//  2x or 3x; bold is the glyph drawn twice, one dot (times the
//  size) apart. Signs the font lacks print as "?"; combining
//  marks (a decomposed umlaut's U+0308) are dropped.
//  Plain C++, no Arduino.
// ============================================================

#include <stddef.h>
#include <stdint.h>

// Decodes one code point at s (at most len bytes) and returns the bytes it
// took (at least 1). Malformed input yields U+FFFD.
int utf8Next(const char* s, size_t len, uint32_t* cp);

// Glyph index for a code point; the "?" glyph when there is none, -1 for
// a sign that takes no room (combining marks, zero width space, soft hyphen).
int fontGlyphIndex(uint32_t cp);

// Line height in dots for size 1..3.
static inline int textLineHeight(int size) {
  return 24 * size;
}

// Width of len bytes of text on one line.
int textWidth(const char* s, size_t len, int size, bool bold);

// Draws len bytes of text with the pen at x; the line's top is at row
// "top" of a band of bandH rows starting at line "bandY" of the canvas
// (stride rowBytes(w), w dots wide). Parts outside the band are clipped,
// so a line can be drawn band by band.
void textDraw(uint8_t* band, int w, int bandY, int bandH, int x, int top, const char* s, size_t len,
              int size, bool bold);

// Word wrap: from s (len bytes), the longest prefix that fits maxW.
// Returns the bytes of the line in *lineLen (trailing spaces cut) and the
// bytes to skip to the next line. Breaks at spaces and after '-', at '\n'
// always, and inside a word only when the word alone is wider than maxW.
// With wrap false the line ends only at '\n' (and is clipped when drawn).
size_t textBreak(const char* s, size_t len, int maxW, int size, bool bold, bool wrap, size_t* lineLen);
