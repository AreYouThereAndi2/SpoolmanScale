#include "app/status_light.h"

#include <Arduino.h>

#include "app/app_state.h"
#include "hardware/display_power.h"
#include "hardware/speaker.h"
#include "services/bridge_wire.h"
#include "services/prefs_store.h"
#include "services/printer_watch.h"
#include "ui/spoolman_lookup.h"
#include "ui/theme.h"
#include "wire_frame.h"

#define LIGHT_MESSAGE_MS 4000UL
// A tag that drops out for less than this was not lifted off.
#define TAG_GONE_MS      3000UL

// Of 255 per channel. Four LEDs at "bright" take about 20 mA in one colour.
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
  if (text_color == UI_COL_GOOD)          { s_message = LIGHT_GOOD;    speakerPlay(SOUND_GOOD); }
  else if (text_color == UI_COL_BAD_TEXT) { s_message = LIGHT_BAD;     speakerPlay(SOUND_BAD); }
  else if (text_color == UI_COL_WARN)     { s_message = LIGHT_UNKNOWN; speakerPlay(SOUND_WARN); }
  else return;
  s_message_ms = millis();
}

// One sound per tag put on the scale, known or unknown, once the backend has
// answered for this very tag. Without a backend there is none.
static void tagSound() {
  static char told[sizeof(g_tag.uid_str)] = "";
  static uint32_t seen_ms = 0;
  if (!tag_present) {
    if (told[0] && millis() - seen_ms > TAG_GONE_MS) told[0] = '\0';
    return;
  }
  seen_ms = millis();
  if (!g_tag.uid_str[0] || strcmp(told, g_tag.uid_str) == 0) return;
  if (lookupPending() || strcmp(spoolman_queried_uid, g_tag.uid_str) != 0) return;
  speakerPlay(sm_found ? SOUND_TAG : SOUND_WARN);
  snprintf(told, sizeof(told), "%s", g_tag.uid_str);
}

void statusLightLoop() {
  if (s_message != LIGHT_OFF && millis() - s_message_ms > LIGHT_MESSAGE_MS) s_message = LIGHT_OFF;
  uint8_t state = s_message;
  if (state == LIGHT_OFF && tag_present && !lookupPending() && !displayIdleFor(0))
    state = sm_found ? LIGHT_TAG : LIGHT_UNKNOWN;
  // The bar stays on with the display dimmed: that is when it is looked at.
  printerWatchWantProgress(bridgeWireUp() && statusLightLevel() != LIGHT_LEVEL_OFF);
  uint8_t percent = 0;
  if (state == LIGHT_OFF && printerWatchProgress() >= 0) {
    state = printerWatchPaused() ? LIGHT_JOB_HELD : LIGHT_JOB;
    percent = (uint8_t)printerWatchProgress();
  }
  bridgeWireLight(state, LEVELS[statusLightLevel()], percent);
  tagSound();
  const SoundId sound = speakerLoop();
  if (sound > SOUND_WAKE) bridgeWireSound(sound, speakerVolume());
}
