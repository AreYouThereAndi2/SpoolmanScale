#include "services/label_printer.h"

#include <stdio.h>
#include <ctype.h>
#include <string.h>

#include "hardware/sd_logger.h"
#include "lang.h"
#include "services/phomemo_m_series.h"
#include "services/prefs_store.h"
#include "services/bridge_wire.h"
#include "services/print_bridge.h"
#include "services/tspl_printer.h"

// 203 dpi: dots per millimetre, as a ratio so the rounding stays exact.
#define LP_DOTS_PER_254MM 2030

// The NVS keys. 15 characters at most, and never renamed: they sit in the
// NVS of every device that ever picked a printer.
#define LP_KEY_MODEL "printer_model"
#define LP_KEY_ADDR  "printer_addr"
#define LP_KEY_NAME  "printer_name"
#define LP_KEY_W     "printer_w"
#define LP_KEY_H     "printer_h"
// The print bridge's address and API key. Keys of their own rather than the
// device's address: that one is 17 characters, too short for a host name, and
// it keys the BLE printer's offset.
#define LP_KEY_BHOST "printer_bhost"
#define LP_KEY_FIT   "printer_fit"
#define LP_KEY_BKEY  "printer_bkey"
// The offset belongs to one printer, not to the scale: "px" and the device's
// address without colons, 14 characters. A second printer starts at 0, and
// the first gets its own back when it is picked again (Nikolai, 30.09.2026).
#define LP_KEY_XOFF_PREFIX "px"
// The bridge stands for one printer at a time, so its offset has one key,
// "pxbridge", whatever address it is reached at.
#define LP_OFFSET_ID_BRIDGE "bridge"

static const LabelPrinterProfile PROFILE_NONE = {};
// M220: 2 inch head, 576 dots, takes stock from 20 to 75 mm wide; the vendor
// app pads narrower rows to 576 and wider ones to 648. Hardware proven.
static const LabelPrinterProfile PROFILE_M220 = {
  LP_MODEL_M220, "M220", 40, 30, 20, 75, 10, 150, 576, 648, false, true, "Phomemo", false, -1
};
// M110: 48 mm head, 384 dots. Same transport, own preamble. A user printed
// with this profile on an M100 (09.2026), which proves the M110 bytes.
static const LabelPrinterProfile PROFILE_M110 = {
  LP_MODEL_M110, "M110", 40, 30, 20, 48, 10, 150, 384, 384, false, true, "Phomemo", false, -1
};
// M100: the M110's head and bytes under its own name, so a user finds it.
static const LabelPrinterProfile PROFILE_M100 = {
  LP_MODEL_M100, "M100", 40, 30, 20, 48, 10, 150, 384, 384, false, true, "Phomemo", false, -1
};

// TYPONOS PM240: TSPL, 48 mm head, 384 dots. The vendor app prints 50 mm
// labels on it, the head covering their middle 48 mm, so the row may be 400
// dots and the driver cuts it to the head.
//
// Over BLE it prints nothing: an HCI snoop of the vendor app (16.11.2026)
// showed the job going over classic Bluetooth SPP, and every GATT write
// characteristic it lists took a job and printed nothing. The entry stays,
// because "4" sits in the NVS of every scale that picked it and a model that
// vanished would turn into an M220 there; its note sends the user to the
// bridge entry instead, where the same bytes go out over SPP.
static const LabelPrinterProfile PROFILE_PM240 = {
  LP_MODEL_PM240, "PM240", 50, 30, 20, 50, 10, 150, 384, 400, false, true, "TYPONOS",
  false, STR_PRN_NOTE_BLE_NO_PRINT
};
// The PM240 through the print bridge: the same job, posted to a classic
// Bluetooth ESP32 next to the printer that hands it on over SPP. The bytes
// are those the vendor app sends; not yet printed from the scale, hence
// experimental.
static const LabelPrinterProfile PROFILE_PM240_BRIDGE = {
  LP_MODEL_PM240_BRIDGE, "PM240", 50, 30, 20, 50, 10, 150, 384, 400, true, true, "TYPONOS",
  true, STR_PRN_NOTE_BRIDGE
};

// The bridge entry before the BLE one, so cycling through the models on the
// device meets the one that prints first.
const LabelPrinterModel LABEL_PRINTER_MODELS[] = {
  LP_MODEL_M220, LP_MODEL_M110, LP_MODEL_M100, LP_MODEL_PM240_BRIDGE, LP_MODEL_PM240
};
const int LABEL_PRINTER_MODEL_COUNT =
  sizeof(LABEL_PRINTER_MODELS) / sizeof(LABEL_PRINTER_MODELS[0]);

// The two sizes printed and checked on the M220 for 0.8.0 (Nikolai,
// 26.09.2026). 40 x 20 and 30 x 20 leave no room for the code; the larger
// ones come back with the label presets.
const LabelMediaSize LABEL_MEDIA_SIZES[] = {
  {40, 30}, {50, 30},
};
const int LABEL_MEDIA_SIZE_COUNT = sizeof(LABEL_MEDIA_SIZES) / sizeof(LABEL_MEDIA_SIZES[0]);

static LabelPrinterConfig s_config{};
static bool s_loaded = false;

// The NVS key of a printer's offset; false for no printer. An address is
// 17 characters, six pairs of hex digits and five colons.
static bool offsetKey(const char* address, char* key, size_t n) {
  if (!address || !address[0]) return false;
  size_t k = snprintf(key, n, "%s", LP_KEY_XOFF_PREFIX);
  for (const char* a = address; *a && k + 1 < n; a++)
    if (*a != ':') key[k++] = (char)tolower((unsigned char)*a);
  key[k] = '\0';
  return true;
}

static int16_t loadOffset(const char* address) {
  char key[20];
  return offsetKey(address, key, sizeof(key)) ? (int16_t)prefsGetInt(key, 0) : 0;
}

// What the offset belongs to: the BLE device, or the bridge with a host set.
static const char* offsetId(const LabelPrinterConfig& c) {
  if (labelPrinterViaBridge(c.model)) return c.bridge_host[0] ? LP_OFFSET_ID_BRIDGE : "";
  return c.address;
}
// The label size the user picked, which is what NVS keeps. The config holds
// the size in effect: the picked one, or the model's default while the model
// cannot take it. Going M220 -> M110 -> M220 lost a picked 50 x 30 for good
// before this (30.09.2026): the M110 took 40 x 30 and that was saved.
static uint16_t s_want_w = 0, s_want_l = 0;

const LabelPrinterProfile& labelPrinterProfile(LabelPrinterModel model) {
  switch (model) {
    case LP_MODEL_M220: return PROFILE_M220;
    case LP_MODEL_M110: return PROFILE_M110;
    case LP_MODEL_M100: return PROFILE_M100;
    case LP_MODEL_PM240: return PROFILE_PM240;
    case LP_MODEL_PM240_BRIDGE: return PROFILE_PM240_BRIDGE;
    default:            return PROFILE_NONE;
  }
}

bool labelPrinterViaBridge(LabelPrinterModel model) {
  return labelPrinterProfile(model).via_bridge;
}

void labelPrinterModelLabel(LabelPrinterModel model, char* out, size_t n) {
  const LabelPrinterProfile& p = labelPrinterProfile(model);
  if (p.note >= 0) snprintf(out, n, "%s %s", p.name ? p.name : "", T(p.note));
  else snprintf(out, n, "%s", p.name ? p.name : "");
}

static bool mediaFits(const LabelPrinterProfile& p, uint16_t w, uint16_t h) {
  return p.model != LP_MODEL_NONE &&
         w >= p.min_width_mm && w <= p.max_width_mm &&
         h >= p.min_length_mm && h <= p.max_length_mm;
}

// What is stored is taken as it is, except for two things that would leave
// the printer unusable: no model becomes the M220, and a label size the model
// cannot take becomes the picked one where it fits, else the model's default.
static LabelPrinterConfig normalized(const LabelPrinterConfig& in) {
  LabelPrinterConfig c = in;
  const LabelPrinterProfile& p = labelPrinterProfile(c.model);
  const LabelPrinterProfile& use = p.model == LP_MODEL_NONE ? PROFILE_M220 : p;
  c.model = use.model;
  c.name[sizeof(c.name) - 1] = '\0';
  c.address[sizeof(c.address) - 1] = '\0';
  c.bridge_host[sizeof(c.bridge_host) - 1] = '\0';
  c.bridge_key[sizeof(c.bridge_key) - 1] = '\0';
  if (c.fit >= LABEL_FIT_COUNT) c.fit = LABEL_FIT_FILL;
  // The roll's layout is for one print, never part of what is kept.
  c.layout_w = c.layout_h = 0;
  c.media_id[0] = '\0';
  c.media_continuous = false;
  if (c.x_offset > LP_OFFSET_RIGHT) c.x_offset = LP_OFFSET_RIGHT;
  if (c.x_offset < LP_OFFSET_LEFT)  c.x_offset = LP_OFFSET_LEFT;
  if (mediaFits(use, s_want_w, s_want_l)) {
    c.media_width_mm  = s_want_w;
    c.media_length_mm = s_want_l;
  } else if (!mediaFits(use, c.media_width_mm, c.media_length_mm)) {
    c.media_width_mm  = use.default_width_mm;
    c.media_length_mm = use.default_length_mm;
  }
  return c;
}

LabelPrinterConfig labelPrinterLoadConfig() {
  if (s_loaded) return s_config;
  LabelPrinterConfig c{};
  c.model = (LabelPrinterModel)prefsGetInt(LP_KEY_MODEL, LP_MODEL_M220);
  snprintf(c.name, sizeof(c.name), "%s", prefsGetString(LP_KEY_NAME, "").c_str());
  snprintf(c.address, sizeof(c.address), "%s", prefsGetString(LP_KEY_ADDR, "").c_str());
  c.media_width_mm  = prefsGetInt(LP_KEY_W, PROFILE_M220.default_width_mm);
  c.media_length_mm = prefsGetInt(LP_KEY_H, PROFILE_M220.default_length_mm);
  snprintf(c.bridge_host, sizeof(c.bridge_host), "%s", prefsGetString(LP_KEY_BHOST, "").c_str());
  snprintf(c.bridge_key, sizeof(c.bridge_key), "%s", prefsGetString(LP_KEY_BKEY, "").c_str());
  c.fit = prefsGetUChar(LP_KEY_FIT, LABEL_FIT_FILL);
  c.x_offset = loadOffset(offsetId(c));
  s_want_w = c.media_width_mm;
  s_want_l = c.media_length_mm;
  s_config = normalized(c);
  s_loaded = true;
  return s_config;
}

bool labelPrinterSaveConfig(const LabelPrinterConfig& in) {
  const LabelPrinterConfig before = labelPrinterLoadConfig();
  // A size other than the one in effect is a new pick; the same size with
  // another model is not, and leaves the picked one as it was.
  const uint16_t want_w = s_want_w, want_l = s_want_l;
  if (in.media_width_mm != before.media_width_mm ||
      in.media_length_mm != before.media_length_mm) {
    s_want_w = in.media_width_mm;
    s_want_l = in.media_length_mm;
  }
  LabelPrinterConfig c = normalized(in);
  // Another device is another printer: its own offset, whatever the caller
  // carried over from the one before. Going from the BLE device to the
  // bridge or back is another printer too.
  if (strcmp(offsetId(c), offsetId(before)) != 0) c.x_offset = loadOffset(offsetId(c));
  bool ok = true;
  ok = prefsPutInt(LP_KEY_MODEL, (int)c.model) && ok;
  ok = prefsPutString(LP_KEY_ADDR, c.address) && ok;
  ok = prefsPutString(LP_KEY_NAME, c.name) && ok;
  ok = prefsPutInt(LP_KEY_W, s_want_w) && ok;
  ok = prefsPutInt(LP_KEY_H, s_want_l) && ok;
  // Written only when they changed: most saves are a model or a size, and
  // the key is not worth a flash write each time.
  if (strcmp(c.bridge_host, before.bridge_host) != 0)
    ok = prefsPutString(LP_KEY_BHOST, c.bridge_host) && ok;
  if (strcmp(c.bridge_key, before.bridge_key) != 0)
    ok = prefsPutString(LP_KEY_BKEY, c.bridge_key) && ok;
  if (c.fit != before.fit) ok = prefsPutUChar(LP_KEY_FIT, c.fit) && ok;
  char key[20];
  if (offsetKey(offsetId(c), key, sizeof(key))) ok = prefsPutInt(key, c.x_offset) && ok;
  if (ok) { s_config = c; s_loaded = true; }
  else { s_want_w = want_w; s_want_l = want_l; }
  // The key itself never goes into the log, only whether there is one.
  logSDf("Printer: config %s%s %s '%s' bridge %s%s %ux%u mm offset %d (%d) %s",
         labelPrinterProfile(c.model).name, labelPrinterViaBridge(c.model) ? " (bridge)" : "",
         c.address[0] ? c.address : "-", c.name,
         c.bridge_host[0] ? c.bridge_host : "-", c.bridge_key[0] ? " +key" : "",
         (unsigned)c.media_width_mm, (unsigned)c.media_length_mm, (int)c.x_offset,
         (int)labelPrinterOffset(c), ok ? "saved" : "NOT saved");
  return ok;
}

bool labelPrinterConfigured(const LabelPrinterConfig& c) {
  return labelPrinterViaBridge(c.model) ? c.bridge_host[0] != '\0' : c.address[0] != '\0';
}

// The way the model in use prints is what goes: with the bridge model the
// BLE device stays for a later switch back, and the other way round.
bool labelPrinterForget() {
  LabelPrinterConfig c = labelPrinterLoadConfig();
  if (labelPrinterViaBridge(c.model)) {
    c.bridge_host[0] = '\0';
    c.bridge_key[0] = '\0';
  } else {
    c.address[0] = '\0';
    c.name[0] = '\0';
  }
  return labelPrinterSaveConfig(c);
}

void labelPrinterAdoptCable() {
  // Once per appearance, so a printer forgotten on purpose stays forgotten.
  static bool was_up = false;
  const bool up = bridgeWireUp();
  if (up == was_up) return;
  was_up = up;
  if (!up) return;
  LabelPrinterConfig c = labelPrinterLoadConfig();
  if (c.bridge_host[0] || c.address[0]) return;
  c.model = LP_MODEL_PM240_BRIDGE;
  snprintf(c.bridge_host, sizeof(c.bridge_host), "%s", BRIDGE_WIRE_HOST);
  labelPrinterSaveConfig(c);
}

bool labelPrinterIsDevice(const char* address) {
  if (!address || !address[0]) return false;
  const LabelPrinterConfig c = labelPrinterLoadConfig();
  return c.address[0] && strcmp(c.address, address) == 0;
}

uint16_t labelPrinterDotsForMm(uint16_t mm) {
  return (uint32_t(mm) * LP_DOTS_PER_254MM + 127) / 254;
}

uint16_t labelPrinterRasterWidth(LabelPrinterModel model, uint16_t media_width_mm) {
  const LabelPrinterProfile& p = labelPrinterProfile(model);
  if (p.model == LP_MODEL_NONE) return 0;
  const uint16_t content = labelPrinterDotsForMm(media_width_mm);
  const uint16_t canvas = content > p.base_raster_width ? content : p.base_raster_width;
  const uint16_t width = (canvas + 7) & ~uint16_t(7);
  return width > p.max_raster_width ? p.max_raster_width : width;
}

// A ruler across the M220's 576 dots put Nikolai's 40 mm roll under dots 128
// to 448, the middle (24.09.2026); a user's roll sat 16 mm further right, at
// the fixed wall of the roll holder (30.09.2026). Where the roll runs is how
// it sits in the holder, not the model, so it is a setting of its own.
void labelPrinterOffsetRange(const LabelPrinterConfig& c, int16_t* min, int16_t* max) {
  // A bridge with rolls places the label on the head itself, from the roll's
  // own offset: the scale's label starts at the row's first dot.
  if (c.layout_w) {
    if (min) *min = 0;
    if (max) *max = 0;
    return;
  }
  const uint16_t row = labelPrinterRasterWidth(c.model, c.media_width_mm);
  const uint16_t content = labelPrinterDotsForMm(c.media_width_mm);
  const int16_t slack = content < row ? int16_t(row - content) : 0;
  const int16_t centre = slack / 2;
  if (min) *min = -centre;
  if (max) *max = slack - centre;
}

int16_t labelPrinterOffset(const LabelPrinterConfig& c) {
  int16_t lo, hi;
  labelPrinterOffsetRange(c, &lo, &hi);
  return c.x_offset < lo ? lo : c.x_offset > hi ? hi : c.x_offset;
}

uint16_t labelPrinterContentX(const LabelPrinterConfig& c) {
  int16_t lo;
  labelPrinterOffsetRange(c, &lo, nullptr);
  return uint16_t(labelPrinterOffset(c) - lo);
}

bool labelPrinterLayout(const LabelPrinterConfig& c, LabelLayout* out) {
  if (!out) return false;
  *out = LabelLayout{};
  if (c.layout_w) {
    if (c.layout_w > LABEL_RASTER_MAX_W || !c.layout_h) return false;
    const uint16_t row = (c.layout_w + 7) & ~uint16_t(7);
    out->content_w = c.layout_w;
    out->height = c.layout_h;
    out->row_w = row < LABEL_RASTER_MIN_W ? LABEL_RASTER_MIN_W : row;
    out->x0 = 0;
    return true;
  }
  out->content_w = labelPrinterDotsForMm(c.media_width_mm);
  out->height = labelPrinterDotsForMm(c.media_length_mm);
  out->row_w = labelPrinterRasterWidth(c.model, c.media_width_mm);
  out->x0 = labelPrinterContentX(c);
  return out->row_w && out->height && out->content_w <= out->row_w;
}

LabelPrintResult labelPrinterPrepare(LabelPrinterConfig* c, BleProgressFn progress) {
  if (!c) return LP_NO_PRINTER;
  c->layout_w = c->layout_h = 0;
  c->media_id[0] = '\0';
  c->media_continuous = false;
  if (!labelPrinterViaBridge(c->model) || !c->bridge_host[0]) return LP_OK;
  bool fresh = false;
  PrintBridgeMediaState st = printBridgeMediaState(c->bridge_host, &fresh);
  if (!fresh) {
    const int code = printBridgeFetchMedia(c->bridge_host, c->bridge_key, progress);
    if (code == 401) return LP_BRIDGE_AUTH;
    if (code == 403) return LP_BRIDGE_SCOPE;
    st = printBridgeMediaState(c->bridge_host, nullptr);
    // Never heard from: nothing to print on. Heard from before, the roll it
    // had is still the best guess, and the print says whether it is there.
    if (st == PBM_UNKNOWN) return code <= 0 ? LP_BRIDGE_UNREACHABLE : LP_BRIDGE_REFUSED;
  }
  if (st == PBM_LEGACY) return LP_OK;
  PrintBridgeMedia m;
  uint16_t w = 0, h = 0;
  if (!printBridgeLoadedMedia(c->bridge_host, &m) || !labelLayoutForRoll(m.roll, &w, &h)) {
    logSDf("Printer: the bridge's loaded roll is unknown or unusable");
    return LP_BRIDGE_NO_ROLL;
  }
  c->layout_w = w;
  c->layout_h = h;
  snprintf(c->media_id, sizeof(c->media_id), "%s", m.id);
  c->media_continuous = m.roll.continuous;
  logSDf("Printer: bridge roll %s '%s', label %ux%u dots%s", m.id, m.name, (unsigned)w,
         (unsigned)h, m.roll.continuous ? " (receipt roll, 30 mm)" : "");
  return LP_OK;
}

// The renderer works in whole dots from the same conversion, so the content
// matches exactly; one dot of slack is left for a raster from elsewhere.
static bool nearDots(uint16_t px, uint16_t mm) {
  const uint16_t d = labelPrinterDotsForMm(mm);
  return px + 1 >= d && px <= d + 1;
}

bool labelPrinterRasterFits(LabelPrinterModel model, const LabelRaster& image,
                            uint16_t media_width_mm, uint16_t media_length_mm) {
  const LabelPrinterProfile& p = labelPrinterProfile(model);
  return mediaFits(p, media_width_mm, media_length_mm) &&
         image.width == labelPrinterRasterWidth(model, media_width_mm) &&
         nearDots(image.content_width, media_width_mm) &&
         nearDots(image.height, media_length_mm);
}

static LabelPrintResult bridgeResult(PrintBridgeResult r) {
  switch (r) {
    case PB_OK:            return LP_OK;
    case PB_NO_HOST:       return LP_NO_PRINTER;
    case PB_NO_MEMORY:     return LP_BAD_RASTER;
    case PB_UNREACHABLE:   return LP_BRIDGE_UNREACHABLE;
    case PB_SEND_FAILED:   return LP_BLE_WRITE;
    case PB_NO_ANSWER:     return LP_SENT_UNCONFIRMED;
    case PB_NO_PRINTER:    return LP_BRIDGE_NO_PRINTER;
    case PB_PRINTER_FAILED:return LP_BRIDGE_PRINTER;
    case PB_AUTH:          return LP_BRIDGE_AUTH;
    case PB_BUSY:          return LP_BRIDGE_BUSY;
    case PB_MEDIA_MISMATCH:return LP_BRIDGE_MEDIA;
    case PB_SCOPE:         return LP_BRIDGE_SCOPE;
    case PB_TOO_LARGE:     return LP_BRIDGE_TOO_LARGE;
    default:               return LP_BRIDGE_REFUSED;
  }
}

LabelPrintResult labelPrinterPrint(const LabelPrinterConfig& c, const LabelRaster& image,
                                   BleProgressFn progress) {
  const LabelPrinterProfile& p = labelPrinterProfile(c.model);
  if (p.model == LP_MODEL_NONE || !labelPrinterConfigured(c)) return LP_NO_PRINTER;
  if (!labelRasterValid(image)) return LP_BAD_RASTER;
  // A bridge with rolls: the picture for the loaded roll, which the bridge
  // checks against it itself.
  if (p.via_bridge && c.layout_w) {
    if (image.content_width != c.layout_w || image.height != c.layout_h) return LP_MEDIA_MISMATCH;
    return bridgeResult(printBridgePrintBitmap(c.bridge_host, c.bridge_key, c.media_id, image,
                                               progress));
  }
  if (image.width > p.max_raster_width) return LP_TOO_WIDE;
  if (!labelPrinterRasterFits(c.model, image, c.media_width_mm, c.media_length_mm))
    return LP_MEDIA_MISMATCH;
  if (p.via_bridge) return bridgeResult(printBridgePrint(c.bridge_host, c.bridge_key, image,
                                                         c.media_width_mm, c.media_length_mm,
                                                         progress));
  BleWriteResult sent;
  if (c.model == LP_MODEL_PM240) {
    sent = tsplPrint(c.address, image, c.media_width_mm, c.media_length_mm, progress);
  } else {
    const PhomemoModel pm = c.model == LP_MODEL_M220 ? PHOMEMO_M220 : PHOMEMO_M110;
    sent = phomemoMSeriesPrint(pm, c.address, image, progress);
  }
  switch (sent) {
    case BLE_WRITE_OK:                return LP_OK;
    case BLE_WRITE_OFF:               return LP_BLE_OFF;
    case BLE_WRITE_INIT_FAILED:       return LP_BLE_INIT;
    case BLE_WRITE_CONNECT_FAILED:    return LP_BLE_CONNECT;
    case BLE_WRITE_NO_CHARACTERISTIC: return LP_BLE_CHARACTERISTIC;
    case BLE_WRITE_STUCK:             return LP_BLE_STUCK;
    case BLE_WRITE_SENT_UNCONFIRMED:  return LP_SENT_UNCONFIRMED;
    default:                          return LP_BLE_WRITE;
  }
}

int labelPrintResultString(LabelPrintResult r) {
  switch (r) {
    case LP_OK:                 return STR_PRN_OK;
    case LP_NO_PRINTER:         return STR_PRN_ERR_NO_PRINTER;
    case LP_BAD_RASTER:         return STR_PRN_ERR_RASTER;
    case LP_TOO_WIDE:           return STR_PRN_ERR_TOO_WIDE;
    case LP_MEDIA_MISMATCH:     return STR_PRN_ERR_MEDIA;
    case LP_BLE_OFF:            return STR_PRN_ERR_BLE_OFF;
    case LP_BLE_INIT:           return STR_BT_INIT_FAILED;
    case LP_BLE_CONNECT:        return STR_PRN_ERR_CONNECT;
    case LP_BLE_CHARACTERISTIC: return STR_PRN_ERR_NOT_PRINTER;
    case LP_BLE_STUCK:          return STR_PRN_ERR_STUCK;
    case LP_SENT_UNCONFIRMED:   return STR_PRN_UNCONF_MSG;
    case LP_BRIDGE_UNREACHABLE: return STR_PRN_ERR_BRIDGE_UNREACH;
    case LP_BRIDGE_NO_PRINTER:  return STR_PRN_ERR_BRIDGE_NO_PRN;
    case LP_BRIDGE_PRINTER:     return STR_PRN_ERR_BRIDGE_PRN;
    case LP_BRIDGE_AUTH:        return STR_PRN_ERR_BRIDGE_AUTH;
    case LP_BRIDGE_BUSY:        return STR_PRN_ERR_BRIDGE_BUSY;
    case LP_BRIDGE_REFUSED:     return STR_PRN_ERR_BRIDGE_REFUSED;
    case LP_BRIDGE_MEDIA:       return STR_PRN_ERR_BRIDGE_MEDIA;
    case LP_BRIDGE_SCOPE:       return STR_PRN_ERR_BRIDGE_SCOPE;
    case LP_BRIDGE_TOO_LARGE:   return STR_PRN_ERR_BRIDGE_LARGE;
    case LP_BRIDGE_NO_ROLL:     return STR_PRN_ERR_BRIDGE_NO_ROLL;
    default:                    return STR_PRN_ERR_WRITE;
  }
}

void labelPrintResultText(LabelPrintResult r, char* out, size_t n) {
  if (!out || !n) return;
  if (r == LP_BRIDGE_MEDIA) {
    char name[PB_MEDIA_NAME_LEN];
    printBridgeMismatchName(name, sizeof(name));
    snprintf(out, n, T(STR_PRN_ERR_BRIDGE_MEDIA), name);
    return;
  }
  copyT(out, n, labelPrintResultString(r));
}
