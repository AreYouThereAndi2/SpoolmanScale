#include "auth_util.h"

#include <string.h>

#if __has_include(<mbedtls/sha256.h>)
#include <mbedtls/sha256.h>
#define SHA_MBEDTLS 1
#else
#include <openssl/sha.h>
#endif

bool keySecretValid(const char* s) {
  const size_t n = strlen(s);
  if (n < KEY_OWN_MIN || n > KEY_OWN_MAX) return false;
  for (size_t i = 0; i < n; i++)
    if ((uint8_t)s[i] < 0x21 || (uint8_t)s[i] > 0x7E) return false;
  return true;
}

bool passwordValid(const char* s) {
  const size_t n = strlen(s);
  if (n < PW_MIN || n > PW_MAX) return false;
  for (size_t i = 0; i < n; i++)
    if ((uint8_t)s[i] < 0x20 || (uint8_t)s[i] == 0x7F) return false;
  return true;
}

void sha256(const uint8_t* data, size_t len, uint8_t out[32]) {
#ifdef SHA_MBEDTLS
  mbedtls_sha256(data, len, out, 0);
#else
  SHA256(data, len, out);
#endif
}

void pwDigest(const uint8_t* salt, size_t saltLen, const char* pw, size_t pwLen, uint16_t iterations, uint8_t out[32]) {
  // Salt or last digest (at most 32 bytes) followed by the password.
  uint8_t buf[32 + PW_MAX];
  if (saltLen > 32) saltLen = 32;
  if (pwLen > PW_MAX) pwLen = PW_MAX;
  memcpy(buf, salt, saltLen);
  memcpy(buf + saltLen, pw, pwLen);
  sha256(buf, saltLen + pwLen, out);
  memcpy(buf + 32, pw, pwLen);
  for (uint16_t i = 1; i < iterations; i++) {
    memcpy(buf, out, 32);
    sha256(buf, 32 + pwLen, out);
  }
  memset(buf, 0, sizeof(buf));
}

bool digestEqual(const uint8_t* a, const uint8_t* b, size_t n) {
  uint8_t diff = 0;
  for (size_t i = 0; i < n; i++) diff |= (uint8_t)(a[i] ^ b[i]);
  return diff == 0;
}

static int b64val(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

int basicPassword(const char* header, char* out, size_t outSize) {
  if (!header || !outSize) return -1;
  while (*header == ' ') header++;
  static const char SCHEME[] = "basic";
  for (size_t i = 0; i < sizeof(SCHEME) - 1; i++) {
    char c = header[i];
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (c != SCHEME[i]) return -1;
  }
  const char* p = header + sizeof(SCHEME) - 1;
  if (*p != ' ') return -1;
  while (*p == ' ') p++;
  // user:password decoded; "admin:" + 64 bytes fits with room.
  uint8_t dec[PW_MAX + 72];
  size_t n = 0;
  uint32_t acc = 0;
  int bits = 0;
  bool pad = false;
  for (; *p && *p != ' '; p++) {
    if (*p == '=') {
      pad = true;
      continue;
    }
    if (pad) return -1;  // data after padding
    const int v = b64val(*p);
    if (v < 0) return -1;
    acc = (acc << 6) | (uint32_t)v;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (n >= sizeof(dec)) return -1;
      dec[n++] = (uint8_t)(acc >> bits);
    }
  }
  while (*p == ' ') p++;
  if (*p) return -1;
  const uint8_t* colon = (const uint8_t*)memchr(dec, ':', n);
  if (!colon) return -1;
  const size_t pl = n - (size_t)(colon + 1 - dec);
  if (pl + 1 > outSize || memchr(colon + 1, 0, pl)) return -1;
  memcpy(out, colon + 1, pl);
  out[pl] = '\0';
  memset(dec, 0, sizeof(dec));
  return (int)pl;
}
