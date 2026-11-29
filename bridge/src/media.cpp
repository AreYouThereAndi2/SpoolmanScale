#include "media.h"

#include <Preferences.h>
#include <math.h>

#include "bridge.h"

static const char* NVS_NS = "bridge";
// 2 since 0.2.6 (sensor, mark10, markOffset10). Version 1 blobs, from 0.2.0
// to 0.2.5, are read and take the gap sensor; they are rewritten as version 2
// the next time the roll is saved.
#define BLOB_VERSION 2

struct MediaBlob {
  uint8_t version;
  MediaProfile p;
};

// The profile as 0.2.0 to 0.2.5 stored it.
struct MediaProfileV1 {
  char     id[25];
  char     name[MEDIA_NAME_MAX + 1];
  uint8_t  kind;
  uint16_t width10;
  uint16_t length10;
  uint16_t gap10;
  uint8_t  density;
  uint8_t  speed;
  uint16_t rotation;
  int16_t  xOffset;
  uint16_t feed10;
  bool     builtin;
  uint8_t  reserved;
};

struct MediaBlobV1 {
  uint8_t version;
  MediaProfileV1 p;
};

// The length tells the versions apart; 110 bytes is what 0.2.0 to 0.2.5
// wrote on the ESP32.
static_assert(sizeof(MediaBlobV1) == 110, "layout of the 0.2.x media blob");
static_assert(sizeof(MediaBlob) != sizeof(MediaBlobV1), "blob versions need different lengths");

static MediaProfile mk(const char* id, const char* name, uint8_t kind, int w10, int l10, int gap10,
                       int density, int rotation, int feed10) {
  MediaProfile p;
  memset(&p, 0, sizeof(p));
  strlcpy(p.id, id, sizeof(p.id));
  strlcpy(p.name, name, sizeof(p.name));
  p.kind = kind;
  p.width10 = w10;
  p.length10 = l10;
  p.gap10 = gap10;
  p.density = density;
  p.speed = 0;
  p.rotation = rotation;
  p.xOffset = -1;
  p.feed10 = feed10;
  p.builtin = true;
  p.sensor = SENSOR_GAP;
  p.mark10 = MEDIA_MARK_DEFAULT10;
  p.markOffset10 = 0;
  return p;
}

static MediaProfile builtinDefault(int i) {
  switch (i) {
    case 0: return mk("typonos-50x30", "TYPONOS 50 × 30", MEDIA_LABEL, 500, 300, 60, 10, 0, 0);
    case 1: return mk("dymo-99012", "Dymo 99012 (36 × 89)", MEDIA_LABEL, 360, 890, 50, 10, 90, 0);
    case 2: return mk("dymo-99015", "Dymo 99015 (54 × 70)", MEDIA_LABEL, 540, 700, 50, 10, 0, 0);
    default: return mk("receipt-50", "Kassenrolle 50 mm", MEDIA_CONTINUOUS, 500, 0, 0, 12, 0, 50);
  }
}

static MediaProfile s_builtin[MEDIA_BUILTINS];
static char s_customId[MEDIA_CUSTOM_MAX][25];   // "" = free slot
static char s_loaded[25];

static void key(char* out, char kind, int i) {
  snprintf(out, 8, "m%c%d", kind, i);
}

static bool loadBlobV1(Preferences& p, const char* k, MediaProfile* out) {
  MediaBlobV1 b;
  if (p.getBytes(k, &b, sizeof(b)) != sizeof(b) || b.version != 1) return false;
  memset(out, 0, sizeof(*out));
  memcpy(out->id, b.p.id, sizeof(out->id));
  memcpy(out->name, b.p.name, sizeof(out->name));
  out->id[sizeof(out->id) - 1] = '\0';
  out->name[sizeof(out->name) - 1] = '\0';
  out->kind = b.p.kind;
  out->width10 = b.p.width10;
  out->length10 = b.p.length10;
  out->gap10 = b.p.gap10;
  out->density = b.p.density;
  out->speed = b.p.speed;
  out->rotation = b.p.rotation;
  out->xOffset = b.p.xOffset;
  out->feed10 = b.p.feed10;
  out->builtin = b.p.builtin;
  // b.p.reserved held "handshake" up to 0.2.1: not a sensor.
  out->sensor = SENSOR_GAP;
  out->mark10 = MEDIA_MARK_DEFAULT10;
  out->markOffset10 = 0;
  return true;
}

static bool loadBlob(Preferences& p, const char* k, MediaProfile* out) {
  MediaBlob b;
  if (!p.isKey(k)) return false;
  const size_t len = p.getBytesLength(k);
  if (len == sizeof(MediaBlobV1)) return loadBlobV1(p, k, out);
  if (len != sizeof(b)) return false;
  if (p.getBytes(k, &b, sizeof(b)) != sizeof(b) || b.version != BLOB_VERSION) return false;
  if (b.p.sensor > SENSOR_MARK) b.p.sensor = SENSOR_GAP;
  b.p.id[sizeof(b.p.id) - 1] = '\0';
  b.p.name[sizeof(b.p.name) - 1] = '\0';
  *out = b.p;
  return true;
}

static bool saveBlob(const char* k, const MediaProfile& prof) {
  MediaBlob b;
  memset(&b, 0, sizeof(b));
  b.version = BLOB_VERSION;
  b.p = prof;
  Preferences p;
  p.begin(NVS_NS, false);
  const bool ok = p.putBytes(k, &b, sizeof(b)) == sizeof(b);
  p.end();
  return ok;
}

void mediaBegin() {
  Preferences p;
  p.begin(NVS_NS, true);
  char k[8];
  for (int i = 0; i < MEDIA_BUILTINS; i++) {
    s_builtin[i] = builtinDefault(i);
    key(k, 'b', i);
    MediaProfile stored;
    if (loadBlob(p, k, &stored) && !strcmp(stored.id, s_builtin[i].id)) {
      // Only what may be edited comes from NVS: a new firmware can correct
      // a built-in's size.
      MediaProfile& b = s_builtin[i];
      b.gap10 = stored.gap10;
      b.density = stored.density;
      b.speed = stored.speed;
      b.rotation = stored.rotation;
      b.xOffset = stored.xOffset;
      b.feed10 = stored.feed10;
      b.sensor = stored.sensor;
      b.mark10 = stored.mark10;
      b.markOffset10 = stored.markOffset10;
    }
  }
  int customs = 0;
  for (int i = 0; i < MEDIA_CUSTOM_MAX; i++) {
    key(k, 'c', i);
    MediaProfile c;
    s_customId[i][0] = '\0';
    if (loadBlob(p, k, &c)) {
      strlcpy(s_customId[i], c.id, sizeof(s_customId[i]));
      customs++;
    }
  }
  String loaded = p.isKey("loaded") ? p.getString("loaded", MEDIA_DEFAULT_ID) : String(MEDIA_DEFAULT_ID);
  p.end();
  strlcpy(s_loaded, loaded.c_str(), sizeof(s_loaded));
  MediaProfile tmp;
  if (!mediaFind(s_loaded, &tmp)) strlcpy(s_loaded, MEDIA_DEFAULT_ID, sizeof(s_loaded));
  logLine("Media: %d custom profile(s), loaded \"%s\"", customs, s_loaded);
}

static int builtinIndex(const char* id) {
  for (int i = 0; i < MEDIA_BUILTINS; i++)
    if (!strcmp(s_builtin[i].id, id)) return i;
  return -1;
}

static int customIndex(const char* id) {
  if (!id[0]) return -1;
  for (int i = 0; i < MEDIA_CUSTOM_MAX; i++)
    if (!strcmp(s_customId[i], id)) return i;
  return -1;
}

static bool loadCustom(int slot, MediaProfile* out) {
  char k[8];
  key(k, 'c', slot);
  Preferences p;
  p.begin(NVS_NS, true);
  const bool ok = loadBlob(p, k, out);
  p.end();
  return ok;
}

bool mediaFind(const char* id, MediaProfile* out) {
  const int b = builtinIndex(id);
  if (b >= 0) {
    *out = s_builtin[b];
    return true;
  }
  const int c = customIndex(id);
  return c >= 0 && loadCustom(c, out);
}

bool mediaAt(int index, MediaProfile* out) {
  if (index < 0) return false;
  if (index < MEDIA_BUILTINS) {
    *out = s_builtin[index];
    return true;
  }
  int k = index - MEDIA_BUILTINS;
  for (int i = 0; i < MEDIA_CUSTOM_MAX; i++) {
    if (!s_customId[i][0]) continue;
    if (k-- == 0) return loadCustom(i, out);
  }
  return false;
}

const char* mediaLoadedId() {
  return s_loaded;
}

bool mediaLoaded(MediaProfile* out) {
  if (mediaFind(s_loaded, out)) return true;
  *out = s_builtin[0];
  return true;
}

bool mediaSetLoaded(const char* id) {
  MediaProfile tmp;
  if (!mediaFind(id, &tmp)) return false;
  strlcpy(s_loaded, id, sizeof(s_loaded));
  Preferences p;
  p.begin(NVS_NS, false);
  p.putString("loaded", s_loaded);
  p.end();
  logLine("Media: loaded \"%s\"", s_loaded);
  return true;
}

MediaGeom mediaGeomOf(const MediaProfile& p) {
  return mediaGeom(p.kind, p.width10, p.length10, p.rotation, p.xOffset);
}

// ---------------------------------------------------------------- JSON

static void putMm(JsonObject o, const char* k, int tenths) {
  if (tenths % 10 == 0) o[k] = tenths / 10;
  else o[k] = tenths / 10.0;
}

void mediaToJson(const MediaProfile& p, JsonObject o) {
  const MediaGeom g = mediaGeomOf(p);
  const bool label = p.kind == MEDIA_LABEL;
  o["id"] = p.id;
  o["name"] = p.name;
  o["kind"] = label ? "label" : "continuous";
  putMm(o, "width_mm", p.width10);
  if (label) putMm(o, "length_mm", p.length10); else o["length_mm"] = nullptr;
  if (label) putMm(o, "gap_mm", p.gap10); else o["gap_mm"] = nullptr;
  if (label) {
    o["sensor"] = p.sensor == SENSOR_MARK ? "mark" : "gap";
    putMm(o, "mark_mm", p.mark10);
    putMm(o, "mark_offset_mm", p.markOffset10);
  } else {
    o["sensor"] = nullptr;
    o["mark_mm"] = nullptr;
    o["mark_offset_mm"] = nullptr;
  }
  o["density"] = p.density;
  if (p.speed) o["speed"] = p.speed; else o["speed"] = nullptr;
  o["rotation"] = p.rotation;
  o["x_offset_dots"] = g.x_offset;
  o["x_offset_auto"] = p.xOffset < 0;
  if (label) o["feed_mm"] = nullptr; else putMm(o, "feed_mm", p.feed10);
  o["builtin"] = p.builtin;
  o["printable_w_dots"] = g.printable_w;
  if (label) o["printable_h_dots"] = g.printable_h; else o["printable_h_dots"] = nullptr;
  o["layout_w_dots"] = g.layout_w;
  if (label) o["layout_h_dots"] = g.layout_h; else o["layout_h_dots"] = nullptr;
}

// Characters in a UTF-8 string (continuation bytes not counted).
static size_t utf8Chars(const char* s) {
  size_t n = 0;
  for (; *s; s++)
    if (((uint8_t)*s & 0xC0) != 0x80) n++;
  return n;
}

// A length in mm as tenths, within [lo, hi] mm. -1 when not a number or out
// of range.
static int mmField(JsonVariantConst v, float lo, float hi) {
  if (!v.is<float>() && !v.is<int>()) return -1;
  const float f = v.as<float>();
  if (!(f >= lo && f <= hi)) return -1;
  return (int)lroundf(f * 10);
}

// Whether the key is there at all (null counts: "speed": null resets).
static bool has(JsonObjectConst o, const char* k) {
  for (JsonPairConst kv : o)
    if (!strcmp(kv.key().c_str(), k)) return true;
  return false;
}

#define FAIL(f) do { *error = "invalid"; *field = f; return 400; } while (0)

int mediaApplyJson(MediaProfile& p, JsonObjectConst in, bool create, const char** error, const char** field) {
  // A built-in keeps its id, name, kind and size; sending them unchanged
  // is fine (a client may PUT back what it got).
  if (p.builtin) {
    MediaProfile cur = p;
    static const char* const RO[] = { "id", "name", "kind", "width_mm", "length_mm" };
    for (const char* k : RO) {
      JsonVariantConst v = in[k];
      if (!has(in, k)) continue;
      bool same = false;
      if (!strcmp(k, "id") || !strcmp(k, "name")) {
        same = v.is<const char*>() && !strcmp(v.as<const char*>(), !strcmp(k, "id") ? cur.id : cur.name);
      } else if (!strcmp(k, "kind")) {
        same = v.is<const char*>() && !strcmp(v.as<const char*>(), cur.kind == MEDIA_LABEL ? "label" : "continuous");
      } else if (!strcmp(k, "width_mm")) {
        same = mmField(v, 0, 1000) == cur.width10;
      } else {
        same = (cur.kind == MEDIA_CONTINUOUS && v.isNull()) || mmField(v, 0, 1000) == cur.length10;
      }
      if (!same) {
        *error = "read-only";
        *field = k;
        return 400;
      }
    }
  } else {
    if (has(in, "id") && create) {
      if (!in["id"].is<const char*>() || !mediaIdValid(in["id"].as<const char*>())) FAIL("id");
      strlcpy(p.id, in["id"].as<const char*>(), sizeof(p.id));
    }
    if (has(in, "name")) {
      const char* n = in["name"].is<const char*>() ? in["name"].as<const char*>() : "";
      if (!n[0] || utf8Chars(n) > 32 || strlen(n) > MEDIA_NAME_MAX) FAIL("name");
      strlcpy(p.name, n, sizeof(p.name));
    } else if (create) {
      FAIL("name");
    }
    if (has(in, "kind")) {
      const char* k = in["kind"] | "";
      if (!strcmp(k, "label")) p.kind = MEDIA_LABEL;
      else if (!strcmp(k, "continuous")) p.kind = MEDIA_CONTINUOUS;
      else FAIL("kind");
    }
    if (has(in, "width_mm")) {
      const int w = mmField(in["width_mm"], 10, 120);
      if (w < 0) FAIL("width_mm");
      p.width10 = w;
    } else if (create) {
      FAIL("width_mm");
    }
    if (p.kind == MEDIA_LABEL) {
      if (has(in, "length_mm")) {
        const int l = mmField(in["length_mm"], 5, 300);
        if (l < 0) FAIL("length_mm");
        p.length10 = l;
      } else if (create || p.length10 == 0) {
        FAIL("length_mm");
      }
    } else {
      p.length10 = 0;
    }
  }
  if (p.kind == MEDIA_LABEL && has(in, "gap_mm")) {
    const int g = mmField(in["gap_mm"], 0, 20);
    if (g < 0) FAIL("gap_mm");
    p.gap10 = g;
  }
  if (p.kind == MEDIA_LABEL && has(in, "sensor")) {
    const char* s = in["sensor"] | "";
    if (!strcmp(s, "gap")) p.sensor = SENSOR_GAP;
    else if (!strcmp(s, "mark")) p.sensor = SENSOR_MARK;
    else FAIL("sensor");
  }
  if (p.kind == MEDIA_LABEL && has(in, "mark_mm")) {
    const int v = mmField(in["mark_mm"], 0.5f, 20);
    if (v < 0) FAIL("mark_mm");
    p.mark10 = v;
  }
  if (p.kind == MEDIA_LABEL && has(in, "mark_offset_mm")) {
    const int v = mmField(in["mark_offset_mm"], 0, 50);
    if (v < 0) FAIL("mark_offset_mm");
    p.markOffset10 = v;
  }
  if (has(in, "density")) {
    if (!in["density"].is<int>() || in["density"].as<int>() < 0 || in["density"].as<int>() > 15) FAIL("density");
    p.density = in["density"].as<int>();
  }
  if (has(in, "speed")) {
    if (in["speed"].isNull()) {
      p.speed = 0;
    } else {
      if (!in["speed"].is<int>() || in["speed"].as<int>() < 1 || in["speed"].as<int>() > 15) FAIL("speed");
      p.speed = in["speed"].as<int>();
    }
  }
  if (has(in, "rotation")) {
    if (!in["rotation"].is<int>()) FAIL("rotation");
    p.rotation = in["rotation"].as<int>();
  }
  if (!mediaRotationValid(p.kind, p.rotation)) FAIL("rotation");
  if (has(in, "x_offset_dots")) {
    if (in["x_offset_dots"].isNull()) {
      p.xOffset = -1;
    } else {
      if (!in["x_offset_dots"].is<int>() || in["x_offset_dots"].as<int>() < 0) FAIL("x_offset_dots");
      p.xOffset = in["x_offset_dots"].as<int>();
    }
  }
  if (p.xOffset >= 0) {
    const MediaGeom g = mediaGeomOf(p);
    if (p.xOffset + g.printable_w > HEAD_DOTS) FAIL("x_offset_dots");
  }
  if (p.kind == MEDIA_CONTINUOUS && has(in, "feed_mm")) {
    const int f = mmField(in["feed_mm"], 0, 50);
    if (f < 0) FAIL("feed_mm");
    p.feed10 = f;
  }
  // "handshake" (up to 0.2.1) is accepted and ignored.
  return 0;
}

int mediaCreate(MediaProfile& p, const char** error) {
  int slot = -1;
  for (int i = 0; i < MEDIA_CUSTOM_MAX; i++) {
    if (!s_customId[i][0]) {
      slot = i;
      break;
    }
  }
  if (slot < 0) {
    *error = "too many";
    return 409;
  }
  MediaProfile tmp;
  if (p.id[0]) {
    if (mediaFind(p.id, &tmp)) {
      *error = "exists";
      return 409;
    }
  } else {
    char base[25];
    mediaSlug(p.name, base);
    strlcpy(p.id, base, sizeof(p.id));
    for (int n = 2; mediaFind(p.id, &tmp) && n < 100; n++) {
      char suffix[5];
      snprintf(suffix, sizeof(suffix), "-%d", n % 100);
      const size_t keep = strlen(base) < 24 - strlen(suffix) ? strlen(base) : 24 - strlen(suffix);
      memcpy(p.id, base, keep);
      strcpy(p.id + keep, suffix);
    }
  }
  p.builtin = false;
  char k[8];
  key(k, 'c', slot);
  if (!saveBlob(k, p)) {
    *error = "storage full";
    return 507;
  }
  strlcpy(s_customId[slot], p.id, sizeof(s_customId[slot]));
  logLine("Media: created \"%s\"", p.id);
  return 0;
}

bool mediaUpdate(const MediaProfile& p) {
  char k[8];
  const int b = builtinIndex(p.id);
  if (b >= 0) {
    key(k, 'b', b);
    if (!saveBlob(k, p)) return false;
    s_builtin[b] = p;
    return true;
  }
  const int c = customIndex(p.id);
  if (c < 0) return false;
  key(k, 'c', c);
  return saveBlob(k, p);
}

int mediaDelete(const char* id) {
  if (builtinIndex(id) >= 0) return 409;
  const int c = customIndex(id);
  if (c < 0) return 404;
  char k[8];
  key(k, 'c', c);
  Preferences p;
  p.begin(NVS_NS, false);
  if (p.isKey(k)) p.remove(k);
  p.end();
  s_customId[c][0] = '\0';
  logLine("Media: deleted \"%s\"", id);
  if (!strcmp(s_loaded, id)) mediaSetLoaded(MEDIA_DEFAULT_ID);
  return 0;
}

int mediaReset(const char* id, MediaProfile* out) {
  const int b = builtinIndex(id);
  if (b < 0) return customIndex(id) >= 0 ? 409 : 404;
  char k[8];
  key(k, 'b', b);
  Preferences p;
  p.begin(NVS_NS, false);
  if (p.isKey(k)) p.remove(k);
  p.end();
  s_builtin[b] = builtinDefault(b);
  *out = s_builtin[b];
  return 0;
}
