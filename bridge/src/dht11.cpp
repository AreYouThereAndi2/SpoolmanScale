#include "dht11.h"

#include <Arduino.h>
#include <esp_timer.h>

#include "bridge.h"

#define DHT_PIN       4          // D4 on the DevKit, beside RX2 and TX2
#define DHT_EVERY_MS  30000UL
#define DHT_START_MS  20         // the start signal, at least 18 ms low
#define DHT_ANSWER_MS 10         // the whole answer takes about 5 ms
#define DHT_STALE_MS  (5UL * 60 * 1000)

enum DhtPhase : uint8_t { DHT_IDLE, DHT_START, DHT_ANSWER };

static DhtPhase s_phase = DHT_IDLE;
static uint32_t s_t0 = 0;
static bool     s_have = false;
static uint32_t s_goodAt = 0;
static Dht11Reading s_reading = {};

static volatile int s_count = 0;
static uint32_t s_edge[DHT11_EDGES + 1];

static void IRAM_ATTR onFall() {
  const int n = s_count;
  if (n > DHT11_EDGES) return;
  s_edge[n] = (uint32_t)esp_timer_get_time();
  s_count = n + 1;
}

void dht11Begin() {
  // Open drain: HIGH lets go of the line, and the pin can be read all along.
  pinMode(DHT_PIN, INPUT_PULLUP | OUTPUT_OPEN_DRAIN);
  digitalWrite(DHT_PIN, HIGH);
}

void dht11Loop() {
  const uint32_t now = millis();
  switch (s_phase) {
    case DHT_IDLE:
      // The sensor wants a second after power-up.
      if (s_t0 ? now - s_t0 < DHT_EVERY_MS : now < 2000) return;
      digitalWrite(DHT_PIN, LOW);
      s_t0 = now;
      s_phase = DHT_START;
      return;
    case DHT_START:
      if (now - s_t0 < DHT_START_MS) return;
      s_count = 0;
      digitalWrite(DHT_PIN, HIGH);
      attachInterrupt(DHT_PIN, onFall, FALLING);
      s_t0 = now;
      s_phase = DHT_ANSWER;
      return;
    case DHT_ANSWER: {
      if (now - s_t0 < DHT_ANSWER_MS) return;
      detachInterrupt(DHT_PIN);
      s_phase = DHT_IDLE;
      Dht11Reading r;
      // The radio can delay an edge; the checksum catches it and the next
      // round is half a minute away.
      if (dht11Decode(s_edge, s_count, &r)) {
        if (!s_have) logLine("DHT11: %d.%d C, %u %%", r.temp_deci / 10, abs(r.temp_deci % 10), r.rh_deci / 10);
        s_reading = r;
        s_have = true;
        s_goodAt = now;
      } else if (s_have && now - s_goodAt > DHT_STALE_MS) {
        s_have = false;
        logLine("DHT11: no answer any more");
      }
      return;
    }
  }
}

bool dht11Latest(Dht11Reading* out) {
  if (!s_have) return false;
  *out = s_reading;
  return true;
}
