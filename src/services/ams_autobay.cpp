#include "ams_autobay.h"

#include <Arduino.h>
#include <string.h>

#include "hardware/psram_new.h"
#include "hardware/sd_logger.h"
#include "services/ams_autobay_rules.h"
#include "services/ams_slots.h"
#include "services/backend_api.h"

// The numbers the other workers run with, and for the same reasons.
#define AUTOBAY_STACK_BYTES  16384
#define AUTOBAY_PRIORITY     1
#define AUTOBAY_CORE         0
#define AUTOBAY_MIN_HEAP     60000
#define AUTOBAY_TIMEOUT_MS   4000
// Between two rounds. The printer reports a filled bay at once, so with two
// readings the answer stands about four seconds after the spool is in.
#define AUTOBAY_GAP_MS       2000
#define AUTOBAY_SLICE_MS     100
// A refused start (heap, task) is not tried again on every pass.
#define AUTOBAY_RETRY_MS     5000

namespace {

enum WorkerState : uint8_t { AW_IDLE = 0, AW_RUNNING };

// Everything the worker owns, in PSRAM, taken once and kept.
struct Work {
  AutoBayWatch   watch;
  AmsPrinterList printers;
  AmsBayPresence bays;
};

volatile WorkerState s_state  = AW_IDLE;
volatile bool        s_run    = false;
volatile bool        s_detect = false;
volatile bool        s_hit_ready = false;
bool                 s_started = false;  // this watch had its worker
bool                 s_ended   = true;   // the watch before is not cleared yet
unsigned long        s_try_ms = 0;
AutoBayHit           s_hit;
Work*                s_work   = nullptr;

// Returns true when the watch has its answer, or none can come any more.
bool readRound(Work& w) {
  if (w.printers.count == 0 &&
      (backendListPrinters(w.printers, AUTOBAY_TIMEOUT_MS) != 200)) {
    return false;
  }
  for (uint8_t i = 0; i < w.printers.count && s_run; i++) {
    const AmsPrinter& p = w.printers.p[i];
    if (!p.active) continue;
    const int code = backendGetAmsPresence(p.id, w.bays, AUTOBAY_TIMEOUT_MS);
    if (code != 200 || !w.bays.connected) {
      autoBayForget(w.watch, p.id);
      continue;
    }
    // Read once per reading: the loop can lift the flag in between.
    const bool detect = s_detect;
    const uint32_t now = millis();
    for (uint8_t b = 0; b < w.bays.count; b++) {
      autoBayFeed(w.watch, p.id, w.bays.bay[b].ams_id, w.bays.bay[b].tray_id,
                  w.bays.bay[b].exists, now, detect);
    }
    autoBayReadDone(w.watch, p.id);
  }

  const AutoBay* hit = nullptr;
  switch (autoBayVerdict(w.watch, &hit)) {
    case ABV_NONE:
      return false;
    case ABV_SEVERAL:
      logSD("AUTOBAY: several bays filled at once, left to the user");
      return true;
    case ABV_ONE:
      break;
  }
  s_hit = AutoBayHit{};
  s_hit.printer_id = hit->printer_id;
  s_hit.ams_id     = hit->ams_id;
  s_hit.tray_id    = hit->tray_id;
  if (w.printers.count > 1) {
    for (uint8_t i = 0; i < w.printers.count; i++) {
      if (w.printers.p[i].id != hit->printer_id) continue;
      strncpy(s_hit.printer, w.printers.p[i].name, sizeof(s_hit.printer) - 1);
    }
  }
  logSDf("AUTOBAY: printer %d bay %d/%d was filled", s_hit.printer_id,
         (int)s_hit.ams_id, (int)s_hit.tray_id);
  // Written before the flag says so, read the other way round by the loop.
  __sync_synchronize();
  s_hit_ready = true;
  return true;
}

void autoBayTask(void* arg) {
  (void)arg;
  while (s_run) {
    if (readRound(*s_work)) break;
    for (int i = 0; i < AUTOBAY_GAP_MS / AUTOBAY_SLICE_MS && s_run; i++) {
      vTaskDelay(pdMS_TO_TICKS(AUTOBAY_SLICE_MS));
    }
  }
  logSDf("[verbose] AUTOBAY: watch over, stack left %u",
         (unsigned)uxTaskGetStackHighWaterMark(NULL));
  __sync_synchronize();
  s_state = AW_IDLE;
  vTaskDelete(NULL);
}

void startWatch() {
  if (s_try_ms != 0 && millis() - s_try_ms < AUTOBAY_RETRY_MS) return;
  s_try_ms = millis();
  if (!s_work) s_work = psramNew<Work>();
  if (!s_work || ESP.getFreeHeap() < AUTOBAY_MIN_HEAP) {
    logSDf("AUTOBAY: not started, heap %u", (unsigned)ESP.getFreeHeap());
    return;
  }
  autoBayReset(s_work->watch);
  s_work->printers.count = 0;
  s_run   = true;
  s_state = AW_RUNNING;
  if (xTaskCreatePinnedToCore(autoBayTask, "autobay", AUTOBAY_STACK_BYTES, nullptr,
                              AUTOBAY_PRIORITY, nullptr, AUTOBAY_CORE) != pdPASS) {
    s_run   = false;
    s_state = AW_IDLE;
    logSD("AUTOBAY: task creation failed");
    return;
  }
  // One start per watch: a worker that ended by itself had its answer.
  s_started = true;
}

}  // namespace

void autoBayTick(bool want, bool detect) {
  if (!want) {
    s_run    = false;
    s_detect = false;
    s_ended  = true;
    return;
  }
  // The next spool can wait before the last worker is through its request.
  // Cleared only with that one gone, so its late finding is not taken for
  // this spool.
  if (s_ended) {
    if (s_state != AW_IDLE) return;
    s_hit_ready = false;
    s_started   = false;
    s_try_ms    = 0;
    s_ended     = false;
  }
  s_detect = detect;
  if (s_state != AW_IDLE || s_started) return;
  startWatch();
}

bool autoBayTake(AutoBayHit& out) {
  // s_run false: a watch that was called off, its finding is void.
  if (!s_run || !s_hit_ready) return false;
  __sync_synchronize();
  out = s_hit;
  s_hit_ready = false;
  return true;
}
