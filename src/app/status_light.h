#pragma once

#include <stdint.h>

// The status light: LEDs on a print bridge on the cable
// (services/bridge_wire.h).
//   blue   a known spool lies on the scale
//   amber  a tag nobody knows, or a warning
//   green  saved          red  something failed
//   violet a label prints (the bridge shows that by itself)
// With none of these, the four LEDs are a bar for the 3D print (BamBuddy only,
// services/printer_watch.h), turquoise, or amber while it is paused. Dark
// otherwise; the colours go out once the display has dimmed, the bar does not.
//
// The same events make a sound on the board's speaker (hardware/speaker.h),
// with or without a bridge.

enum StatusLightLevel : uint8_t { LIGHT_LEVEL_OFF = 0, LIGHT_LEVEL_DIM, LIGHT_LEVEL_BRIGHT, LIGHT_LEVEL_COUNT };

StatusLightLevel statusLightLevel();                 // NVS "light", default dim
void statusLightSetLevel(StatusLightLevel level);
// A few seconds of green, amber or red, and its sound, for a message on the
// status line, by the colour of its text.
void statusLightMessage(uint32_t text_color);
// From the loop, every pass.
void statusLightLoop();
