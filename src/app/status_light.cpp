#include "app/status_light.h"

#include <Arduino.h>

#include "app/app_state.h"
#include "hardware/display_power.h"
#include "services/bridge_wire.h"
#include "services/prefs_store.h"
#include "ui/spoolman_lookup.h"
#include "ui/theme.h"
#include "wire_frame.h"

#define LIGHT_MESSAGE_MS 4000UL

// Of 255 per channel. Three LEDs at "bright" take about 15 mA in one colour.
static const uint8_t LEVELS[LIGHT_LEVEL_COUNT] = { 0, 24, 90 };

static int8_t s_level = -1;
static uint8_t s_message = LIGHT_OFF;
static uint32_t s_message_ms = 0;

StatusLightLevel statusLightLevel() {
  if (s_level < 0) {
    const int v = prefsGetInt("light", LIGHT_LEVEL_DIM);
    s_level = v >= 0 && v < LIGHT_LEVEL_COUNT ? v : LIGHT_LEVEL_DIM;
  }
  return (StatusLightLevel)s_level;
}

void statusLightSetLevel(StatusLightLevel level) {
  if (level >= LIGHT_LEVEL_COUNT) return;
  s_level = level;
  prefsPutInt("light", level);
}

void statusLightMessage(uint32_t text_color) {
  if (text_color == UI_COL_GOOD)          s_message = LIGHT_GOOD;
  else if (text_color == UI_COL_BAD_TEXT) s_message = LIGHT_BAD;
  else if (text_color == UI_COL_WARN)     s_message = LIGHT_UNKNOWN;
  else return;
  s_message_ms = millis();
}

void statusLightLoop() {
  if (s_message != LIGHT_OFF && millis() - s_message_ms > LIGHT_MESSAGE_MS) s_message = LIGHT_OFF;
  uint8_t state = s_message;
  if (state == LIGHT_OFF && tag_present && !lookupPending() && !displayIdleFor(0))
    state = sm_found ? LIGHT_TAG : LIGHT_UNKNOWN;
  bridgeWireLight(state, LEVELS[statusLightLevel()]);
}
