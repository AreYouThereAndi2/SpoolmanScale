#include "printer.h"

#include "bridge.h"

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
#define WRITE_CHUNK     512
// Inquiry length for /api/scan, a multiple of the 1.28 s inquiry unit.
#define SCAN_MS         (8 * 1280)
// The name other devices see when they scan for us.
#define BT_DEVICE_NAME  "Druckbruecke"
// What the vendor app asks before a job (HCI snoop, 16.11.2026).
static const char BATTERY_QUERY[] = "BATTERY?\r\n";
static const char BATTERY_REPLY[] = "BATTERY ";
static const char CONFIG_QUERY[]  = "CONFIG?\r\n";
// Before every job (Labelife does the same): ESC ! ? asks for the status,
// one byte, 00 = ready; ESC ! o answers 16 bytes of unknown meaning.
static const uint8_t STATUS_QUERY[] = { 0x1B, '!', '?', '\r', '\n' };
static const uint8_t INFO_QUERY[]   = { 0x1B, '!', 'o', '\r', '\n' };
#define CONNECT_SETTLE_MS 400
#define STATUS_WAIT_MS    1000
#define INFO_WAIT_MS      500

static BluetoothSerial bt;
static SemaphoreHandle_t s_lock = nullptr;

static volatile bool     s_busy     = false;
static volatile bool     s_scanning = false;
static volatile uint32_t s_lastUse  = 0;
static volatile int      s_battery  = -1;   // percent, -1 unknown
static bool              s_wasUp    = false;

// The RFCOMM channel found by SDP for s_channelAddr. SDP costs a second or
// two per connect, and the printer's channel does not move.
// Pause before the second SDP try, and the channel tried when SDP fails
// twice: the PM240 offers "JL_SPP" on channel 1 (HCI capture, 16.11.).
static const uint32_t SDP_RETRY_MS = 1200;
static const int SPP_FALLBACK_CHANNEL = 1;
static int    s_channel = 0;
static String s_channelAddr;
// Whether the last connect that worked asked for no security. Tried first
// next time, so a printer that only works one way pays for the other once.
static bool   s_secNoneFirst = false;

// The running job. Only the task holding s_lock touches these.
static uint32_t s_jobStart  = 0;
static uint32_t s_deadline  = 0;
static size_t   s_jobBytes  = 0;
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

// Runs on the Bluetooth task for every packet the printer sends. Nothing it
// says is needed for printing; the battery is picked out and the rest logged
// in hex, so the printer's other answers can be read off the serial log.
// The reply format is only half known ("BATTERY " then binary), so the byte
// after the word counts only when it is a plausible percentage.
static uint8_t s_batMatch = 0;

// What the printer said lately, for the job task to read (status byte of the
// handshake, the answer to a gap detection). Written on the Bluetooth task.
#define RX_CAP 64
static uint8_t s_rx[RX_CAP];
static size_t  s_rxLen = 0;

static void onBtData(const uint8_t* data, size_t len) {
  portENTER_CRITICAL(&s_mux);
  for (size_t i = 0; i < len && s_rxLen < RX_CAP; i++) s_rx[s_rxLen++] = data[i];
  portEXIT_CRITICAL(&s_mux);
  char hex[3 * 24 + 1];
  size_t h = 0;
  for (size_t i = 0; i < len && i < 24; i++) h += snprintf(hex + h, sizeof(hex) - h, "%02X ", data[i]);
  hex[h] = '\0';
  logLine("BT: %u bytes from printer: %s%s", (unsigned)len, hex, len > 24 ? "..." : "");

  const size_t word = sizeof(BATTERY_REPLY) - 1;
  for (size_t i = 0; i < len; i++) {
    const uint8_t b = data[i];
    if (s_batMatch == word) {
      s_batMatch = 0;
      if (b <= 100) {
        s_battery = b;
        logLine("BT: battery %u %%", (unsigned)b);
      } else {
        s_battery = -1;
        // The PM240 answers "BATTERY u\0\r\n": 0x75 means something,
        // but not a percentage. Logged raw, reported as unknown.
        logLine("BT: battery reply not understood (0x%02X)", b);
      }
      continue;
    }
    if (b == (uint8_t)BATTERY_REPLY[s_batMatch]) {
      s_batMatch++;
    } else {
      s_batMatch = (b == (uint8_t)BATTERY_REPLY[0]) ? 1 : 0;
    }
  }
}

// ---------------------------------------------------------------- link

static bool linkUp() {
  return bt.connected(0);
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
      // What the vendor app asks right after connecting. The answers are
      // only logged (and the battery picked out); a short wait keeps them
      // apart from the status byte of the handshake that follows.
      bt.write((const uint8_t*)BATTERY_QUERY, sizeof(BATTERY_QUERY) - 1);
      bt.write((const uint8_t*)CONFIG_QUERY, sizeof(CONFIG_QUERY) - 1);
      bt.flush();
      delay(CONNECT_SETTLE_MS);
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
  if (!btAddressValid(address)) return false;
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

// ---------------------------------------------------------------- receive

static void rxClear() {
  portENTER_CRITICAL(&s_mux);
  s_rxLen = 0;
  portEXIT_CRITICAL(&s_mux);
}

// Waits until at least "want" bytes came in or waitMs passed; copies what is
// there. A little longer once something came, so a reply in two packets
// arrives whole.
static size_t rxWait(uint8_t* out, size_t cap, size_t want, uint32_t waitMs) {
  const uint32_t t0 = millis();
  size_t n = 0;
  for (;;) {
    portENTER_CRITICAL(&s_mux);
    n = s_rxLen;
    portEXIT_CRITICAL(&s_mux);
    if (n >= want || millis() - t0 >= waitMs) break;
    delay(10);
  }
  portENTER_CRITICAL(&s_mux);
  n = s_rxLen < cap ? s_rxLen : cap;
  memcpy(out, s_rx, n);
  portEXIT_CRITICAL(&s_mux);
  return n;
}

static volatile int s_lastStatus = -1;

// Called with s_lock held and the link up. JOB_NOT_READY when the printer
// answers ESC ! ? with anything but 00; no answer at all is logged and the
// job goes on (the PM240 answered every time in the capture, other
// printers may not).
static JobStatus handshake() {
  uint8_t buf[RX_CAP];
  rxClear();
  bt.write(STATUS_QUERY, sizeof(STATUS_QUERY));
  size_t n = rxWait(buf, sizeof(buf), 1, STATUS_WAIT_MS);
  if (n == 0) {
    logLine("BT: no answer to the status query, printing anyway");
    s_lastStatus = -1;
  } else {
    s_lastStatus = buf[0];
    if (buf[0] != 0) {
      logLine("BT: printer not ready, status 0x%02X (%u bytes)", buf[0], (unsigned)n);
      return JOB_NOT_READY;
    }
  }
  rxClear();
  bt.write(INFO_QUERY, sizeof(INFO_QUERY));
  n = rxWait(buf, sizeof(buf), 16, INFO_WAIT_MS);
  logLine("BT: info query answered with %u bytes", (unsigned)n);
  return JOB_OK;
}

int printerLastStatus() {
  return s_lastStatus;
}

size_t printerReadReply(uint8_t* out, size_t cap, uint32_t waitMs) {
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

void printerRxClear() {
  rxClear();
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
  bt.setPin(cfg.printerPin.c_str(), (uint8_t)cfg.printerPin.length());
  logLine("BT: ready as \"%s\" %s", BT_DEVICE_NAME, bt.getBtAddressString().c_str());
}

void printerLoop() {
  const bool up = linkUp();
  if (s_wasUp && !up && !s_busy) {
    logLine("BT: link closed");
    s_wasUp = false;
  }
  if (!up || s_busy || millis() - s_lastUse < LINK_IDLE_MS) return;
  if (xSemaphoreTake(s_lock, 0) != pdTRUE) return;
  if (linkUp()) {
    logLine("BT: idle for %d s, disconnecting", LINK_IDLE_MS / 1000);
    bt.disconnect();
    s_wasUp = false;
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

JobStatus jobBegin(bool withHandshake) {
  if (!s_lock) return JOB_CONNECT_FAILED;
  if (xSemaphoreTake(s_lock, 0) != pdTRUE) return JOB_BUSY;
  // Read under the lock: the printer settings change only while it is held.
  if (cfg.printerAddr.isEmpty()) {
    xSemaphoreGive(s_lock);
    return JOB_NO_PRINTER;
  }
  s_busy      = true;
  s_jobStart  = millis();
  s_jobBytes  = 0;
  s_jobFailed = false;
  if (!connectPrinter()) {
    const uint32_t ms = millis() - s_jobStart;
    recordLast(JOB_CONNECT_FAILED, 0, ms);
    logLine("Job: connect failed (%lu ms)", (unsigned long)ms);
    s_busy = false;
    xSemaphoreGive(s_lock);
    return JOB_CONNECT_FAILED;
  }
  if (withHandshake) {
    const JobStatus hs = handshake();
    if (hs != JOB_OK) {
      const uint32_t ms = millis() - s_jobStart;
      recordLast(hs, 0, ms);
      s_lastUse = millis();
      s_busy = false;
      xSemaphoreGive(s_lock);
      return hs;
    }
  }
  s_deadline = millis() + JOB_TIMEOUT_MS;
  logLine("Job: start, heap %u free, %u largest", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
  return JOB_OK;
}

bool jobWrite(const uint8_t* data, size_t len) {
  if (s_jobFailed) return false;
  while (len > 0) {
    const size_t n = len < WRITE_CHUNK ? len : WRITE_CHUNK;
    // All or nothing: 0 means the queue stayed full for a second or the link
    // is gone. The same chunk is offered again until the deadline.
    if (bt.write(data, n) == n) {
      data += n;
      len -= n;
      s_jobBytes += n;
      // 30 s without progress, not 30 s in all: a long receipt streams for
      // longer than that while the printer holds the link back.
      s_deadline = millis() + JOB_TIMEOUT_MS;
    } else if (!linkUp()) {
      logLine("Job: link lost after %u bytes", (unsigned)s_jobBytes);
      s_jobFailed = true;
      return false;
    } else {
      delay(10);
    }
    if ((int32_t)(millis() - s_deadline) >= 0) {
      logLine("Job: timeout after %u bytes", (unsigned)s_jobBytes);
      s_jobFailed = true;
      return false;
    }
  }
  return true;
}

JobResult jobEnd(bool aborted) {
  JobStatus st = aborted ? JOB_ABORTED : (s_jobFailed ? JOB_WRITE_FAILED : JOB_OK);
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
          (unsigned)r.bytes, (unsigned long)r.ms, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
  s_lastUse = millis();
  s_busy = false;
  xSemaphoreGive(s_lock);
  return r;
}

JobResult printBuffer(const uint8_t* data, size_t len, bool withHandshake) {
  const JobStatus st = jobBegin(withHandshake);
  if (st != JOB_OK) return { st, 0, 0 };
  jobWrite(data, len);
  return jobEnd(false);
}

String buildTextTestLabel(const String& ip, const String& host) {
  // The v0.1.0 test label, for debugging only (/api/test?text=1): it uses
  // the printer's built-in fonts, and the PM240 printed nothing from it on
  // a real board. The normal test label is a bitmap (jobs.cpp).
  // 50 x 30 mm at 203 dpi: 400 x 240 dots, of which the 384 dot head sees
  // the middle. Font "4" is 24 x 32 dots.
  String j;
  j.reserve(400);
  j += "SIZE 50 mm,30 mm\r\n";
  j += "GAP 6 mm,0 mm\r\n";
  j += "DIRECTION 0,0\r\n";
  j += "DENSITY 10\r\n";
  j += "CLS\r\n";
  j += "TEXT 16,16,\"4\",0,1,1,\"Druckbruecke OK\"\r\n";
  j += "TEXT 16,72,\"3\",0,1,1,\"IP " + ip + "\"\r\n";
  j += "TEXT 16,108,\"3\",0,1,1,\"" + host + ".local\"\r\n";
  j += "TEXT 16,150,\"2\",0,1,1,\"Firmware " BRIDGE_VERSION "\"\r\n";
  j += "TEXT 16,180,\"2\",0,1,1,\"Drucker " + cfg.printerAddr + "\"\r\n";
  j += "PRINT 1\r\n";
  return j;
}

int jobHttpStatus(JobStatus s) {
  switch (s) {
    case JOB_OK:             return 200;
    case JOB_BUSY:           return 409;
    case JOB_NO_PRINTER:     return 412;
    case JOB_CONNECT_FAILED: return 502;
    case JOB_WRITE_FAILED:   return 502;
    case JOB_ABORTED:        return 400;
    case JOB_NOT_READY:      return 503;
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
    case JOB_NOT_READY:      return "printer not ready";
  }
  return "error";
}

bool printerScan(JsonArray devices) {
  if (!s_lock || xSemaphoreTake(s_lock, 0) != pdTRUE) return false;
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
  if (!s_lock || xSemaphoreTake(s_lock, 0) != pdTRUE) return false;
  const String old = cfg.printerAddr;
  configSavePrinter(addr, name, pin);
  if (linkUp()) {
    bt.disconnect();
    s_wasUp = false;
  }
  // Forgetting the printer also drops its pairing, so choosing it again
  // pairs afresh with whatever PIN is entered then.
  if (addr.isEmpty() && btAddressValid(old)) {
    const BTAddress oldAddr(old);
    bt.deleteBondedDevice(*oldAddr.getNative());
    logLine("BT: pairing with %s removed", old.c_str());
  }
  s_channel = 0;
  s_battery = -1;
  xSemaphoreGive(s_lock);
  return true;
}

void printerStatusJson(JsonObject printer) {
  printer["address"]   = cfg.printerAddr;
  printer["name"]      = cfg.printerName;
  printer["paired"]    = isBonded(cfg.printerAddr);
  printer["connected"] = linkUp();
  const int bat = s_battery;
  if (bat >= 0) printer["battery"] = bat;
  else          printer["battery"] = nullptr;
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
