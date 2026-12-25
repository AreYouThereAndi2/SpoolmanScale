#include "light.h"

#include <Arduino.h>

#include "bridge.h"
#include "wire_frame.h"

#define LIGHT_PIN  18
// 1.25 us a bit, in ticks of 0.1 us.
#define LIGHT_HZ   10000000

static bool    s_ok = false;
static uint8_t s_state = LIGHT_OFF, s_level = 0, s_percent = 0;
static bool    s_printing = false;
static uint32_t s_shown[LIGHT_LEDS];
static bool    s_any_shown = false;

static uint32_t scaled(uint8_t c, uint8_t level) { return (uint32_t)c * level / 255; }

static void show() {
  uint8_t r = 0, g = 0, b = 0;
  const bool bar = !s_printing && (s_state == LIGHT_JOB || s_state == LIGHT_JOB_HELD);
  if (s_printing) { r = 150; b = 255; }
  else switch (s_state) {
    case LIGHT_TAG:      b = 255; g = 40; break;
    case LIGHT_JOB_HELD:
    case LIGHT_UNKNOWN:  r = 255; g = 110; break;
    case LIGHT_GOOD:     g = 255; break;
    case LIGHT_BAD:      r = 255; break;
    case LIGHT_JOB:      g = 255; b = 120; break;
    default: break;
  }
  uint32_t grb[LIGHT_LEDS];
  for (int i = 0; i < LIGHT_LEDS; i++) {
    const uint8_t level = bar ? lightBarLevel(i, s_percent, s_level) : s_level;
    grb[i] = scaled(g, level) << 16 | scaled(r, level) << 8 | scaled(b, level);
  }
  if (!s_ok || (s_any_shown && memcmp(grb, s_shown, sizeof(grb)) == 0)) return;
  memcpy(s_shown, grb, sizeof(grb));
  s_any_shown = true;
  // Fewer LEDs than this on the wire do no harm: the rest runs out at the last.
  static rmt_data_t bits[LIGHT_LEDS * 24];
  for (int i = 0; i < LIGHT_LEDS * 24; i++) {
    const bool one = grb[i / 24] >> (23 - i % 24) & 1;
    bits[i].level0 = 1;
    bits[i].duration0 = one ? 8 : 4;
    bits[i].level1 = 0;
    bits[i].duration1 = one ? 4 : 8;
  }
  rmtWrite(LIGHT_PIN, bits, LIGHT_LEDS * 24, 20);
}

void lightBegin() {
  // Two blocks hold all 96 bits, so nothing has to be refilled on the way.
  s_ok = rmtInit(LIGHT_PIN, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, LIGHT_HZ);
  if (!s_ok) logLine("Light: no RMT channel");
  show();
}

void lightSet(uint8_t state, uint8_t level, uint8_t percent) {
  s_state = state;
  s_level = level;
  s_percent = percent;
  show();
}

void lightPrinting(bool on) {
  s_printing = on;
  show();
}
