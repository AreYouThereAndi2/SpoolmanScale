#pragma once

#include <stdint.h>

// The status light: WS2812B LEDs in a row on D18, all in one colour; for a 3D
// print they are a bar of four quarters. The scale says what it shows (wire.h);
// a label being printed shows violet.
void lightBegin();
// state is a WireLight, level the brightness of a channel at its fullest,
// percent how far the 3D print is.
void lightSet(uint8_t state, uint8_t level, uint8_t percent = 0);
void lightPrinting(bool on);
