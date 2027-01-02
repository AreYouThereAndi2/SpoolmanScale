#pragma once

#include <stddef.h>
#include <stdint.h>

// How the scanner's line is read: speed and polarity. A GM861 leaves the
// factory at 9600 baud, but a setup code, another batch or a converter on its
// cable changes that, and then every code arrives as garbage of the same
// shape (log of 02.01.2027). The scale tries the next setting on each garbled
// code until one comes out as text.

struct ScannerLine {
  uint32_t baud;
  bool     inverted;
};

// What a user's GM861 sends at: no standard rate, but
// every byte logged at seven other settings comes out of "http://.../inventory
// ?spool=41" and a CR at this one (02.01.2027).
constexpr uint32_t SCANNER_BAUD_ODD = 6575;

// In the order they are tried, the likely ones first. Inverted is what a
// scanner behind an RS-232 driver or an inverting level shifter sends.
constexpr ScannerLine SCANNER_LINES[] = {
  {9600, false}, {SCANNER_BAUD_ODD, false}, {9600, true}, {19200, false}, {4800, false}, {115200, false},
  {38400, false}, {57600, false}, {19200, true}, {4800, true}, {115200, true},
  {38400, true}, {57600, true},
};
constexpr size_t SCANNER_LINE_COUNT = sizeof(SCANNER_LINES) / sizeof(SCANNER_LINES[0]);

// Shorter garbage is a glitch on the line, at power-up for one, and shorter
// text proves nothing about the setting.
constexpr size_t SCANNER_GARBLED_MIN = 4;
constexpr size_t SCANNER_PROOF_MIN   = 6;

inline ScannerLine scannerLineAfter(const ScannerLine& now) {
  for (size_t i = 0; i < SCANNER_LINE_COUNT; i++)
    if (SCANNER_LINES[i].baud == now.baud && SCANNER_LINES[i].inverted == now.inverted)
      return SCANNER_LINES[(i + 1) % SCANNER_LINE_COUNT];
  return SCANNER_LINES[0];
}

// Text as a code carries it: printable, tabs and the separators of a GS1 code
// allowed, umlauts only as proper UTF-8.
inline bool scannerTextClean(const char* s, size_t n) {
  for (size_t i = 0; i < n; i++) {
    const uint8_t c = (uint8_t)s[i];
    if (c == '\t' || (c >= 0x1C && c < 0x7F)) continue;
    const size_t more = (c >= 0xC2 && c < 0xE0) ? 1 : (c >= 0xE0 && c < 0xF0) ? 2
                      : (c >= 0xF0 && c < 0xF5) ? 3 : 0;
    if (!more || i + more >= n) return false;
    for (size_t k = 1; k <= more; k++)
      if (((uint8_t)s[i + k] & 0xC0) != 0x80) return false;
    i += more;
  }
  return n > 0;
}
