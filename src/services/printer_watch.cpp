#include "printer_watch.h"

#include <Arduino.h>
#include <string.h>

#include "app/app_state.h"
#include "hardware/sd_logger.h"
#include "services/backend.h"
#include "services/backend_api.h"
#include "services/prefs_store.h"
#include "services/print_end_rules.h"

bool g_print_watch = true;

// Shared with the AMS view, which is where the printer is picked.
#define PW_NVS_PRINTER  "ams_printer"
#define PW_NVS_JOB      "pw_job"

static int           s_printer_id   = 0;
static unsigned long s_next_poll_ms = 0;
static bool          s_job_pending  = false;
static BbJob         s_job;
static BbPlug        s_plug;
static int           s_plug_printer = 0;   // which printer s_plug belongs to

// A planned switch-off, one per plug. Each keeps the printer and the plug it
// was asked for: the AMS view may step to another printer meanwhile, and its
// chip reads that printer's plug into s_plug. The wait used to follow, and
// switched the other printer off as soon as that one read cold, a paused
// print on it included, while the printer that had been asked about stayed on.
// In RAM only: after a restart the printer stays on.
struct OffWait {
  int           plug;         // 0: free
  int           printer;
  int           target;       // C
  int           temp;         // the last look while cooling, -1 unknown
  bool          after;        // the print has to end first, then it cools down
  PrintEndWait  end;
  unsigned long since_ms;
  unsigned long next_ms;
};
static OffWait       s_off[PW_OFF_MAX] = {};
static bool          s_after_failed    = false;

static bool          s_live_want    = false;
static unsigned long s_live_next_ms = 0;
static int           s_live_printer = 0;
static int           s_progress     = -1;
static bool          s_paused       = false;
static uint8_t       s_live_misses  = 0;
static unsigned long s_done_ms      = 0;     // when the print was seen finished, 0 not

static bool watchActive() {
  return backendIsBamBuddy() && wifi_ok;
}

// The stored choice when there is one; otherwise the first printer BamBuddy
// lists, which is also what the AMS view falls back to.
static int resolvePrinter() {
  const int stored = prefsGetInt(PW_NVS_PRINTER, 0);
  if (stored > 0) return stored;
  if (s_printer_id > 0) return s_printer_id;   // the fallback, already looked up
  AmsPrinterList list;
  if (backendListPrinters(list, 6000) == 200 && list.count > 0) return list.p[0].id;
  return 0;
}

const BbJob* printerWatchPendingJob() { return s_job_pending ? &s_job : nullptr; }

void printerWatchTakeJob() {
  if (!s_job_pending) return;
  s_job_pending = false;
  prefsPutInt(PW_NVS_JOB, s_job.id);
}

const BbPlug& printerWatchPlug() { return s_plug; }

int printerWatchRefreshPlug() {
  if (!watchActive()) return -1;
  // The AMS view may have switched printers a moment ago.
  const int want = resolvePrinter();
  if (want != s_printer_id) {
    s_printer_id = want;
    s_job_pending = false;
  }
  if (s_printer_id <= 0) return -1;
  BbPlug p;
  const int code = bbGetPrinterPlug(backendBaseUrl(), bambuddyApiKey(), s_printer_id, p);
  if (code == 200) {
    s_plug = p;
    s_plug_printer = s_printer_id;
  }
  return code;
}

static OffWait* offFind(int plug_id) {
  if (plug_id <= 0) return nullptr;
  for (OffWait& w : s_off)
    if (w.plug == plug_id) return &w;
  return nullptr;
}

static void offDrop(int plug_id) {
  if (OffWait* w = offFind(plug_id)) *w = OffWait{};
}

static const OffWait* offCooling() {
  for (const OffWait& w : s_off)
    if (w.plug && !w.after) return &w;
  return nullptr;
}

static int switchPlug(int plug_id, bool on) {
  const int code = bbSwitchPlug(backendBaseUrl(), bambuddyApiKey(), plug_id, on);
  logSDf("PrinterWatch: plug %d -> %s, HTTP %d", plug_id, on ? "ON" : "OFF", code);
  if (code == 200) {
    if (s_plug.id == plug_id) {
      s_plug.state_known = true;
      s_plug.on = on;
    }
    // Switched, either way: nothing left to wait for on that plug.
    offDrop(plug_id);
  }
  return code;
}

int printerWatchSwitch(bool on) {
  if (!s_plug.found || !s_plug.controllable) return -1;
  return switchPlug(s_plug.id, on);
}

static bool jobAskable(const BbJob& j) {
  if (j.id <= 0 || !j.finished || j.has_verdict) return false;
  // Ended, one way or the other. A job still printing has no completed_at,
  // but the status is checked as well in case a server sets both.
  return strcmp(j.status, "printing") != 0 && strcmp(j.status, "pending") != 0;
}

static void pollJob() {
  BbJob j;
  const int code = bbGetLastJob(backendBaseUrl(), bambuddyApiKey(), s_printer_id, j);
  if (code != 200 || j.id <= 0) return;
  // First look since the switch went on: take note, ask nothing.
  if (!prefsHasKey(PW_NVS_JOB)) {
    prefsPutInt(PW_NVS_JOB, j.id);
    logSDf("PrinterWatch: printer %d, newest job %d noted", s_printer_id, j.id);
    return;
  }
  if (j.id == prefsGetInt(PW_NVS_JOB, 0) || !jobAskable(j)) return;
  if (s_job_pending && s_job.id == j.id) return;
  s_job = j;
  s_job_pending = true;
  logSDf("PrinterWatch: job %d \"%s\" ended (%s), asking", j.id, j.name, j.status);
}

static void startCooling(OffWait& w) {
  w.after    = false;
  w.temp     = -1;
  w.since_ms = millis();
  w.next_ms  = 0;
  logSDf("PrinterWatch: switching plug %d off below %d C", w.plug, w.target);
}

static PwOffPlan planOff(bool after) {
  if (s_plug_printer != s_printer_id) printerWatchRefreshPlug();
  if (!s_plug.found || !s_plug.controllable) return PW_OFF_NONE;
  if (s_plug.auto_off) {
    logSD("PrinterWatch: BamBuddy's Auto Power Off is set, leaving it to BamBuddy");
    return PW_OFF_BAMBUDDY;
  }
  OffWait* w = offFind(s_plug.id);
  for (OffWait& f : s_off)
    if (!w && !f.plug) w = &f;
  if (!w) return PW_OFF_NONE;
  *w = OffWait{};
  w->plug    = s_plug.id;
  w->printer = s_plug_printer;
  w->target  = (s_plug.off_by_temp && s_plug.off_temp_c > 0) ? s_plug.off_temp_c
                                                             : PW_COOL_DEFAULT_C;
  w->after   = after;
  if (after) {
    s_after_failed = false;
    logSDf("PrinterWatch: plug %d goes off after the print on printer %d", w->plug, w->printer);
    return PW_OFF_WAITING;
  }
  startCooling(*w);
  printerWatchTick();
  return offFind(s_plug.id) ? PW_OFF_WAITING : PW_OFF_NOW;
}

PwOffPlan printerWatchPowerOffWhenCool()   { return planOff(false); }
PwOffPlan printerWatchPowerOffAfterPrint() { return planOff(true); }

bool printerWatchTakeAfterFailed() {
  const bool failed = s_after_failed;
  s_after_failed = false;
  return failed;
}

void printerWatchKeepOn() { offDrop(s_plug.id); }

PwOffPlanned printerWatchPlanned() {
  const OffWait* w = s_plug.found ? offFind(s_plug.id) : nullptr;
  return !w ? PW_PLANNED_NONE : w->after ? PW_PLANNED_AFTER : PW_PLANNED_COOLING;
}

bool printerWatchPrintingNow() {
  if (!watchActive() || s_plug_printer <= 0) return false;
  BbPrinterLive live;
  return bbGetPrinterLive(backendBaseUrl(), bambuddyApiKey(), s_plug_printer, live, 3000) == 200 &&
         live.connected && printStateActive(live.state);
}

bool printerWatchCooling() { return offCooling() != nullptr; }
int  printerWatchCoolingTemp()   { const OffWait* w = offCooling(); return w ? w->temp : -1; }
int  printerWatchCoolingTarget() { const OffWait* w = offCooling(); return w ? w->target : PW_COOL_DEFAULT_C; }

static void afterLook(OffWait& w, const BbPrinterLive& live) {
  switch (printEndLook(w.end, live.connected, live.state)) {
    case PE_DONE:
      logSDf("PrinterWatch: print on printer %d finished", w.printer);
      startCooling(w);
      break;
    case PE_FAILED:
      logSDf("PrinterWatch: print on printer %d failed, plug left on", w.printer);
      w = OffWait{};
      s_after_failed = true;
      break;
    default:
      break;
  }
}

static void coolLook(OffWait& w, const BbPrinterLive& live) {
  // A new print took over, or one is paused: leave the power alone.
  if (printStateActive(live.state)) {
    logSDf("PrinterWatch: printer %d is %s, cooldown switch-off dropped", w.printer, live.state);
    w = OffWait{};
    return;
  }
  // Only numbers BamBuddy has from the printer itself, the nozzle among them.
  // A bed reading alone switched a printer off whose nozzle nobody had read,
  // and a disconnected printer's are not current. The hour in offTick() still
  // ends the wait, with the plug left on.
  if (!live.connected || live.nozzle_c < 0) return;
  const float hot = live.nozzle_c > live.bed_c ? live.nozzle_c : live.bed_c;
  w.temp = (int)(hot + 0.5f);
  if (hot < (float)w.target) {
    logSDf("PrinterWatch: printer %d at %d C, below %d C, switching off", w.printer, w.temp,
           w.target);
    const int plug = w.plug;
    switchPlug(plug, false);
    offDrop(plug);
  }
}

// At most one printer per pass: every look blocks for a request.
static void offTick() {
  const unsigned long now = millis();
  for (OffWait& w : s_off) {
    if (!w.plug || (w.next_ms && (long)(now - w.next_ms) < 0)) continue;
    if (!w.after && now - w.since_ms > PW_COOL_TIMEOUT_MS) {
      logSD("PrinterWatch: printer did not cool down within an hour, plug left on");
      w = OffWait{};
      continue;
    }
    w.next_ms = (now + (w.after ? PW_AFTER_POLL_MS : PW_COOL_POLL_MS)) | 1;
    BbPrinterLive live;
    if (bbGetPrinterLive(backendBaseUrl(), bambuddyApiKey(), w.printer, live, 3000) != 200) return;
    if (w.after) afterLook(w, live);
    else         coolLook(w, live);
    return;
  }
}

static void liveForget() {
  s_progress = -1;
  s_paused = false;
  s_live_misses = 0;
  s_done_ms = 0;
}

void printerWatchWantProgress(bool want) {
  if (s_live_want && !want) liveForget();
  s_live_want = want;
}
int  printerWatchProgress() { return s_progress; }
bool printerWatchPaused()   { return s_paused; }

static void liveTick() {
  if (!s_live_want) return;
  const unsigned long now = millis();
  if (s_done_ms && now - s_done_ms > PW_DONE_SHOW_MS) liveForget();
  if (!s_live_next_ms) s_live_next_ms = now + PW_FIRST_POLL_MS;
  if ((long)(now - s_live_next_ms) < 0) return;
  s_live_next_ms = now + PW_LIVE_POLL_MS;

  const int printer = resolvePrinter();
  if (printer != s_live_printer) {
    s_live_printer = printer;
    liveForget();
  }
  if (printer <= 0) return;
  BbPrinterLive live;
  if (bbGetPrinterLive(backendBaseUrl(), bambuddyApiKey(), printer, live, 3000) != 200 ||
      !live.connected) {
    if (s_progress >= 0 && ++s_live_misses >= PW_LIVE_MISSES) liveForget();
    return;
  }
  s_live_misses = 0;
  if (printStateActive(live.state)) {
    s_progress = constrain(live.progress, 0, 100);
    s_paused = strncasecmp(live.state, "PAUSE", 5) == 0;
    s_done_ms = 0;
  } else if (s_progress >= 0 && strcasecmp(live.state, "FINISH") == 0) {
    if (!s_done_ms) s_done_ms = millis() | 1;
    s_progress = 100;
    s_paused = false;
  } else {
    liveForget();
  }
}

void printerWatchTick() {
  if (!watchActive()) return;
  liveTick();
  offTick();
  if (offCooling()) return;
  if (!g_print_watch) return;
  const unsigned long now = millis();
  // The first look waits for the network and the backend to settle, like
  // the AMS presence check.
  if (!s_next_poll_ms) s_next_poll_ms = now + PW_FIRST_POLL_MS;
  if ((long)(now - s_next_poll_ms) < 0) return;
  s_next_poll_ms = now + PW_POLL_MS;

  // The AMS view may have switched printers since the last look.
  const int want = resolvePrinter();
  if (want != s_printer_id) {
    s_printer_id = want;
    s_job_pending = false;
    s_plug = BbPlug{};
    s_plug_printer = 0;
  }
  if (s_printer_id <= 0) return;
  pollJob();
}
