#pragma once

#include <stddef.h>
#include <stdint.h>

// The scale's four sounds. The scale plays them on its own speaker
// (src/hardware/speaker.h) and sends their number to the print bridge, which
// plays them on a passive buzzer (bridge/src/buzzer.h). The numbers go over
// the cable: add new ones at the end. WAKE is silent and never sent. No
// Arduino in here, so the host tests can run it.

enum SoundId : uint8_t { SOUND_NONE = 0, SOUND_WAKE, SOUND_TAG, SOUND_GOOD, SOUND_WARN, SOUND_BAD, SOUND_COUNT };

enum SoundVolume : uint8_t { VOLUME_OFF = 0, VOLUME_QUIET, VOLUME_NORMAL, VOLUME_LOUD, VOLUME_COUNT };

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
