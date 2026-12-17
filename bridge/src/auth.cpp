#include "auth.h"

#include <Preferences.h>
#include <esp_random.h>

#include "auth_util.h"
#include "bridge.h"

static const char* NVS_NS = "bridge";
static const char* NVS_PW = "pw";
#define PW_BLOB_VERSION 1
#define LOCK_FIRST_MS   1000UL
#define LOCK_MAX_MS     30000UL

struct PwBlob {
  uint8_t  version;
  uint8_t  reserved;
  uint16_t iterations;
  uint8_t  salt[PW_SALT_LEN];
  uint8_t  hash[32];
};

static PwBlob   s_pw;
static bool     s_have = false;
// SHA-256 of the last Authorization header that was right: the page sends
// it with every request, and checking it again costs 1000 hashes each time.
static uint8_t  s_okHeader[32];
static bool     s_okValid = false;
static uint8_t  s_fails = 0;
static uint32_t s_lockUntil = 0;

void authBegin() {
  Preferences p;
  p.begin(NVS_NS, true);
  s_have = p.isKey(NVS_PW) && p.getBytesLength(NVS_PW) == sizeof(PwBlob) &&
           p.getBytes(NVS_PW, &s_pw, sizeof(PwBlob)) == sizeof(PwBlob) && s_pw.version == PW_BLOB_VERSION &&
           s_pw.iterations > 0;
  p.end();
  logLine("Auth: %s", s_have ? "password set" : "no password");
}

bool authHasPassword() {
  return s_have;
}

static bool locked() {
  return s_fails && (int32_t)(millis() - s_lockUntil) < 0;
}

uint32_t authRetryAfter() {
  if (!locked()) return 0;
  return (s_lockUntil - millis() + 999) / 1000;
}

static void failed(const String& from) {
  if (s_fails < 255) s_fails++;
  uint32_t ms = LOCK_FIRST_MS << (s_fails > 6 ? 5 : s_fails - 1);
  if (ms > LOCK_MAX_MS) ms = LOCK_MAX_MS;
  s_lockUntil = millis() + ms;
  logLine("Auth: wrong password from %s (%u in a row), next try in %lu s", from.c_str(), (unsigned)s_fails,
          (unsigned long)(ms / 1000));
}

static bool matches(const char* pw, size_t len) {
  uint8_t h[32];
  pwDigest(s_pw.salt, sizeof(s_pw.salt), pw, len, s_pw.iterations, h);
  const bool ok = digestEqual(h, s_pw.hash, 32);
  memset(h, 0, sizeof(h));
  return ok;
}

int authCheckPassword(const char* pw, const String& from) {
  if (!s_have) return 401;
  if (locked()) return 429;
  if (!matches(pw, strlen(pw))) {
    failed(from);
    return 401;
  }
  s_fails = 0;
  return 0;
}

int authCheckBasic(const String& header, const String& from) {
  if (!s_have || header.isEmpty()) return 401;
  uint8_t hh[32];
  sha256((const uint8_t*)header.c_str(), header.length(), hh);
  // The header that was right last time stays right, also while someone
  // else's wrong tries are locked out.
  if (s_okValid && digestEqual(hh, s_okHeader, 32)) return 0;
  if (locked()) return 429;
  char pw[PW_MAX + 1];
  const int n = basicPassword(header.c_str(), pw, sizeof(pw));
  const bool ok = n >= 0 && matches(pw, (size_t)n);
  memset(pw, 0, sizeof(pw));
  if (!ok) {
    failed(from);
    return 401;
  }
  if (s_fails) logLine("Auth: password right from %s", from.c_str());
  s_fails = 0;
  memcpy(s_okHeader, hh, 32);
  s_okValid = true;
  return 0;
}

bool authSetPassword(const char* pw) {
  PwBlob b;
  memset(&b, 0, sizeof(b));
  b.version = PW_BLOB_VERSION;
  b.iterations = PW_ITERATIONS;
  esp_fill_random(b.salt, sizeof(b.salt));
  pwDigest(b.salt, sizeof(b.salt), pw, strlen(pw), b.iterations, b.hash);
  Preferences p;
  p.begin(NVS_NS, false);
  const bool ok = p.putBytes(NVS_PW, &b, sizeof(b)) == sizeof(b);
  p.end();
  if (!ok) return false;
  s_pw = b;
  s_have = true;
  s_okValid = false;
  s_fails = 0;
  logLine("Auth: password set");
  return true;
}

void authClearPassword() {
  Preferences p;
  p.begin(NVS_NS, false);
  if (p.isKey(NVS_PW)) p.remove(NVS_PW);
  p.end();
  memset(&s_pw, 0, sizeof(s_pw));
  s_have = false;
  s_okValid = false;
  s_fails = 0;
  logLine("Auth: password removed");
}
