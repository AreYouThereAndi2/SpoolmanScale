#include "light.h"

#include <Arduino.h>

#include "bridge.h"
#include "wire_frame.h"

#define LIGHT_PIN  18
// More than are wired does no harm: the data runs out at the last one.
#define LIGHT_LEDS 3
// 1.25 us a bit, in ticks of 0.1 us.
#define LIGHT_HZ   10000000

static bool    s_ok = false;
static uint8_t s_state = LIGHT_OFF, s_level = 0;
static bool    s_printing = false;
static uint32_t s_shown = UINT32_MAX;

static uint8_t scaled(uint8_t c) { return (uint8_t)((uint16_t)c * s_level / 255); }

static void show() {
  uint8_t r = 0, g = 0, b = 0;
  if (s_printing) { r = 150; b = 255; }
  else switch (s_state) {
    case LIGHT_TAG:     b = 255; g = 40; break;
    case LIGHT_UNKNOWN: r = 255; g = 110; break;
    case LIGHT_GOOD:    g = 255; break;
    case LIGHT_BAD:     r = 255; break;
    default: break;
  }
  const uint32_t grb = (uint32_t)scaled(g) << 16 | (uint32_t)scaled(r) << 8 | scaled(b);
  if (!s_ok || grb == s_shown) return;
  s_shown = grb;
  static rmt_data_t bits[LIGHT_LEDS * 24];
  for (int i = 0; i < LIGHT_LEDS * 24; i++) {
    const bool one = grb >> (23 - i % 24) & 1;
    bits[i].level0 = 1;
    bits[i].duration0 = one ? 8 : 4;
    bits[i].level1 = 0;
    bits[i].duration1 = one ? 4 : 8;
  }
  rmtWrite(LIGHT_PIN, bits, LIGHT_LEDS * 24, 20);
}

void lightBegin() {
  s_ok = rmtInit(LIGHT_PIN, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, LIGHT_HZ);
  if (!s_ok) logLine("Light: no RMT channel");
  show();
}

void lightSet(uint8_t state, uint8_t level) {
  s_state = state;
  s_level = level;
  show();
}

void lightPrinting(bool on) {
  s_printing = on;
  show();
}
