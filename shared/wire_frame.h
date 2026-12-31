#pragma once

// ============================================================
//  THE CABLE BETWEEN THE SCALE AND THE PRINT BRIDGE
//
//  Both firmwares include this file: the frames on the UART that
//  joins the scale's debug socket (GPIO43/44) to the bridge's
//  RX2/TX2. No Arduino in here, so the host test compiles it.
//
//    A5 | type | seq | length (2, low first) | payload | CRC-16 (2)
//
//  Bridge -> scale, unasked, every WIRE_HELLO_MS:
//    H  hello: protocol, room climate, firmware version
//  Scale -> bridge, on every change and every WIRE_HELLO_MS:
//    L  status light: state, brightness, percent of a print
//       (bridges before 0.4.0 read the first two only)
//    S  a sound, once: number and volume (tones.h)
//       (bridges before 0.5.0 pass over it)
//  One request at a time, scale first; every frame of it is
//  answered with A (taken) or N (damaged, send it again) before
//  the next one goes, which is the flow control: the bridge says A
//  to a piece of a print once the printer has taken it.
//    Q  id (4), "POST /api/print\n<bytes>\n<header lines>"
//    D  a piece of the body
//    R  the HTTP status (2) of the answer, then
//    D  pieces of it, and E at its end
// ============================================================

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define WIRE_BAUD         460800
#define WIRE_PROTOCOL     1
#define WIRE_HELLO_MS     2000UL
#define WIRE_PAYLOAD_MAX  512
#define WIRE_OVERHEAD     7
#define WIRE_START        0xA5
// Half a frame is given up when the line falls silent for this long.
#define WIRE_GAP_MS       100UL

enum WireType : uint8_t {
  WIRE_HELLO = 'H', WIRE_LIGHT = 'L', WIRE_REQUEST = 'Q', WIRE_DATA = 'D',
  WIRE_REPLY = 'R', WIRE_END = 'E',   WIRE_ACK = 'A',     WIRE_NAK = 'N',
  WIRE_SOUND = 'S'
};

// What the status light shows. A print outranks them all and is the bridge's
// own business: it knows about jobs from the WLAN too.
enum WireLight : uint8_t {
  LIGHT_OFF = 0,
  LIGHT_TAG,       // blue: a known spool lies on the scale
  LIGHT_UNKNOWN,   // amber: a tag nobody knows, or a warning
  LIGHT_GOOD,      // green: saved
  LIGHT_BAD,       // red: something failed
  LIGHT_JOB,       // turquoise bar: how far the 3D print is
  LIGHT_JOB_HELD,  // the same in amber: paused
};

#define LIGHT_LEDS 4

// The bar: full for every quarter that is done, faint for the one the print
// is in, dark after it.
inline uint8_t lightBarLevel(int led, uint8_t percent, uint8_t level) {
  if (level == 0 || percent >= (led + 1) * (100 / LIGHT_LEDS)) return level;
  if (percent < led * (100 / LIGHT_LEDS)) return 0;
  const uint8_t faint = level / 5;
  return faint < 4 ? 4 : faint;
}

struct WireHello {
  uint8_t protocol;
  bool    climate;      // the two readings below are current
  int16_t temp_deci;    // 0.1 degrees Celsius
  uint16_t rh_deci;     // 0.1 percent
  char    version[16];
};

inline uint16_t wireCrc(uint16_t crc, uint8_t b) {
  crc ^= (uint16_t)b << 8;
  for (int i = 0; i < 8; i++) crc = crc & 0x8000 ? (uint16_t)(crc << 1) ^ 0x1021 : (uint16_t)(crc << 1);
  return crc;
}

// Builds a frame; out holds len + WIRE_OVERHEAD bytes. The size, 0 when the
// payload is too long.
inline size_t wireEncode(uint8_t type, uint8_t seq, const void* payload, size_t len, uint8_t* out) {
  if (len > WIRE_PAYLOAD_MAX) return 0;
  out[0] = WIRE_START;
  out[1] = type;
  out[2] = seq;
  out[3] = (uint8_t)len;
  out[4] = (uint8_t)(len >> 8);
  if (len) memcpy(out + 5, payload, len);
  uint16_t crc = 0xFFFF;
  for (size_t i = 1; i < 5 + len; i++) crc = wireCrc(crc, out[i]);
  out[5 + len] = (uint8_t)crc;
  out[6 + len] = (uint8_t)(crc >> 8);
  return len + WIRE_OVERHEAD;
}

enum WireFeed : uint8_t { WIRE_MORE, WIRE_FRAME, WIRE_DAMAGED };

struct WireParser {
  uint8_t  type = 0, seq = 0;
  uint16_t len = 0;
  uint8_t  payload[WIRE_PAYLOAD_MAX + 1];   // one spare, for a terminator

  // now: a clock in ms, for frames that stop half way.
  WireFeed feed(uint8_t b, uint32_t now) {
    if (_n && now - _last > WIRE_GAP_MS) _n = 0;
    _last = now;
    if (_n == 0) {
      if (b == WIRE_START) { _n = 1; _crc = 0xFFFF; }
      return WIRE_MORE;
    }
    const size_t at = _n++;
    if (at < 5) {
      _crc = wireCrc(_crc, b);
      if (at == 1) type = b;
      else if (at == 2) seq = b;
      else if (at == 3) len = b;
      else {
        len |= (uint16_t)b << 8;
        if (len > WIRE_PAYLOAD_MAX) _n = 0;   // noise, not a frame
      }
      return WIRE_MORE;
    }
    if (at < 5u + len) {
      _crc = wireCrc(_crc, b);
      payload[at - 5] = b;
      return WIRE_MORE;
    }
    if (at == 5u + len) { _low = b; return WIRE_MORE; }
    _n = 0;
    payload[len] = 0;
    return (uint16_t)(_low | b << 8) == _crc ? WIRE_FRAME : WIRE_DAMAGED;
  }

 private:
  size_t   _n = 0;
  uint16_t _crc = 0;
  uint8_t  _low = 0;
  uint32_t _last = 0;
};

#define WIRE_HELLO_MIN 6

// The hello's payload; out holds WIRE_HELLO_MIN + 15 bytes.
inline size_t wireHelloPack(const WireHello& h, uint8_t* out) {
  out[0] = h.protocol;
  out[1] = h.climate ? 1 : 0;
  out[2] = (uint8_t)h.temp_deci;
  out[3] = (uint8_t)((uint16_t)h.temp_deci >> 8);
  out[4] = (uint8_t)h.rh_deci;
  out[5] = (uint8_t)(h.rh_deci >> 8);
  size_t n = 0;
  while (n < sizeof(h.version) - 1 && h.version[n]) { out[WIRE_HELLO_MIN + n] = (uint8_t)h.version[n]; n++; }
  return WIRE_HELLO_MIN + n;
}

inline bool wireHelloUnpack(const uint8_t* p, size_t len, WireHello* h) {
  if (len < WIRE_HELLO_MIN || p[0] != WIRE_PROTOCOL) return false;
  h->protocol = p[0];
  h->climate = p[1] & 1;
  h->temp_deci = (int16_t)(p[2] | p[3] << 8);
  h->rh_deci = (uint16_t)(p[4] | p[5] << 8);
  size_t n = len - WIRE_HELLO_MIN;
  if (n > sizeof(h->version) - 1) n = sizeof(h->version) - 1;
  memcpy(h->version, p + WIRE_HELLO_MIN, n);
  h->version[n] = 0;
  return true;
}
