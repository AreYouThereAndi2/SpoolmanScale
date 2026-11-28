#include "jobs.h"

#include <math.h>
#include <new>

#include "bridge.h"
#include "doc.h"
#include "scratch.h"
#include "text.h"
#include "tspl.h"

// Rows per TSPL page on continuous paper (100 mm). The printer gets each
// page as SIZE/BITMAP/PRINT of its own, so neither side holds a long
// receipt whole. Untested on the PM240: whether pages join without a gap.
#define SEG_ROWS 800
// The longest continuous job, in rows (2 m).
#define MAX_CONT_ROWS 16000
// The widest layout row any profile can have: 300 mm turned = 2400 dots.
#define MAX_ROW_BYTES 300
// Band buffer for documents: one allocation, well below the ~10 kB largest
// free block a board has after a few minutes with WiFi and Bluetooth.
#define BAND_BYTES 2048

// Row buffers, reused by every job (one job runs at a time; the job lock
// is taken before any of them is used for printing, and the preview runs
// on the loop task, as all HTTP handlers do).
static uint8_t s_rowA[MAX_ROW_BYTES];
static uint8_t s_rowB[MAX_ROW_BYTES];

static bool writeToPrinter(const uint8_t* data, size_t len, void*) {
  return jobWrite(data, len);
}

static void logHeap(const char* what) {
  logLine("%s: heap %u free, %u largest", what, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
}

static TsplParams paramsFor(const MediaProfile& m, const MediaGeom& g, int copies) {
  TsplParams p;
  p.continuous = m.kind == MEDIA_CONTINUOUS;
  p.width10 = m.width10;
  p.length10 = m.length10;
  p.gap10 = m.gap10;
  p.density = m.density;
  p.speed = m.speed;
  // Continuous paper cannot be turned in RAM (it streams); the printer
  // turns it instead. Labels are turned by the bridge, DIRECTION stays 0.
  p.direction = (p.continuous && m.rotation == 180) ? 1 : 0;
  p.xOffset = g.x_offset;
  p.printableW = g.printable_w;
  p.copies = copies;
  p.feedDots = p.continuous ? m.feed10 * DOTS_PER_MM / 10 : 0;
  p.segRows = SEG_ROWS;
  return p;
}

// A label that is turned goes through the flash scratch.
static bool needsFrame(const MediaProfile& m) {
  return m.kind == MEDIA_LABEL && m.rotation != 0;
}

static void fail(JobReply& r, int code, const char* error) {
  r.code = code;
  r.error = error;
}

static void fromResult(JobReply& r, const JobResult& res) {
  r.result = res;
  r.code = jobHttpStatus(res.status);
  r.error = jobErrorText(res.status);
}

void jobReplyJson(const JobReply& r, const MediaProfile& m, JsonObject o) {
  o["ok"] = r.code == 200;
  if (r.code != 200) {
    o["error"] = r.error;
    if (r.detail[0]) o["detail"] = r.detail;
    if (r.layoutW >= 0) o["layout_w_dots"] = r.layoutW;
    if (r.layoutH >= 0) o["layout_h_dots"] = r.layoutH;
    if (r.needH >= 0) o["height_dots"] = r.needH;
    if (r.result.status == JOB_NOT_READY) o["printer_status"] = printerLastStatus();
    return;
  }
  o["bytes"] = r.result.bytes;
  o["ms"] = r.result.ms;
  o["media"] = m.id;
  o["width_dots"] = r.width;
  o["height_dots"] = r.height;
  o["pages"] = r.pages;
}

int jobMedia(const String& requested, MediaProfile* out) {
  if (requested.isEmpty()) return mediaLoaded(out) ? 0 : 404;
  if (!mediaFind(requested.c_str(), out)) return 404;
  return strcmp(out->id, mediaLoadedId()) == 0 ? 0 : 409;
}

// Prints a frame (layout orientation, in the scratch) turned per profile.
static void printFrame(JobReply& r, const MediaProfile& m, const MediaGeom& g, const ScratchArea& area, int copies) {
  const JobStatus st = jobBegin(m.handshake);
  if (st != JOB_OK) {
    fail(r, jobHttpStatus(st), jobErrorText(st));
    r.result.status = st;
    return;
  }
  uint32_t handle = 0;
  const uint8_t* frame = scratchMap(area, &handle);
  bool ok = false;
  if (frame) {
    TsplSink ts(paramsFor(m, g, copies), g.printable_h, writeToPrinter, nullptr);
    ok = frameEmit(frame, g.layout_w, g.layout_h, m.rotation, ts, s_rowB) && ts.finish();
    r.pages = ts.pages();
    scratchUnmap(handle);
  }
  fromResult(r, jobEnd(false));
  if (!frame) fail(r, 500, "scratch");
  (void)ok;
}

// ================================================================ bitmap

struct BitmapState {
  JobReply     reply;
  MediaProfile m;
  MediaGeom    g;
  int          copies = 1;
  int          contentLength = 0;
  bool         failed = false;      // reply holds the error; the rest is dropped
  bool         header = false;      // size known
  uint8_t      hdr[64];
  int          hdrN = 0;
  int          iw = 0, ih = 0, irb = 0;
  int          ox = 0, oy = 0, totalRows = 0;
  int          rowFill = 0, rowsIn = 0;
  bool         jobOpen = false;
  TsplSink*    ts = nullptr;
  ScratchFrameSink* fs = nullptr;
  ScratchArea  area;
};
static BitmapState* s_bm = nullptr;
static JobReply s_bmDone;

static void bmCleanup() {
  if (!s_bm) return;
  delete s_bm->ts;
  delete s_bm->fs;
  s_bmDone = s_bm->reply;
  delete s_bm;
  s_bm = nullptr;
}

static void bmFail(int code, const char* error) {
  s_bm->failed = true;
  fail(s_bm->reply, code, error);
}

static RowSink* bmSink() {
  return s_bm->fs ? (RowSink*)s_bm->fs : (RowSink*)s_bm->ts;
}

// The size is known: check it, choose stream or frame, open the job.
static void bmHeaderDone(int headerBytes) {
  BitmapState& b = *s_bm;
  b.header = true;
  b.irb = rowBytes(b.iw);
  b.reply.width = b.iw;
  b.reply.height = b.ih;
  const bool label = b.m.kind == MEDIA_LABEL;
  if (b.iw <= 0 || b.ih <= 0 || b.irb > MAX_ROW_BYTES) {
    bmFail(400, "bad size");
    return;
  }
  if (b.iw > b.g.layout_w || (label && b.ih > b.g.layout_h) || (!label && b.ih > MAX_CONT_ROWS)) {
    b.reply.layoutW = b.g.layout_w;
    b.reply.layoutH = label ? b.g.layout_h : MAX_CONT_ROWS;
    bmFail(400, "too large");
    return;
  }
  if (b.contentLength - headerBytes < b.irb * b.ih) {
    bmFail(400, "incomplete");
    return;
  }
  if (!label && b.copies > 1 && b.ih > SEG_ROWS) {
    bmFail(400, "copies");
    return;
  }
  // Smaller than the label: centered. Continuous: left, as long as the image.
  b.ox = label ? (b.g.layout_w - b.iw) / 2 : 0;
  b.oy = label ? (b.g.layout_h - b.ih) / 2 : 0;
  b.totalRows = label ? b.g.layout_h : b.ih;
  if (needsFrame(b.m)) {
    const size_t bytes = (size_t)rowBytes(b.g.layout_w) * b.g.layout_h;
    if (!scratchAlloc(SCRATCH_FRAME, bytes, &b.area)) {
      bmFail(413, "too large");
      return;
    }
    b.fs = new (std::nothrow) ScratchFrameSink(b.area, b.g.layout_w, b.g.layout_h);
    if (!b.fs) {
      bmFail(503, "no memory");
      return;
    }
  } else {
    const JobStatus st = jobBegin(b.m.handshake);
    if (st != JOB_OK) {
      b.reply.result.status = st;
      bmFail(jobHttpStatus(st), jobErrorText(st));
      return;
    }
    b.jobOpen = true;
    b.ts = new (std::nothrow) TsplSink(paramsFor(b.m, b.g, b.copies), b.totalRows, writeToPrinter, nullptr);
    if (!b.ts) {
      b.jobOpen = false;
      jobEnd(true);
      bmFail(503, "no memory");
      return;
    }
  }
  memset(s_rowB, 0, sizeof(s_rowB));
  for (int y = 0; y < b.oy; y++) bmSink()->row(s_rowB);
}

void bitmapStart(const MediaProfile& m, int copies, int rawW, int rawH, int contentLength) {
  bmCleanup();
  s_bm = new (std::nothrow) BitmapState();
  if (!s_bm) {
    fail(s_bmDone, 503, "no memory");
    return;
  }
  BitmapState& b = *s_bm;
  b.m = m;
  b.g = mediaGeomOf(m);
  b.copies = copies;
  b.contentLength = contentLength;
  logHeap("Bitmap");
  if (rawW > 0 || rawH > 0) {
    b.iw = rawW;
    b.ih = rawH;
    bmHeaderDone(0);
  }
}

static void bmRow() {
  BitmapState& b = *s_bm;
  memset(s_rowB, 0, rowBytes(b.g.layout_w));
  bitsOr(s_rowB, b.g.layout_w, b.ox, s_rowA, b.iw);
  if (!bmSink()->row(s_rowB) && !b.failed) {
    // Streaming: the printer link broke, jobEnd() tells the rest.
    if (b.jobOpen) b.failed = true;
    else bmFail(500, "scratch");
  }
  b.rowsIn++;
}

void bitmapData(const uint8_t* data, size_t len) {
  if (!s_bm || s_bm->failed) return;
  BitmapState& b = *s_bm;
  while (len > 0 && !b.failed) {
    if (!b.header) {
      // PBM header: collected up to 64 bytes, then parsed.
      while (len > 0 && b.hdrN < (int)sizeof(b.hdr)) {
        b.hdr[b.hdrN++] = *data++;
        len--;
        int w, h;
        const int n = pbmParseHeader(b.hdr, b.hdrN, &w, &h);
        if (n < 0) {
          bmFail(400, "not a pbm");
          return;
        }
        if (n > 0) {
          b.iw = w;
          b.ih = h;
          bmHeaderDone(n);
          break;
        }
      }
      if (!b.header) {
        if (b.hdrN >= (int)sizeof(b.hdr)) bmFail(400, "not a pbm");
        return;
      }
      continue;
    }
    if (b.rowsIn >= b.ih) return;   // trailing bytes
    const int k = (int)len < b.irb - b.rowFill ? (int)len : b.irb - b.rowFill;
    memcpy(s_rowA + b.rowFill, data, k);
    b.rowFill += k;
    data += k;
    len -= k;
    if (b.rowFill == b.irb) {
      b.rowFill = 0;
      bmRow();
    }
  }
}

void bitmapEnd() {
  if (!s_bm) return;
  BitmapState& b = *s_bm;
  if (!b.failed && !b.header) bmFail(400, "empty");
  if (!b.failed && b.rowsIn < b.ih) bmFail(400, "incomplete");
  if (b.jobOpen) {
    bool ok = !b.failed;
    if (ok) ok = b.ts->finish();
    b.reply.pages = b.ts->pages();
    const JobResult res = jobEnd(!ok && b.reply.code != 200 ? true : false);
    if (b.reply.code == 200) fromResult(b.reply, res);
    else b.reply.result = res;
  } else if (!b.failed && b.fs) {
    if (b.fs->finish()) printFrame(b.reply, b.m, b.g, b.area, b.copies);
    else fail(b.reply, 500, "scratch");
  }
  logHeap("Bitmap done");
  bmCleanup();
}

void bitmapAbort() {
  if (!s_bm) return;
  if (s_bm->jobOpen) jobEnd(true);
  fail(s_bm->reply, 400, "aborted");
  bmCleanup();
}

const JobReply& bitmapReply() {
  return s_bmDone;
}

// ================================================================ document

#define DOC_BODY_MAX (32 * 1024)
#define DOC_MAX_IMAGES 8

static ScratchArea s_body;
static size_t      s_bodyLen = 0, s_bodyGot = 0;
static bool        s_bodyFailed = false;
static JobReply    s_bodyReply;
static uint8_t     s_bodyBuf[256];
static size_t      s_bodyBufN = 0;

static void bodyFlush() {
  if (s_bodyBufN && !s_bodyFailed && !scratchWrite(s_body, s_bodyGot - s_bodyBufN, s_bodyBuf, s_bodyBufN)) {
    s_bodyFailed = true;
    fail(s_bodyReply, 500, "scratch");
  }
  s_bodyBufN = 0;
}

void docBodyStart(int contentLength) {
  s_bodyReply = JobReply();
  s_bodyFailed = false;
  s_bodyGot = 0;
  s_bodyBufN = 0;
  s_bodyLen = contentLength > 0 ? (size_t)contentLength : 0;
  if (s_bodyLen == 0) {
    s_bodyFailed = true;
    fail(s_bodyReply, 400, "empty");
  } else if (s_bodyLen > DOC_BODY_MAX || !scratchAlloc(SCRATCH_BODY, s_bodyLen, &s_body)) {
    s_bodyFailed = true;
    fail(s_bodyReply, 413, "too large");
  }
}

void docBodyData(const uint8_t* data, size_t len) {
  while (len > 0 && !s_bodyFailed && s_bodyGot < s_bodyLen) {
    size_t k = sizeof(s_bodyBuf) - s_bodyBufN;
    if (k > len) k = len;
    if (k > s_bodyLen - s_bodyGot) k = s_bodyLen - s_bodyGot;
    memcpy(s_bodyBuf + s_bodyBufN, data, k);
    s_bodyBufN += k;
    s_bodyGot += k;
    data += k;
    len -= k;
    if (s_bodyBufN == sizeof(s_bodyBuf)) bodyFlush();
  }
}

bool docBodyEnd() {
  bodyFlush();
  if (!s_bodyFailed && s_bodyGot < s_bodyLen) fail(s_bodyReply, 400, "incomplete");
  return s_bodyReply.code == 200;
}

void docBodyAbort() {
  s_bodyFailed = true;
}

const JobReply& docBodyReply() {
  return s_bodyReply;
}

// A prepared document: parsed, laid out, ready to draw.
struct DocJob {
  JsonDocument json;
  DocItem      items[DOC_MAX_ITEMS];
  int          n = 0;
  DocPbmBase64* images[DOC_MAX_IMAGES] = {};
  int          nImages = 0;
  MediaProfile m;
  MediaGeom    g;
  int          copies = 1;
  bool         shrink = false;
  bool         border = false;     // the test label's frame
  uint8_t      valign = DOC_TOP;
  int          contentH = 0;
  int          outH = 0;           // rows in reading orientation
  uint32_t     bodyHandle = 0;
  const uint8_t* body = nullptr;
};
static DocJob* s_doc = nullptr;
// One allocation per document: it has to fit the ~10 kB largest free block.
static_assert(sizeof(DocJob) <= 4096, "DocJob too large for one heap block");

void docFinish() {
  if (!s_doc) return;
  docFree(s_doc->items, s_doc->n);
  for (int i = 0; i < s_doc->nImages; i++) delete s_doc->images[i];
  if (s_doc->body) scratchUnmap(s_doc->bodyHandle);
  delete s_doc;
  s_doc = nullptr;
}

static uint8_t alignOf(const char* a, uint8_t def) {
  if (!a) return def;
  if (!strcmp(a, "center")) return DOC_CENTER;
  if (!strcmp(a, "right")) return DOC_RIGHT;
  if (!strcmp(a, "left")) return DOC_LEFT;
  return def;
}

// The n-th "pbm_base64" value in the raw body. ArduinoJson would copy the
// string into the heap; the image is read from the flash copy instead.
static bool findBase64(const char* body, size_t len, int nth, const char** start, size_t* slen) {
  static const char KEY[] = "\"pbm_base64\"";
  const size_t kl = sizeof(KEY) - 1;
  int seen = 0;
  for (size_t i = 0; i + kl < len; i++) {
    if (body[i] != '"' || memcmp(body + i, KEY, kl) != 0) continue;
    if (seen++ != nth) continue;
    size_t j = i + kl;
    while (j < len && (body[j] == ' ' || body[j] == '\t' || body[j] == '\r' || body[j] == '\n')) j++;
    if (j >= len || body[j] != ':') return false;
    j++;
    while (j < len && (body[j] == ' ' || body[j] == '\t' || body[j] == '\r' || body[j] == '\n')) j++;
    if (j >= len || body[j] != '"') return false;
    j++;
    size_t e = j;
    while (e < len && body[e] != '"') e++;
    if (e >= len) return false;
    *start = body + j;
    *slen = e - j;
    return true;
  }
  return false;
}

static int mmToDots(JsonVariantConst v, int def) {
  if (v.isNull()) return def;
  return (int)lroundf(v.as<float>() * DOTS_PER_MM);
}

// Fills d->items from the parsed JSON. 0 or 400 with the reply's detail set.
static int buildItems(DocJob* d, JsonArrayConst arr, JobReply& r) {
  int imageNo = 0;
  for (JsonObjectConst o : arr) {
    if (d->n >= DOC_MAX_ITEMS) {
      fail(r, 400, "too many items");
      return 400;
    }
    DocItem& it = d->items[d->n];
    const int idx = d->n++;
    const char* type = o["type"] | "";
    it.size = o["size"] | 1;
    it.bold = o["bold"] | false;
    if (!strcmp(type, "text")) {
      it.type = DOC_TEXT;
      it.text = o["text"] | "";
      it.align = alignOf(o["align"], DOC_LEFT);
      it.wrap = o["wrap"] | true;
    } else if (!strcmp(type, "columns")) {
      it.type = DOC_COLUMNS;
      it.text = o["left"] | "";
      it.right = o["right"] | "";
    } else if (!strcmp(type, "line")) {
      it.type = DOC_LINE;
      it.dots = o["thickness"] | 2;
      it.dashed = o["dashed"] | false;
    } else if (!strcmp(type, "feed")) {
      it.type = DOC_FEED;
      it.dots = o["dots"].isNull() ? mmToDots(o["mm"], 24) : (int)(o["dots"] | 0);
      if (it.dots > 800) it.dots = 800;
    } else if (!strcmp(type, "qr")) {
      it.type = DOC_QR;
      it.text = o["data"] | "";
      it.dots = mmToDots(o["size_mm"], 160);
      it.align = alignOf(o["align"], DOC_CENTER);
      const char* ecc = o["ecc"] | "M";
      it.ecc = ecc[0] == 'L' ? 0 : ecc[0] == 'Q' ? 2 : ecc[0] == 'H' ? 3 : 1;
    } else if (!strcmp(type, "barcode")) {
      it.type = DOC_BARCODE;
      const char* f = o["format"] | "code128";
      if (!strcmp(f, "ean13")) it.format = DOC_EAN13;
      else if (!strcmp(f, "code128")) it.format = DOC_CODE128;
      else {
        snprintf(r.detail, sizeof(r.detail), "item %d: format", idx);
        fail(r, 400, "invalid item");
        return 400;
      }
      it.text = o["data"] | "";
      it.dots = mmToDots(o["height_mm"], 80);
      it.hrText = o["text"] | false;
      it.module = o["module"] | 0;
      it.align = alignOf(o["align"], DOC_CENTER);
    } else if (!strcmp(type, "image")) {
      it.type = DOC_IMAGE;
      it.align = alignOf(o["align"], DOC_CENTER);
      const char* s;
      size_t sl;
      if (d->nImages >= DOC_MAX_IMAGES || !findBase64((const char*)d->body, s_bodyLen, imageNo++, &s, &sl)) {
        snprintf(r.detail, sizeof(r.detail), "item %d: image", idx);
        fail(r, 400, "invalid item");
        return 400;
      }
      DocPbmBase64* img = new (std::nothrow) DocPbmBase64(s, sl);
      if (img) d->images[d->nImages++] = img;
      if (!img || !img->open()) {
        snprintf(r.detail, sizeof(r.detail), "item %d: not a pbm", idx);
        fail(r, 400, "invalid item");
        return 400;
      }
      it.image = img;
    } else {
      snprintf(r.detail, sizeof(r.detail), "item %d: type", idx);
      fail(r, 400, "invalid item");
      return 400;
    }
  }
  return 0;
}

// Lays the document out for its profile and checks that it fits.
static int layoutDoc(DocJob* d, JobReply& r) {
  char err[48];
  d->g = mediaGeomOf(d->m);
  const int W = d->g.layout_w;
  if (rowBytes(W) > MAX_ROW_BYTES) {
    fail(r, 400, "too large");
    return 400;
  }
  d->contentH = docLayout(d->items, d->n, W, err, sizeof(err));
  if (d->contentH < 0) {
    strlcpy(r.detail, err, sizeof(r.detail));
    fail(r, 400, "invalid item");
    return 400;
  }
  if (d->m.kind == MEDIA_LABEL) {
    if (d->contentH > d->g.layout_h && !d->shrink) {
      r.layoutW = W;
      r.layoutH = d->g.layout_h;
      r.needH = d->contentH;
      fail(r, 400, "does not fit");
      return 400;
    }
    d->outH = d->g.layout_h;
  } else {
    if (d->contentH <= 0) {
      fail(r, 400, "empty");
      return 400;
    }
    if (d->contentH > MAX_CONT_ROWS) {
      r.needH = d->contentH;
      r.layoutH = MAX_CONT_ROWS;
      fail(r, 400, "too large");
      return 400;
    }
    d->outH = d->contentH;
  }
  r.width = W;
  r.height = d->outH;
  return 0;
}

JobReply docPrepare(const String& mediaQuery, MediaProfile* m, int* outW, int* outH) {
  JobReply r;
  docFinish();
  logHeap("Document");
  s_doc = new (std::nothrow) DocJob();
  if (!s_doc) {
    fail(r, 503, "no memory");
    return r;
  }
  DocJob* d = s_doc;
  d->body = scratchMap(s_body, &d->bodyHandle);
  if (!d->body) {
    fail(r, 500, "scratch");
    return r;
  }
  // Everything but the images: those stay in flash (findBase64).
  JsonDocument filter;
  for (const char* k : { "media", "copies", "feed_mm", "shrink", "valign" }) filter[k] = true;
  JsonObject fi = filter["items"].add<JsonObject>();
  for (const char* k : { "type", "text", "size", "bold", "align", "wrap", "left", "right", "thickness", "dashed",
                         "mm", "dots", "data", "size_mm", "ecc", "format", "height_mm", "module" }) {
    fi[k] = true;
  }
  const DeserializationError e =
      deserializeJson(d->json, (const char*)d->body, s_bodyLen, DeserializationOption::Filter(filter));
  if (e == DeserializationError::NoMemory) {
    fail(r, 413, "too large");
    return r;
  }
  if (e || !d->json.is<JsonObject>() || !d->json["items"].is<JsonArray>()) {
    fail(r, 400, "bad json");
    return r;
  }
  String want = mediaQuery;
  if (want.isEmpty()) want = d->json["media"] | "";
  const int mc = jobMedia(want, &d->m);
  if (mc) {
    fail(r, mc, mc == 404 ? "unknown media" : "media mismatch");
    *m = d->m;
    return r;
  }
  *m = d->m;
  d->copies = d->json["copies"] | 1;
  if (d->copies < 1 || d->copies > 20) {
    fail(r, 400, "copies");
    return r;
  }
  d->shrink = d->json["shrink"] | false;
  const char* va = d->json["valign"] | "top";
  d->valign = !strcmp(va, "middle") || !strcmp(va, "center") ? DOC_MIDDLE : !strcmp(va, "bottom") ? DOC_BOTTOM : DOC_TOP;
  if (!d->json["feed_mm"].isNull() && d->m.kind == MEDIA_CONTINUOUS) {
    const float f = d->json["feed_mm"].as<float>();
    d->m.feed10 = f < 0 ? 0 : f > 50 ? 500 : (int)lroundf(f * 10);
  }
  if (buildItems(d, d->json["items"].as<JsonArrayConst>(), r)) return r;
  if (layoutDoc(d, r)) return r;
  *outW = d->g.layout_w;
  *outH = d->outH;
  logLine("Document: %d items, %d x %d dots (content %d), media %s", d->n, d->g.layout_w, d->outH, d->contentH,
          d->m.id);
  return r;
}

// Draws the frame of the test label over the rows that pass.
class BorderSink : public RowSink {
 public:
  BorderSink(RowSink& out, int w, int h) : _out(out), _w(w), _h(h) {}
  bool row(const uint8_t* bits) override {
    const int rb = rowBytes(_w);
    memcpy(s_rowA, bits, rb);
    if (_y < 3 || _y >= _h - 3) {
      bitsFill(s_rowA, _w, 0, _w);
    } else {
      bitsFill(s_rowA, _w, 0, 3);
      bitsFill(s_rowA, _w, _w - 3, 3);
    }
    _y++;
    return _out.row(s_rowA);
  }

 private:
  RowSink& _out;
  int _w, _h, _y = 0;
};

// All rows of the document in reading orientation into sink.
static bool emitDoc(DocJob* d, RowSink& sink) {
  const int W = d->g.layout_w;
  const int rb = rowBytes(W);
  int bandRows = BAND_BYTES / rb;
  if (bandRows < 1) bandRows = 1;
  uint8_t* band = (uint8_t*)malloc((size_t)bandRows * rb);
  uint8_t* img = (uint8_t*)malloc(rb);
  if (!band || !img) {
    free(band);
    free(img);
    logHeap("Document: no memory for the band");
    return false;
  }
  BorderSink bs(sink, W, d->outH);
  RowSink& out = d->border ? (RowSink&)bs : sink;
  // s_rowB is the shrink buffer; BorderSink uses s_rowA.
  const bool ok = docEmit(d->items, d->n, W, d->contentH, d->m.kind == MEDIA_LABEL ? d->g.layout_h : 0, d->valign,
                          d->shrink, out, band, bandRows, img, s_rowB);
  free(band);
  free(img);
  return ok;
}

bool docPreview(RowSink& sink) {
  return s_doc && emitDoc(s_doc, sink);
}

static JobReply printDoc(DocJob* d) {
  JobReply r;
  r.width = d->g.layout_w;
  r.height = d->outH;
  if (needsFrame(d->m)) {
    ScratchArea area;
    const size_t bytes = (size_t)rowBytes(d->g.layout_w) * d->g.layout_h;
    if (!scratchAlloc(SCRATCH_FRAME, bytes, &area)) {
      fail(r, 413, "too large");
      return r;
    }
    ScratchFrameSink fs(area, d->g.layout_w, d->g.layout_h);
    if (!emitDoc(d, fs) || !fs.finish()) {
      fail(r, 503, "no memory");
      return r;
    }
    printFrame(r, d->m, d->g, area, d->copies);
    return r;
  }
  const JobStatus st = jobBegin(d->m.handshake);
  if (st != JOB_OK) {
    r.result.status = st;
    fail(r, jobHttpStatus(st), jobErrorText(st));
    return r;
  }
  // A receipt longer than one page cannot be repeated with PRINT n: it is
  // drawn again for every copy.
  const bool redraw = d->m.kind == MEDIA_CONTINUOUS && d->outH > SEG_ROWS && d->copies > 1;
  const int rounds = redraw ? d->copies : 1;
  bool ok = true;
  for (int c = 0; c < rounds && ok; c++) {
    TsplSink ts(paramsFor(d->m, d->g, redraw ? 1 : d->copies), d->outH, writeToPrinter, nullptr);
    ok = emitDoc(d, ts) && ts.finish();
    r.pages += ts.pages();
  }
  fromResult(r, jobEnd(false));
  return r;
}

JobReply docPrint() {
  JobReply r;
  if (!s_doc) {
    fail(r, 500, "no document");
    return r;
  }
  r = printDoc(s_doc);
  logHeap("Document done");
  return r;
}

// ================================================================ test label

JobReply jobTestLabel(const MediaProfile& m, const String& ip, const String& host) {
  JobReply r;
  docFinish();
  DocJob* d = new (std::nothrow) DocJob();
  if (!d) {
    fail(r, 503, "no memory");
    return r;
  }
  d->m = m;
  d->g = mediaGeomOf(m);
  d->shrink = true;
  d->border = true;
  d->valign = DOC_MIDDLE;
  char size[48], net[64];
  const MediaGeom& g = d->g;
  if (m.kind == MEDIA_LABEL) {
    snprintf(size, sizeof(size), "%d,%d × %d,%d mm · %d × %d Punkte", m.width10 / 10, m.width10 % 10,
             m.length10 / 10, m.length10 % 10, g.layout_w, g.layout_h);
  } else {
    snprintf(size, sizeof(size), "%d,%d mm Endlos · %d Punkte", m.width10 / 10, m.width10 % 10, g.layout_w);
  }
  snprintf(net, sizeof(net), "%s · %s.local", ip.c_str(), host.c_str());
  const char* lines[] = { "Druckbrücke OK", m.name, size, net, "Firmware " BRIDGE_VERSION " · ÄÖÜß €" };
  // White above and below, inside the frame.
  d->items[d->n].type = DOC_FEED;
  d->items[d->n++].dots = 8;
  for (int i = 0; i < 5; i++) {
    DocItem& it = d->items[d->n++];
    it.type = DOC_TEXT;
    it.text = lines[i];
    it.align = DOC_CENTER;
    it.size = i == 0 ? 2 : 1;
    it.bold = i == 0;
  }
  d->items[d->n].type = DOC_FEED;
  d->items[d->n++].dots = 8;
  if (layoutDoc(d, r) == 0) r = printDoc(d);
  docFree(d->items, d->n);
  delete d;
  return r;
}

// ================================================================ calibrate

JobReply jobCalibrate(const MediaProfile& m, String* replyHex, String* replyText) {
  JobReply r;
  if (m.kind != MEDIA_LABEL) {
    fail(r, 400, "not a label roll");
    return r;
  }
  const JobStatus st = jobBegin(m.handshake);
  if (st != JOB_OK) {
    r.result.status = st;
    fail(r, jobHttpStatus(st), jobErrorText(st));
    return r;
  }
  char cmd[96];
  const int n = snprintf(cmd, sizeof(cmd), "SIZE %d.%d mm,%d.%d mm\r\nGAP %d.%d mm,0 mm\r\nGAPDETECT\r\n",
                         m.width10 / 10, m.width10 % 10, m.length10 / 10, m.length10 % 10, m.gap10 / 10,
                         m.gap10 % 10);
  printerRxClear();
  jobWrite((const uint8_t*)cmd, (size_t)n);
  logLine("Calibrate: GAPDETECT sent for %s, waiting for an answer", m.id);
  uint8_t reply[64];
  const size_t got = printerReadReply(reply, sizeof(reply), 8000);
  for (size_t i = 0; i < got; i++) {
    char h[4];
    snprintf(h, sizeof(h), "%02X", reply[i]);
    *replyHex += h;
    *replyText += (reply[i] >= 32 && reply[i] < 127) ? (char)reply[i] : '.';
  }
  logLine("Calibrate: %u bytes back: %s", (unsigned)got, replyHex->c_str());
  fromResult(r, jobEnd(false));
  return r;
}
