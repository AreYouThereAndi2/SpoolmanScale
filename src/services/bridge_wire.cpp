#include "services/bridge_wire.h"

#include <Arduino.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <stdio.h>
#include <string.h>

#include "hardware/barcode_scanner.h"
#include "hardware/climate_sensor.h"
#include "hardware/pins.h"
#include "hardware/sd_logger.h"
#include "wire_frame.h"

// Longer than a print: the bridge says nothing while it feeds the printer.
#define BW_QUIET_MS       45000UL
// How long another task's request may hold the port.
#define BW_LOCK_MS        40000UL
// The bridge answers at once unless a print or its web server holds it.
#define BW_FIRST_WAIT_MS  8000UL
// A frame without an answer goes out again after this long. Longer than the
// bridge takes for a piece of a print, or repeats would pile up there.
#define BW_REPEAT_MS      2000UL
// A sound later than this no longer belongs to what is on the display.
#define BW_SOUND_LATE_MS  1000UL

static HardwareSerial& s_uart = Serial2;
static bool s_open = false;
static SemaphoreHandle_t s_lock = nullptr;
static WireParser s_in;
static uint8_t s_out[WIRE_PAYLOAD_MAX + WIRE_OVERHEAD];
static uint8_t s_seq = 0;

static volatile bool s_up = false;
static volatile uint32_t s_heard_ms = 0;
static WireHello s_hello{};
static volatile bool s_hello_new = false;

static uint8_t s_light[3] = { LIGHT_OFF, 0, 0 };
static bool s_light_new = true;
static uint32_t s_light_ms = 0;

static uint8_t s_sound[2] = { 0, 0 };   // id 0: none waiting
static uint32_t s_sound_ms = 0;

bool bridgeWireUp() { return s_up; }
const char* bridgeWireVersion() { return s_up ? s_hello.version : ""; }

void bridgeWireLight(uint8_t state, uint8_t level, uint8_t percent) {
  if (s_light[0] == state && s_light[1] == level && s_light[2] == percent) return;
  s_light[0] = state;
  s_light[1] = level;
  s_light[2] = percent;
  s_light_new = true;
}

void bridgeWireSound(uint8_t id, uint8_t volume) {
  s_sound[0] = id;
  s_sound[1] = volume;
  s_sound_ms = millis();
}

static void sendFrame(uint8_t type, uint8_t seq, const void* data, size_t len) {
  const size_t n = wireEncode(type, seq, data, len, s_out);
  if (n) s_uart.write(s_out, n);
}

// Reads what has arrived, up to one frame that is not a hello. Under s_lock.
static WireFeed readFrame() {
  while (s_uart.available() > 0) {
    const WireFeed f = s_in.feed((uint8_t)s_uart.read(), millis());
    if (f == WIRE_MORE) continue;
    if (f == WIRE_FRAME && s_in.type == WIRE_HELLO) {
      if (wireHelloUnpack(s_in.payload, s_in.len, &s_hello)) {
        s_heard_ms = millis();
        s_hello_new = true;
      }
      continue;
    }
    if (f == WIRE_FRAME) s_heard_ms = millis();
    return f;
  }
  return WIRE_MORE;
}

static bool scannerHasPins() {
  if (!g_scanner_enabled) return false;
  for (const int8_t p : { g_scanner_rx_pin, g_scanner_tx_pin })
    if (p == hw_pins::UART0_TX || p == hw_pins::UART0_RX) return true;
  return false;
}

static void openPort() {
  if (!s_lock) s_lock = xSemaphoreCreateMutex();
  if (!s_lock) return;
  s_uart.setRxBufferSize(1100);
  s_uart.begin(WIRE_BAUD, SERIAL_8N1, hw_pins::UART0_RX, hw_pins::UART0_TX);
  s_open = true;
}

void bridgeWireLoop() {
  if (scannerHasPins() == s_open) {
    if (!s_open) return openPort();
    // The scanner is set to these pins and has opened them already: the port
    // is let go without touching what is on them now.
    if (xSemaphoreTake(s_lock, 0) != pdTRUE) return;
    s_uart.end();
    s_open = false;
    s_up = false;
    xSemaphoreGive(s_lock);
    scannerReopen();
    return;
  }
  if (!s_open || xSemaphoreTake(s_lock, 0) != pdTRUE) return;
  while (readFrame() != WIRE_MORE) {}   // answers nobody waits for any more
  const uint32_t now = millis();
  if (s_hello_new) {
    s_hello_new = false;
    if (!s_up) logSDf("Bridge: on the cable, v%s", s_hello.version);
    s_up = true;
    if (s_hello.climate) climateSensorFromBridge(s_hello.temp_deci / 10.0f, s_hello.rh_deci / 10.0f);
  } else if (s_up && now - s_heard_ms > BW_QUIET_MS) {
    s_up = false;
    logSD("Bridge: nothing on the cable any more");
  }
  // Only to a bridge that is there: what else may sit on the socket gets
  // nothing from us.
  if (s_up && (s_light_new || now - s_light_ms >= WIRE_HELLO_MS)) {
    s_light_new = false;
    s_light_ms = now;
    sendFrame(WIRE_LIGHT, 0, s_light, sizeof(s_light));
  }
  if (s_sound[0]) {
    if (s_up && now - s_sound_ms < BW_SOUND_LATE_MS) sendFrame(WIRE_SOUND, 0, s_sound, sizeof(s_sound));
    s_sound[0] = 0;
  }
  xSemaphoreGive(s_lock);
}

// Sends a frame until the bridge has taken it.
static bool sendAcked(uint8_t type, const void* data, size_t len, uint32_t wait_ms,
                      BleProgressFn progress) {
  const uint8_t seq = ++s_seq;
  const uint32_t t0 = millis();
  uint32_t out_ms = t0;
  sendFrame(type, seq, data, len);
  while (millis() - t0 < wait_ms) {
    const WireFeed f = readFrame();
    if (f == WIRE_FRAME && s_in.type == WIRE_ACK && s_in.seq == seq) return true;
    const bool damaged = f == WIRE_DAMAGED || (f == WIRE_FRAME && s_in.type == WIRE_NAK);
    if (damaged || millis() - out_ms > BW_REPEAT_MS) {
      out_ms = millis();
      sendFrame(type, seq, data, len);
    }
    if (f == WIRE_MORE) {
      delay(1);
      if (progress) progress();
    }
  }
  return false;
}

// The answer: R, then D until E. Each is acknowledged, a repeat only that.
static int readAnswer(uint32_t wait_ms, char* out, size_t out_n, BleProgressFn progress) {
  int code = 0;
  int last = -1;
  size_t got = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < wait_ms) {
    const WireFeed f = readFrame();
    if (f == WIRE_DAMAGED) sendFrame(WIRE_NAK, 0, nullptr, 0);
    if (f == WIRE_MORE) {
      delay(1);
      if (progress) progress();
    }
    if (f != WIRE_FRAME) continue;
    const uint8_t type = s_in.type;
    if (type != WIRE_REPLY && type != WIRE_DATA && type != WIRE_END) continue;
    sendFrame(WIRE_ACK, s_in.seq, nullptr, 0);
    if (s_in.seq == last) continue;
    last = s_in.seq;
    if (type == WIRE_REPLY && s_in.len >= 2) {
      code = s_in.payload[0] | s_in.payload[1] << 8;
      // The rest follows at once.
      t0 = millis();
      wait_ms = BW_FIRST_WAIT_MS;
    } else if (type == WIRE_DATA && code) {
      for (size_t i = 0; i < s_in.len && out && got + 1 < out_n; i++) out[got++] = (char)s_in.payload[i];
    } else if (type == WIRE_END && code) {
      if (out && out_n) out[got] = '\0';
      return code;
    }
  }
  if (out && out_n) out[got] = '\0';
  return BRIDGE_WIRE_NO_ANSWER;
}

static int locked(const char* method, const char* path, const char* headers,
                  const uint8_t* body, size_t len, uint32_t wait_ms, char* out, size_t out_n,
                  volatile size_t* sent, BleProgressFn progress) {
  char head[WIRE_PAYLOAD_MAX];
  uint32_t id = esp_random() | 1;   // never 0, which the bridge starts with
  memcpy(head, &id, sizeof(id));
  const int n = snprintf(head + 4, sizeof(head) - 4, "%s %s\n%u\n%s", method, path, (unsigned)len,
                         headers ? headers : "");
  if (n <= 0 || n >= (int)sizeof(head) - 4) return BRIDGE_WIRE_NOT_SENT;
  const uint32_t first = wait_ms > BW_FIRST_WAIT_MS ? wait_ms : BW_FIRST_WAIT_MS;
  if (!sendAcked(WIRE_REQUEST, head, 4 + n, first, progress)) return BRIDGE_WIRE_NOT_SENT;
  for (size_t at = 0; at < len;) {
    const size_t piece = len - at < WIRE_PAYLOAD_MAX ? len - at : WIRE_PAYLOAD_MAX;
    if (!sendAcked(WIRE_DATA, body + at, piece, wait_ms, progress)) return BRIDGE_WIRE_BROKE_OFF;
    at += piece;
    if (sent) *sent = at;
  }
  return readAnswer(wait_ms, out, out_n, progress);
}

int bridgeWireRequest(const char* method, const char* path, const char* headers,
                      const uint8_t* body, size_t len, uint32_t wait_ms,
                      char* out, size_t out_n, volatile size_t* sent, BleProgressFn progress) {
  if (out && out_n) out[0] = '\0';
  if (!s_up || xSemaphoreTake(s_lock, pdMS_TO_TICKS(BW_LOCK_MS)) != pdTRUE) return BRIDGE_WIRE_NOT_SENT;
  const uint32_t t0 = millis();
  const int code = s_open ? locked(method, path, headers, body, len, wait_ms, out, out_n, sent, progress)
                          : BRIDGE_WIRE_NOT_SENT;
  // Silence says the cable is gone: the next request need not wait for it.
  // A hello brings it back.
  if (code == BRIDGE_WIRE_NOT_SENT) s_up = false;
  xSemaphoreGive(s_lock);
  logSDf("Bridge: %s %s over the cable, %u bytes -> %d in %lu ms", method, path, (unsigned)len, code,
         (unsigned long)(millis() - t0));
  return code;
}
