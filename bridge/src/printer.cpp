#include "printer.h"

#include "bridge.h"
#include "light.h"

// BluetoothSerial is marked [[deprecated]] in Arduino core 3.x ("won't be
// supported in version 4.0.0 by default"). It is still the only Arduino API
// for an SPP master and works on 3.3.12, which is what this bridge is for.
// The warning is silenced for this file only, the one place that uses it.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <BluetoothSerial.h>

// How long the link stays up after a job. Long enough for a batch of labels
// sent one by one, short enough that the printer can go back to sleep.
#define LINK_IDLE_MS    60000
// Longest time without progress while a job is written.
#define JOB_TIMEOUT_MS  30000
// Bytes per write() call. BluetoothSerial copies every call into a heap
// packet and queues up to 32 of them: 512 keeps that under 16 kB of a heap
// that has no PSRAM behind it, and still fills its 330 byte SPP frames.
// Inquiry length for /api/scan, a multiple of the 1.28 s inquiry unit.
#define SCAN_MS         (8 * 1280)
// The name other devices see when they scan for us.
#define BT_DEVICE_NAME  "Druckbruecke"

static BluetoothSerial bt;
static SemaphoreHandle_t s_lock = nullptr;

// True from a successful bt.begin() until bt.end(). BluetoothSerial's calls
// wait on event groups that begin() creates and end() deletes: called outside
// that window, connected() asserted in xEventGroupWaitBits right before the
// restart after a web update (0.2.5 on the user's board). Every bt.* call
// below checks this first.
static volatile bool     s_btOn     = false;
static volatile bool     s_busy     = false;
static volatile bool     s_scanning = false;
static volatile uint32_t s_lastUse  = 0;
static bool              s_wasUp    = false;

// The RFCOMM channel found by SDP for s_channelAddr. SDP costs a second or
// two per connect, and the printer's channel does not move.
// Pause before the second SDP try, and the channel tried when SDP fails
// twice: the PM240 offers "JL_SPP" on channel 1 (HCI capture, 16.11.).
static const uint32_t SDP_RETRY_MS = 1200;
static const int SPP_FALLBACK_CHANNEL = 1;
// How long a freshly connected printer may take to answer the probe.
static const uint32_t READY_WAIT_MS = 3000;
static int    s_channel = 0;
static String s_channelAddr;
// Whether the last connect that worked asked for no security. Tried first
// next time, so a printer that only works one way pays for the other once.
static bool   s_secNoneFirst = false;

// The running job. Only the task holding s_lock touches these.
static uint32_t s_jobStart  = 0;
static uint32_t s_deadline  = 0;
static size_t   s_jobBytes  = 0;
// Frame being gathered for the printer, see sendFrame().
#define TX_FRAME     330    // BluetoothSerial's SPP_TX_MAX
#define TX_HEAP_MIN  4096   // largest free block wanted before a write
static uint8_t s_tx[TX_FRAME];
static size_t  s_txLen = 0;
static bool     s_jobFailed = false;

// Read by the loop task for /api/status while another task may write it.
struct LastJob {
  bool     ok;
  size_t   bytes;
  uint32_t ms;
  uint32_t at;    // uptime in s
  char     error[24];
};
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static LastJob  s_last;
static bool     s_haveLast = false;
static uint32_t s_jobs     = 0;

// ---------------------------------------------------------------- receive

// What the printer said lately: only the answer to the probe in
// waitPrinterReady() is read. Written on the Bluetooth task for every packet.
#define RX_CAP 16
static uint8_t s_rx[RX_CAP];
static size_t  s_rxLen = 0;

static void onBtData(const uint8_t* data, size_t len) {
  portENTER_CRITICAL(&s_mux);
  for (size_t i = 0; i < len && s_rxLen < RX_CAP; i++) s_rx[s_rxLen++] = data[i];
  portEXIT_CRITICAL(&s_mux);
}

static void printerRxClear() {
  portENTER_CRITICAL(&s_mux);
  s_rxLen = 0;
  portEXIT_CRITICAL(&s_mux);
}

static size_t printerReadReply(uint8_t* out, size_t cap, uint32_t waitMs) {
  // Whatever arrives within waitMs, at most cap bytes. The job lock is
  // held by the caller.
  const uint32_t t0 = millis();
  size_t last = 0;
  uint32_t lastChange = t0;
  for (;;) {
    portENTER_CRITICAL(&s_mux);
    const size_t n = s_rxLen;
    portEXIT_CRITICAL(&s_mux);
    if (n != last) {
      last = n;
      lastChange = millis();
    }
    // Done when the time is up, or half a second after the last byte.
    if (millis() - t0 >= waitMs || (n > 0 && millis() - lastChange > 500) || n >= cap) break;
    delay(20);
  }
  portENTER_CRITICAL(&s_mux);
  const size_t n = s_rxLen < cap ? s_rxLen : cap;
  memcpy(out, s_rx, n);
  portEXIT_CRITICAL(&s_mux);
  return n;
}

// ---------------------------------------------------------------- link

// Free heap and largest block around a connect and a disconnect: Bluedroid
// allocates per link, and what it leaves behind is what the next one gets.
static void logHeap(const char* when) {
  logLine("BT: heap %s: %u free, %u largest block", when, (unsigned)heapFree(),
          (unsigned)heapLargest());
}

static bool linkUp() {
  return s_btOn && bt.connected(0);
}

static esp_spp_sec_t secMask(bool none) {
  return none ? (esp_spp_sec_t)ESP_SPP_SEC_NONE
              : (esp_spp_sec_t)(ESP_SPP_SEC_ENCRYPT | ESP_SPP_SEC_AUTHENTICATE);
}

// Finds the SPP channel by SDP. The PM240 names its service "JL_SPP"; a
// service with "SPP" in its name wins, else the first one listed.
static int findChannel(const BTAddress& addr) {
  std::map<int, std::string> channels = bt.getChannels(addr);
  int pick = 0;
  for (const auto& c : channels) {
    logLine("BT: SDP channel %d \"%s\"", c.first, c.second.c_str());
    const bool spp = c.second.find("SPP") != std::string::npos;
    if (pick == 0 || spp) pick = c.first;
    if (spp) break;
  }
  return pick;
}

// A PM240 woken by the connect takes a moment before it listens: on the
// user's board (29.11.) the first frame after a 3.2 s connect went
// unacknowledged and the label never came. Labelife asks for the battery
// first; the answer is taken here as "ready", whatever it says.
static void waitPrinterReady() {
  static const char PROBE[] = "BATTERY?\r\n";
  printerRxClear();
  bt.write((const uint8_t*)PROBE, sizeof(PROBE) - 1);
  bt.flush();
  uint8_t reply[16];
  const uint32_t t0 = millis();
  const size_t n = printerReadReply(reply, sizeof(reply), READY_WAIT_MS);
  if (n) logLine("BT: printer ready after %lu ms", (unsigned long)(millis() - t0));
  else logLine("BT: printer silent for %u ms, sending anyway", (unsigned)READY_WAIT_MS);
  printerRxClear();
}

// Called with s_lock held.
static bool connectPrinter() {
  if (linkUp()) return true;
  const BTAddress addr(cfg.printerAddr);
  bt.setPin(cfg.printerPin.c_str(), (uint8_t)cfg.printerPin.length());

  if (s_channelAddr != cfg.printerAddr) s_channel = 0;
  if (s_channel == 0) {
    const uint32_t t0 = millis();
    s_channel = findChannel(addr);
    if (s_channel == 0) {
      // The PM240's SDP answer fails now and then right after a new pairing
      // or while another device still holds it (16.11. on the user's board:
      // "ESP_SPP_DISCOVERY_COMP_EVT failed, status 1"); once more, then the
      // channel that worked before, else 1, where the PM240 has "JL_SPP".
      delay(SDP_RETRY_MS);
      s_channel = findChannel(addr);
    }
    if (s_channel == 0) {
      s_channel = cfg.printerChannel > 0 ? cfg.printerChannel : SPP_FALLBACK_CHANNEL;
      logLine("BT: no SPP service found on %s (%lu ms), trying channel %d",
              cfg.printerAddr.c_str(), (unsigned long)(millis() - t0), s_channel);
    }
    s_channelAddr = cfg.printerAddr;
  }

  // Security as Android does it first (authenticated, encrypted, PIN for
  // legacy pairing); then without, for a printer that refuses to pair.
  for (int attempt = 0; attempt < 2; attempt++) {
    const bool none = (attempt == 0) ? s_secNoneFirst : !s_secNoneFirst;
    const uint32_t t0 = millis();
    logLine("BT: connecting to %s channel %d (%s)", cfg.printerAddr.c_str(), s_channel,
            none ? "no security" : "authenticated");
    if (bt.connect(addr, s_channel, secMask(none))) {
      s_secNoneFirst = none;
      s_wasUp = true;
      configSavePrinterChannel(s_channel);
      s_lastUse = millis();
      logLine("BT: connected in %lu ms", (unsigned long)(millis() - t0));
      logHeap("after connect");
      waitPrinterReady();
      return true;
    }
    logLine("BT: connect failed after %lu ms", (unsigned long)(millis() - t0));
  }
  // The channel may be stale (another printer at the address, firmware
  // update); SDP again next time.
  s_channel = 0;
  logLine("BT: %s did not take the link - is it on, and not connected to a phone (Labelife)?",
          cfg.printerAddr.c_str());
  return false;
}

static bool isBonded(const String& address) {
  if (!s_btOn || !btAddressValid(address)) return false;
  int n = bt.getNumberOfBondedDevices();
  if (n <= 0) return false;
  if (n > 16) n = 16;
  esp_bd_addr_t list[16];
  n = bt.getBondedDevices((uint)n, list);
  const BTAddress want(address);
  for (int i = 0; i < n; i++) {
    if (BTAddress(list[i]).equals(want)) return true;
  }
  return false;
}

// ---------------------------------------------------------------- public

void printerBegin() {
  s_lock = xSemaphoreCreateMutex();
  // No display, no keyboard: Secure Simple Pairing then runs as "just works".
  // A printer that still asks for a numeric comparison gets a yes; one that
  // uses legacy pairing gets the PIN set before each connect.
  bt.enableSSP(false, false);
  bt.onConfirmRequest([](uint32_t num) {
    logLine("BT: pairing confirmation %06lu accepted", (unsigned long)num);
    bt.confirmReply(true);
  });
  bt.onAuthComplete([](boolean ok) { logLine("BT: pairing %s", ok ? "done" : "failed"); });
  bt.onData(onBtData);
  // Master, and BLE released: the bridge does not use it, and its controller
  // memory is worth more to WiFi and the web server on a board without PSRAM.
  if (!bt.begin(BT_DEVICE_NAME, true, true)) {
    logLine("BT: start failed");
    return;
  }
  s_btOn = true;
  bt.setPin(cfg.printerPin.c_str(), (uint8_t)cfg.printerPin.length());
  logLine("BT: ready as \"%s\" %s", BT_DEVICE_NAME, bt.getBtAddressString().c_str());
}

void printerLoop() {
  if (!s_btOn) return;
  const bool up = linkUp();
  if (s_wasUp && !up && !s_busy) {
    logLine("BT: link closed");
    s_wasUp = false;
    logHeap("after the link closed");
  }
  if (!up || s_busy || millis() - s_lastUse < LINK_IDLE_MS) return;
  if (xSemaphoreTake(s_lock, 0) != pdTRUE) return;
  if (linkUp()) {
    logLine("BT: idle for %d s, disconnecting", LINK_IDLE_MS / 1000);
    bt.disconnect();
    s_wasUp = false;
    logHeap("after disconnect");
  }
  xSemaphoreGive(s_lock);
}

static void recordLast(JobStatus st, size_t bytes, uint32_t ms) {
  portENTER_CRITICAL(&s_mux);
  s_last.ok    = st == JOB_OK;
  s_last.bytes = bytes;
  s_last.ms    = ms;
  s_last.at    = millis() / 1000;
  strlcpy(s_last.error, st == JOB_OK ? "" : jobErrorText(st), sizeof(s_last.error));
  s_haveLast = true;
  if (st == JOB_OK) s_jobs++;
  portEXIT_CRITICAL(&s_mux);
}

JobStatus jobBegin() {
  if (!s_lock || !s_btOn) return JOB_CONNECT_FAILED;
  if (xSemaphoreTake(s_lock, 0) != pdTRUE) return JOB_BUSY;
  // Bluetooth may have been stopped for an update while we waited.
  if (!s_btOn) {
    xSemaphoreGive(s_lock);
    return JOB_CONNECT_FAILED;
  }
  // Read under the lock: the printer settings change only while it is held.
  if (cfg.printerAddr.isEmpty()) {
    xSemaphoreGive(s_lock);
    return JOB_NO_PRINTER;
  }
  s_busy      = true;
  lightPrinting(true);
  s_jobStart  = millis();
  s_jobBytes  = 0;
  s_txLen     = 0;
  s_jobFailed = false;
  if (!connectPrinter()) {
    const uint32_t ms = millis() - s_jobStart;
    recordLast(JOB_CONNECT_FAILED, 0, ms);
    logLine("Job: connect failed (%lu ms)", (unsigned long)ms);
    s_busy = false;
    lightPrinting(false);
    xSemaphoreGive(s_lock);
    return JOB_CONNECT_FAILED;
  }
  s_deadline = millis() + JOB_TIMEOUT_MS;
  return JOB_OK;
}

// Data goes out in packets of one SPP frame. BluetoothSerial copies every
// write() into a heap block and queues it; written as fast as the job comes,
// the queue held up to 32 such blocks while the printer took its time, the
// heap ran dry and Bluedroid asserted ("SPP TX Packet Malloc Failed!", then
// fixed_queue.c:142 on the user's board, 29.11.). So the job is gathered
// into frames here, and the next frame waits until the queue is empty and
// the heap has room: at most one frame is in flight from this side.

static bool timedOut() {
  if ((int32_t)(millis() - s_deadline) < 0) return false;
  logLine("Job: timeout after %u bytes", (unsigned)s_jobBytes);
  s_jobFailed = true;
  return true;
}

static bool sendFrame() {
  if (s_txLen == 0) return true;
  for (;;) {
    if (!linkUp()) {
      logLine("Job: link lost after %u bytes", (unsigned)s_jobBytes);
      s_jobFailed = true;
      return false;
    }
    bt.flush();   // the previous frame has left the queue
    if (heapLargest() >= TX_HEAP_MIN && bt.write(s_tx, s_txLen) == s_txLen) break;
    delay(10);
    if (timedOut()) return false;
  }
  s_jobBytes += s_txLen;
  s_txLen = 0;
  // 30 s without progress, not 30 s in all: a long receipt streams for
  // longer than that while the printer holds the link back.
  s_deadline = millis() + JOB_TIMEOUT_MS;
  return true;
}

bool jobWrite(const uint8_t* data, size_t len) {
  if (s_jobFailed) return false;
  while (len > 0) {
    const size_t n = len < TX_FRAME - s_txLen ? len : TX_FRAME - s_txLen;
    memcpy(s_tx + s_txLen, data, n);
    s_txLen += n;
    data += n;
    len -= n;
    if (s_txLen == TX_FRAME && !sendFrame()) return false;
  }
  return true;
}

JobResult jobEnd(bool aborted) {
  JobStatus st = aborted ? JOB_ABORTED : (s_jobFailed ? JOB_WRITE_FAILED : JOB_OK);
  if (st == JOB_OK && !sendFrame()) st = JOB_WRITE_FAILED;
  s_txLen = 0;
  if (st == JOB_OK) {
    // Waits until BluetoothSerial's queue is empty, i.e. everything was
    // handed to the stack. A link that dropped meanwhile means the tail was
    // thrown away.
    bt.flush();
    if (!linkUp()) st = JOB_WRITE_FAILED;
  } else if (linkUp()) {
    // Half a job leaves the printer in the middle of a BITMAP. A fresh link
    // makes sure the next job starts from a clean parser.
    bt.disconnect();
    s_wasUp = false;
  }
  const JobResult r = { st, s_jobBytes, millis() - s_jobStart };
  recordLast(st, r.bytes, r.ms);
  logLine("Job: %s, %u bytes in %lu ms, heap %u free, %u largest", st == JOB_OK ? "ok" : jobErrorText(st),
          (unsigned)r.bytes, (unsigned long)r.ms, (unsigned)heapFree(), (unsigned)heapLargest());
  s_lastUse = millis();
  s_busy = false;
  lightPrinting(false);
  xSemaphoreGive(s_lock);
  return r;
}

int jobHttpStatus(JobStatus s) {
  switch (s) {
    case JOB_OK:             return 200;
    case JOB_BUSY:           return 409;
    case JOB_NO_PRINTER:     return 412;
    case JOB_CONNECT_FAILED: return 502;
    case JOB_WRITE_FAILED:   return 502;
    case JOB_ABORTED:        return 400;
  }
  return 500;
}

const char* jobErrorText(JobStatus s) {
  switch (s) {
    case JOB_OK:             return "";
    case JOB_BUSY:           return "busy";
    case JOB_NO_PRINTER:     return "no printer";
    case JOB_CONNECT_FAILED: return "connect failed";
    case JOB_WRITE_FAILED:   return "write failed";
    case JOB_ABORTED:        return "aborted";
  }
  return "error";
}

bool printerScan(JsonArray devices) {
  if (!s_lock || !s_btOn || xSemaphoreTake(s_lock, 0) != pdTRUE) return false;
  s_scanning = true;
  // An inquiry with the link open would starve it; discover() closes it
  // anyway, this only makes it visible in the log.
  if (linkUp()) {
    logLine("BT: closing the link for a scan");
    bt.disconnect();
    s_wasUp = false;
  }
  logLine("BT: scanning %d ms", SCAN_MS);
  BTScanResults* res = bt.discover(SCAN_MS);
  const int n = res ? res->getCount() : 0;
  for (int i = 0; i < n; i++) {
    BTAdvertisedDevice* d = res->getDevice(i);
    if (!d) continue;
    JsonObject o = devices.add<JsonObject>();
    o["address"] = d->getAddress().toString(true);
    o["name"] = d->haveName() ? String(d->getName().c_str()) : String("");
    if (d->haveRSSI()) o["rssi"] = d->getRSSI();
    else               o["rssi"] = nullptr;
  }
  logLine("BT: scan found %d device(s)", n);
  s_scanning = false;
  xSemaphoreGive(s_lock);
  return true;
}

bool printerSetConfig(const String& addr, const String& name, const String& pin) {
  // Works with Bluetooth down after a failed start too (only stored then);
  // after printerStopForUpdate() the lock is gone for good.
  if (!s_lock || xSemaphoreTake(s_lock, 0) != pdTRUE) return false;
  const String old = cfg.printerAddr;
  configSavePrinter(addr, name, pin);
  if (linkUp()) {
    bt.disconnect();
    s_wasUp = false;
  }
  // Forgetting the printer also drops its pairing, so choosing it again
  // pairs afresh with whatever PIN is entered then.
  if (addr.isEmpty() && btAddressValid(old) && s_btOn) {
    const BTAddress oldAddr(old);
    bt.deleteBondedDevice(*oldAddr.getNative());
    logLine("BT: pairing with %s removed", old.c_str());
  }
  s_channel = 0;
  xSemaphoreGive(s_lock);
  return true;
}

void printerStatusJson(JsonObject printer) {
  printer["address"]   = cfg.printerAddr;
  printer["name"]      = cfg.printerName;
  printer["paired"]    = isBonded(cfg.printerAddr);
  printer["connected"] = linkUp();
}

bool printerBusy() {
  return s_busy || s_scanning;
}

uint32_t printerJobCount() {
  portENTER_CRITICAL(&s_mux);
  const uint32_t n = s_jobs;
  portEXIT_CRITICAL(&s_mux);
  return n;
}

bool printerLastJobJson(JsonObject last) {
  LastJob l;
  bool have;
  portENTER_CRITICAL(&s_mux);
  l = s_last;
  have = s_haveLast;
  portEXIT_CRITICAL(&s_mux);
  if (!have) return false;
  last["ok"]    = l.ok;
  last["bytes"] = l.bytes;
  last["ms"]    = l.ms;
  last["error"] = l.error;
  last["at"]    = l.at;
  return true;
}

#pragma GCC diagnostic pop

bool printerStopForUpdate() {
  if (!s_lock || xSemaphoreTake(s_lock, pdMS_TO_TICKS(3000)) != pdTRUE) return false;
  const uint32_t before = heapFree();
  if (linkUp()) bt.disconnect();
  s_wasUp = false;
  // Cleared before end(): from here on nothing calls into BluetoothSerial,
  // whose event groups end() deletes.
  const bool wasOn = s_btOn;
  s_btOn = false;
  if (wasOn) bt.end();
  logLine("BT: stopped for the update, heap %u -> %u free, %u largest block",
          (unsigned)before, (unsigned)heapFree(), (unsigned)heapLargest());
  // s_lock stays taken: no job may start until the restart.
  return true;
}
