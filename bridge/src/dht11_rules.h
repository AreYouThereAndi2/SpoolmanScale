#pragma once

// A DHT11's answer, taken from the times between its falling edges. No
// Arduino in here, so the host test compiles it.
//
// After the start signal the sensor pulls the line low (80 us) and lets it
// go (80 us), then sends 40 bits: 50 us low, and high for 26-28 us (0) or
// 70 us (1). From one falling edge to the next that is about 78 or 120 us.

#include <stdint.h>

// Edges that matter: the answer, the start of bit 1, and the end of each bit.
#define DHT11_EDGES 42

struct Dht11Reading {
  int16_t  temp_deci;
  uint16_t rh_deci;
};

// edge_us: the falling edges after the start signal. False unless the times,
// the checksum and the values all make sense.
inline bool dht11Decode(const uint32_t* edge_us, int count, Dht11Reading* out) {
  if (count != DHT11_EDGES) return false;
  uint8_t b[5] = {0, 0, 0, 0, 0};
  for (int i = 0; i < 40; i++) {
    const uint32_t us = edge_us[i + 2] - edge_us[i + 1];
    if (us < 50 || us > 160) return false;
    b[i / 8] = (uint8_t)(b[i / 8] << 1) | (us > 99 ? 1 : 0);
  }
  if ((uint8_t)(b[0] + b[1] + b[2] + b[3]) != b[4]) return false;
  // Newer chips send tenths, and the sign in the top bit of the last byte.
  if (b[1] > 9 || (b[3] & 0x7F) > 9 || b[0] == 0 || b[0] > 100 || b[2] > 60) return false;
  out->rh_deci = (uint16_t)(b[0] * 10 + b[1]);
  out->temp_deci = (int16_t)(b[2] * 10 + (b[3] & 0x7F));
  if (b[3] & 0x80) out->temp_deci = (int16_t)-out->temp_deci;
  return out->rh_deci <= 1000;
}
