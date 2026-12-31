#pragma once

#include <stdint.h>

// An optional passive buzzer on D19: the scale's sounds (shared/tones.h), sent
// over the cable (wire.h). Without a buzzer nothing is heard and nothing else
// changes.
void buzzerBegin();
// id is a SoundId, volume a SoundVolume. Never blocks. While a sound plays,
// another one is dropped.
void buzzerPlay(uint8_t id, uint8_t volume);
