#pragma once

#include <stdint.h>

// The status light: WS2812B LEDs in a row on D18, all in one colour. The
// scale says what it shows (wire.h); a running print shows violet.
void lightBegin();
// state is a WireLight, level the brightness of a channel at its fullest.
void lightSet(uint8_t state, uint8_t level);
void lightPrinting(bool on);
