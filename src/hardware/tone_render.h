#pragma once

#include <math.h>
#include <stddef.h>
#include <stdint.h>

// The scale's four sounds as samples, and a silent one that wakes the
// amplifier (speakerBegin()). No Arduino in here, so the host test
// (test/test_tone_render.py) can run it.

enum SoundId : uint8_t { SOUND_NONE = 0, SOUND_WAKE, SOUND_TAG, SOUND_GOOD, SOUND_WARN, SOUND_BAD, SOUND_COUNT };

#define TONE_RATE        16000
#define TONE_LEAD_MS     20     // the amplifier wakes up with the clock
#define TONE_FADE_MS     6      // without it every tone starts and ends with a click
#define TONE_MAX_MS      360
#define TONE_MAX_SAMPLES (TONE_RATE / 1000 * TONE_MAX_MS)

struct ToneStep { uint16_t hz; uint16_t ms; };   // 0 Hz is a pause

static inline const ToneStep* toneSteps(SoundId id, size_t* count) {
  static const ToneStep WAKE[] = { { 0, 100 } };
  static const ToneStep TAG[]  = { { 1760, 60 } };
  static const ToneStep GOOD[] = { { 1319, 80 }, { 1976, 120 } };
  static const ToneStep WARN[] = { { 1047, 90 }, { 0, 50 }, { 1047, 90 } };
  static const ToneStep BAD[]  = { { 880, 130 }, { 622, 200 } };
  switch (id) {
    case SOUND_WAKE: *count = 1; return WAKE;
    case SOUND_TAG:  *count = 1; return TAG;
    case SOUND_GOOD: *count = 2; return GOOD;
    case SOUND_WARN: *count = 3; return WARN;
    case SOUND_BAD:  *count = 2; return BAD;
    default:         *count = 0; return nullptr;
  }
}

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
