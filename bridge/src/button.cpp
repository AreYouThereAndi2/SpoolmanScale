#include "button.h"

#include <Arduino.h>

#include "auth.h"
#include "bridge.h"
#include "keys.h"

#define BTN_PIN      0       // BOOT, low while pressed
#define LED_PIN      2       // on-board LED of the DevKit, high = on
#define DEBOUNCE_MS  50
#define HOLD_MS      10000UL
#define BLINK_MS     100
#define DONE_MS      2000

enum BtnState : uint8_t { BTN_IDLE, BTN_HOLD, BTN_DONE };

static BtnState s_state = BTN_IDLE;
static bool     s_raw = false;       // pressed, as last read
static uint32_t s_rawSince = 0;      // when s_raw last changed
static uint32_t s_t0 = 0;            // HOLD: since; DONE: when reset
static uint32_t s_blink = 0;
static bool     s_led = false;

static void led(bool on) {
  s_led = on;
  digitalWrite(LED_PIN, on ? HIGH : LOW);
}

void buttonBegin() {
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  led(false);
  s_raw = digitalRead(BTN_PIN) == LOW;
  s_rawSince = millis();
}

void buttonLoop() {
  const uint32_t now = millis();
  if (s_state == BTN_DONE) {
    if (now - s_t0 >= DONE_MS) {
      logLine("BOOT button: restarting");
      Serial.flush();
      ESP.restart();
    }
    return;
  }
  const bool raw = digitalRead(BTN_PIN) == LOW;
  if (raw != s_raw) {
    s_raw = raw;
    s_rawSince = now;
  }
  // Debounced: the level has held for DEBOUNCE_MS.
  const bool stable = now - s_rawSince >= DEBOUNCE_MS;
  if (s_state == BTN_IDLE) {
    if (s_raw && stable) {
      s_state = BTN_HOLD;
      s_t0 = s_rawSince;
      s_blink = now;
      led(true);
      logLine("BOOT button: held, keys and password go in %lu s", (unsigned long)(HOLD_MS / 1000));
    }
    return;
  }
  // BTN_HOLD
  if (!s_raw && stable) {
    s_state = BTN_IDLE;
    led(false);
    logLine("BOOT button: let go after %lu ms, nothing changed", (unsigned long)(s_rawSince - s_t0));
    return;
  }
  if (now - s_t0 >= HOLD_MS) {
    s_state = BTN_DONE;
    s_t0 = now;
    led(true);
    logLine("BOOT button: held 10 s, deleting all API keys and the admin password");
    keysDeleteAll();
    authClearPassword();
    logLine("BOOT button: done, WLAN, printer, rolls and settings kept");
    return;
  }
  if (now - s_blink >= BLINK_MS) {
    s_blink = now;
    led(!s_led);
  }
}
