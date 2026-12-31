#include "buzzer.h"

#include <Arduino.h>
#include <esp_timer.h>

#include "bridge.h"
#include "tones.h"

#define BUZZER_PIN   19
#define BUZZER_BITS  10
// These small discs are loudest around 2 to 4 kHz: everything an octave up.
#define BUZZER_OCTAVE 2

// How long the line is high in each period, of 1024: the volume.
static const uint16_t DUTY[VOLUME_COUNT] = { 0, 20, 100, 512 };

static esp_timer_handle_t s_timer = nullptr;
static const ToneStep* s_steps = nullptr;
static size_t s_count = 0, s_at = 0;
static uint16_t s_duty = 0;
static volatile bool s_busy = false;

// On the timer's task, not in loop(): that one stands still while a label is
// printed, and a tone would go on for as long.
static void nextStep(void*) {
  if (s_at >= s_count) {
    ledcWrite(BUZZER_PIN, 0);
    s_busy = false;
    return;
  }
  const ToneStep& t = s_steps[s_at++];
  if (t.hz) ledcChangeFrequency(BUZZER_PIN, (uint32_t)t.hz * BUZZER_OCTAVE, BUZZER_BITS);
  ledcWrite(BUZZER_PIN, t.hz ? s_duty : 0);
  esp_timer_start_once(s_timer, t.ms * 1000ULL);
}

void buzzerBegin() {
  esp_timer_create_args_t a = {};
  a.callback = nextStep;
  a.name = "buzzer";
  // Low between sounds: no current through the buzzer.
  if (!ledcAttach(BUZZER_PIN, 2000, BUZZER_BITS) || esp_timer_create(&a, &s_timer) != ESP_OK) {
    s_timer = nullptr;
    logLine("Buzzer: no PWM channel");
    return;
  }
  ledcWrite(BUZZER_PIN, 0);
}

void buzzerPlay(uint8_t id, uint8_t volume) {
  if (!s_timer || s_busy || volume == VOLUME_OFF || volume >= VOLUME_COUNT) return;
  s_steps = toneSteps((SoundId)id, &s_count);
  if (!s_steps) return;
  s_at = 0;
  s_duty = DUTY[volume];
  s_busy = true;
  if (esp_timer_start_once(s_timer, 1) != ESP_OK) s_busy = false;
}
