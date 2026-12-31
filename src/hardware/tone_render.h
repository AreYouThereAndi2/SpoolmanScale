#pragma once

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "tones.h"

// The scale's sounds (shared/tones.h) as samples; the silent one wakes the
// amplifier (speakerBegin()). No Arduino in here, so the host test
// (test/test_tone_render.py) can run it.

#define TONE_RATE        16000
#define TONE_LEAD_MS     20     // the amplifier wakes up with the clock
#define TONE_FADE_MS     6      // without it every tone starts and ends with a click
#define TONE_MAX_MS      360
#define TONE_MAX_SAMPLES (TONE_RATE / 1000 * TONE_MAX_MS)

// Fills out with the sound at this peak and returns the number of samples,
// 0 when there is none or it does not fit.
static inline size_t toneRender(SoundId id, int16_t peak, int16_t* out, size_t room) {
  size_t steps = 0;
  const ToneStep* s = toneSteps(id, &steps);
  if (!s) return 0;
  size_t total = TONE_RATE / 1000 * TONE_LEAD_MS;
  for (size_t i = 0; i < steps; i++) total += (size_t)TONE_RATE / 1000 * s[i].ms;
  if (total > room) return 0;
  size_t at = 0;
  while (at < (size_t)TONE_RATE / 1000 * TONE_LEAD_MS) out[at++] = 0;
  const int fade = TONE_RATE / 1000 * TONE_FADE_MS;
  for (size_t i = 0; i < steps; i++) {
    const int n = TONE_RATE / 1000 * s[i].ms;
    for (int k = 0; k < n; k++) {
      const int edge = k < n - 1 - k ? k : n - 1 - k;
      const float gain = edge < fade ? (float)edge / fade : 1.0f;
      out[at++] = s[i].hz ? (int16_t)(peak * gain * sinf(6.2831853f * s[i].hz * k / TONE_RATE)) : 0;
    }
  }
  return at;
}
