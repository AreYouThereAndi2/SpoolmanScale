#pragma once

#include <stdint.h>

#include "hardware/tone_render.h"

// Short tones on the board's own speaker connector ("SPK", an I2S amplifier).
// Without a speaker nothing is heard and nothing else changes.

enum SoundVolume : uint8_t { VOLUME_OFF = 0, VOLUME_QUIET, VOLUME_NORMAL, VOLUME_LOUD, VOLUME_COUNT };

// As early in the boot as possible. Two of the amplifier's pins come out of
// reset as the I2S clock, and it hisses until they are driven low. It also
// cracks at its first clock after a boot, so a silent sound is played first.
// Both were found and measured by the original project (its hardware/sound.h).
void speakerBegin();
// Keeps the pins low through deep sleep.
void speakerPrepareDeepSleep();

SoundVolume speakerVolume();             // NVS "sound", default normal
void speakerSetVolume(SoundVolume v);

// Asks for a sound; speakerLoop() plays it. Never blocks. Of several waiting
// ones the more urgent wins (the order of SoundId).
void speakerPlay(SoundId id);
// From the loop, every pass.
void speakerLoop();
