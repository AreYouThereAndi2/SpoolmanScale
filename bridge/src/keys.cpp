#include "keys.h"

#include <Preferences.h>
#include <esp_random.h>
#include <time.h>

#include "auth.h"
#include "auth_util.h"
#include "bridge.h"

static const char* NVS_NS = "bridge";
#define BLOB_VERSION 1
#define SECRET_LEN 32
#define LEGACY_NAME "Standard"
// "Last used" goes to NVS at most this often; between, it lives in RAM.
#define SAVE_EVERY_MS (15UL * 60 * 1000)

struct ApiKey {
  uint8_t  version;
  char     id[9];
  char     name[65];
  uint8_t  scopes;
  uint8_t  hash[32];
  uint32_t created;     // Unix time, 0 unknown
  uint32_t lastUsed;
};

static ApiKey   s_keys[KEYS_MAX];
static bool     s_used[KEYS_MAX];
static bool     s_dirty[KEYS_MAX];
static uint32_t s_lastSave = 0;

static void slotKey(char* out, int i) {
  snprintf(out, 8, "k%d", i % KEYS_MAX);
}

static void sha(const String& s, uint8_t out[32]) {
  sha256((const uint8_t*)s.c_str(), s.length(), out);
}

static uint32_t now() {
  const time_t t = time(nullptr);
  // Before NTP answered the clock starts at 1970.
  return t > 1700000000 ? (uint32_t)t : 0;
}

static bool save(int i) {
  char k[8];
  slotKey(k, i);
  Preferences p;
  p.begin(NVS_NS, false);
  bool ok = true;
  if (s_used[i]) ok = p.putBytes(k, &s_keys[i], sizeof(ApiKey)) == sizeof(ApiKey);
  else if (p.isKey(k)) p.remove(k);
  p.end();
  s_dirty[i] = false;
  return ok;
}

int keysCount() {
  int n = 0;
  for (int i = 0; i < KEYS_MAX; i++) n += s_used[i];
  return n;
}

int keysAdminCount() {
  int n = 0;
  for (int i = 0; i < KEYS_MAX; i++) n += s_used[i] && (s_keys[i].scopes & SCOPE_ADMIN);
  return n;
}

static int freeSlot() {
  for (int i = 0; i < KEYS_MAX; i++)
    if (!s_used[i]) return i;
  return -1;
}

static int findId(const char* id) {
  for (int i = 0; i < KEYS_MAX; i++)
    if (s_used[i] && !strcmp(s_keys[i].id, id)) return i;
  return -1;
}

static void newId(char* out) {
  do {
    snprintf(out, 9, "%08lx", (unsigned long)esp_random());
  } while (findId(out) >= 0);
}

static int addKey(const char* name, uint8_t scopes, const String& secret) {
  const int i = freeSlot();
  if (i < 0) return -1;
  ApiKey& k = s_keys[i];
  memset(&k, 0, sizeof(k));
  k.version = BLOB_VERSION;
  newId(k.id);
  strlcpy(k.name, name, sizeof(k.name));
  k.scopes = scopes;
  sha(secret, k.hash);
  k.created = now();
  s_used[i] = true;
  if (!save(i)) {
    s_used[i] = false;
    return -1;
  }
  return i;
}

void keysBegin() {
  Preferences p;
  p.begin(NVS_NS, true);
  char k[8];
  for (int i = 0; i < KEYS_MAX; i++) {
    slotKey(k, i);
    s_used[i] = p.isKey(k) && p.getBytesLength(k) == sizeof(ApiKey) && p.getBytes(k, &s_keys[i], sizeof(ApiKey)) == sizeof(ApiKey) &&
                s_keys[i].version == BLOB_VERSION;
    if (s_used[i]) {
      s_keys[i].id[8] = '\0';
      s_keys[i].name[64] = '\0';
    }
  }
  const String legacy = p.isKey("key") ? p.getString("key", "") : String();
  p.end();
  if (!legacy.isEmpty()) {
    // v0.1.0 had one key in plain text. It becomes the admin key
    // "Standard" with the same secret, so every client keeps working.
    if (keysCount() == 0) addKey(LEGACY_NAME, SCOPE_ADMIN | SCOPE_PRINT, legacy);
    Preferences w;
    w.begin(NVS_NS, false);
    w.remove("key");
    w.end();
    logLine("Keys: v0.1.0 API key moved to key \"%s\"", LEGACY_NAME);
  }
  logLine("Keys: %d", keysCount());
}

void keysLoop() {
  if (millis() - s_lastSave < SAVE_EVERY_MS) return;
  s_lastSave = millis();
  for (int i = 0; i < KEYS_MAX; i++)
    if (s_used[i] && s_dirty[i]) save(i);
}

int keysCheck(const String& presented, uint8_t scope) {
  if (presented.isEmpty() || keysCount() == 0) return 401;
  uint8_t h[32];
  sha(presented, h);
  int match = -1;
  for (int i = 0; i < KEYS_MAX; i++) {
    if (!s_used[i]) continue;
    // Constant time over the hash, so the answer time tells nothing.
    if (digestEqual(h, s_keys[i].hash, 32)) match = i;
  }
  if (match < 0) return 401;
  ApiKey& k = s_keys[match];
  const uint32_t t = now();
  if (t) {
    k.lastUsed = t;
    s_dirty[match] = true;
  }
  const uint8_t have = (k.scopes & SCOPE_ADMIN) ? (SCOPE_ADMIN | SCOPE_PRINT) : k.scopes;
  return (have & scope) == scope ? 0 : 403;
}

static void timeJson(JsonObject o, const char* field, uint32_t t) {
  if (!t) {
    o[field] = nullptr;
    return;
  }
  char buf[24];
  const time_t tt = t;
  struct tm tm;
  gmtime_r(&tt, &tm);
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
  o[field] = buf;
}

static void keyJson(const ApiKey& k, JsonObject o) {
  o["id"] = k.id;
  o["name"] = k.name;
  JsonArray s = o["scopes"].to<JsonArray>();
  if (k.scopes & SCOPE_PRINT) s.add("print");
  if (k.scopes & SCOPE_ADMIN) s.add("admin");
  timeJson(o, "created", k.created);
  timeJson(o, "last_used", k.lastUsed);
}

void keysListJson(JsonArray out) {
  for (int i = 0; i < KEYS_MAX; i++)
    if (s_used[i]) keyJson(s_keys[i], out.add<JsonObject>());
}

// Scopes from ["print"], ["admin"] or both. 0 when invalid.
static uint8_t parseScopes(JsonVariantConst v) {
  if (!v.is<JsonArrayConst>()) return 0;
  uint8_t s = 0;
  for (JsonVariantConst e : v.as<JsonArrayConst>()) {
    const char* t = e | "";
    if (!strcmp(t, "print")) s |= SCOPE_PRINT;
    else if (!strcmp(t, "admin")) s |= SCOPE_ADMIN;
    else return 0;
  }
  return s;
}

static bool nameOk(const char* n) {
  size_t chars = 0;
  for (const char* p = n; *p; p++)
    if (((uint8_t)*p & 0xC0) != 0x80) chars++;
  return n[0] && chars <= 32 && strlen(n) <= 64;
}

// The secret of "in" ("key"): absent or null for a random one. 0, or 400
// "key" when it is not a valid own key, 409 "key exists" when another key
// (not slot "except") has the same secret.
static int ownSecret(JsonObjectConst in, int except, String* secret, const char** error) {
  JsonVariantConst v = in["key"];
  if (v.isNull()) return 0;
  const char* s = v.is<const char*>() ? v.as<const char*>() : "";
  if (!keySecretValid(s)) {
    *error = "key";
    return 400;
  }
  uint8_t h[32];
  sha256((const uint8_t*)s, strlen(s), h);
  for (int i = 0; i < KEYS_MAX; i++) {
    if (s_used[i] && i != except && digestEqual(h, s_keys[i].hash, 32)) {
      *error = "key exists";
      return 409;
    }
  }
  *secret = s;
  return 0;
}

int keysCreate(JsonObjectConst in, JsonObject out, const char** error) {
  const char* name = in["name"] | "";
  if (!nameOk(name)) {
    *error = "name";
    return 400;
  }
  const uint8_t scopes = parseScopes(in["scopes"]);
  if (!scopes) {
    *error = "scopes";
    return 400;
  }
  if (!(scopes & SCOPE_ADMIN) && keysAdminCount() == 0 && !authHasPassword()) {
    // The first key must be able to manage the rest (or the password does).
    *error = "admin key first";
    return 409;
  }
  if (freeSlot() < 0) {
    *error = "too many";
    return 409;
  }
  String secret;
  const int sc = ownSecret(in, -1, &secret, error);
  if (sc) return sc;
  const bool own = !secret.isEmpty();
  if (!own) {
    static const char ALPHA[] = "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";
    char buf[SECRET_LEN + 1];
    for (int i = 0; i < SECRET_LEN; i++) buf[i] = ALPHA[esp_random() % (sizeof(ALPHA) - 1)];
    buf[SECRET_LEN] = '\0';
    secret = buf;
  }
  const int i = addKey(name, scopes, secret);
  if (i < 0) {
    *error = "storage full";
    return 507;
  }
  keyJson(s_keys[i], out);
  out["key"] = secret;
  logLine("Keys: created \"%s\" (%s, %s)", s_keys[i].name, (scopes & SCOPE_ADMIN) ? "admin" : "print",
          own ? "own secret" : "random");
  return 0;
}

int keysUpdate(const char* id, JsonObjectConst in, JsonObject out, const char** error) {
  const int i = findId(id);
  if (i < 0) {
    *error = "not found";
    return 404;
  }
  ApiKey k = s_keys[i];
  if (!in["name"].isNull()) {
    const char* n = in["name"] | "";
    if (!nameOk(n)) {
      *error = "name";
      return 400;
    }
    strlcpy(k.name, n, sizeof(k.name));
  }
  if (!in["scopes"].isNull()) {
    k.scopes = parseScopes(in["scopes"]);
    if (!k.scopes) {
      *error = "scopes";
      return 400;
    }
    if (!(k.scopes & SCOPE_ADMIN) && (s_keys[i].scopes & SCOPE_ADMIN) && keysAdminCount() == 1 &&
        !authHasPassword()) {
      *error = "last admin key";
      return 409;
    }
  }
  String secret;
  const int sc = ownSecret(in, i, &secret, error);
  if (sc) return sc;
  if (!secret.isEmpty()) sha(secret, k.hash);
  const ApiKey before = s_keys[i];
  s_keys[i] = k;
  if (!save(i)) {
    s_keys[i] = before;
    *error = "storage full";
    return 507;
  }
  if (!secret.isEmpty()) logLine("Keys: new secret for \"%s\"", k.name);
  keyJson(s_keys[i], out);
  return 0;
}

int keysDelete(const char* id, const char** error) {
  const int i = findId(id);
  if (i < 0) {
    *error = "not found";
    return 404;
  }
  if ((s_keys[i].scopes & SCOPE_ADMIN) && keysAdminCount() == 1 && keysCount() > 1 && !authHasPassword()) {
    *error = "last admin key";
    return 409;
  }
  s_used[i] = false;
  save(i);
  logLine("Keys: deleted \"%s\"", s_keys[i].name);
  return 0;
}

int keysSetLegacy(const String& secret) {
  int idx = -1;
  for (int i = 0; i < KEYS_MAX; i++)
    if (s_used[i] && !strcmp(s_keys[i].name, LEGACY_NAME)) idx = i;
  if (secret.isEmpty()) {
    if (idx < 0) return 0;
    const char* err;
    return keysDelete(s_keys[idx].id, &err);
  }
  if (idx >= 0) {
    sha(secret, s_keys[idx].hash);
    s_keys[idx].scopes = SCOPE_ADMIN | SCOPE_PRINT;
    return save(idx) ? 0 : 507;
  }
  return addKey(LEGACY_NAME, SCOPE_ADMIN | SCOPE_PRINT, secret) >= 0 ? 0 : 409;
}

void keysDeleteAll() {
  Preferences p;
  p.begin(NVS_NS, false);
  char k[8];
  for (int i = 0; i < KEYS_MAX; i++) {
    slotKey(k, i);
    if (p.isKey(k)) p.remove(k);
    s_used[i] = false;
    s_dirty[i] = false;
  }
  if (p.isKey("key")) p.remove("key");
  p.end();
  logLine("Keys: all deleted");
}
