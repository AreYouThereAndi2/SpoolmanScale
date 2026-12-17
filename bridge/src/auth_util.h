#pragma once

// ============================================================
//  AUTH HELPERS
//
//  The pure parts of the admin password and the API keys: what a
//  password or a key of the user's own may look like, the password
//  digest and the "Authorization: Basic" header. No Arduino here,
//  so test code on a PC can build it (with OpenSSL's SHA-256
//  instead of mbedtls).
// ============================================================

#include <stddef.h>
#include <stdint.h>

#define PW_MIN        8
#define PW_MAX        64     // bytes (UTF-8)
#define KEY_OWN_MIN   12
#define KEY_OWN_MAX   64
#define PW_SALT_LEN   16
#define PW_ITERATIONS 1000

// A key the user chose: 12-64 printable ASCII characters, no spaces (it
// travels in an HTTP header and gets typed into other programs).
bool keySecretValid(const char* s);

// 8-64 bytes, no control characters. UTF-8 is allowed.
bool passwordValid(const char* s);

// SHA-256 of salt + password, then again iterations-1 times over the last
// digest + password: h1 = H(salt|pw), h(n+1) = H(h(n)|pw).
void pwDigest(const uint8_t* salt, size_t saltLen, const char* pw, size_t pwLen, uint16_t iterations, uint8_t out[32]);

void sha256(const uint8_t* data, size_t len, uint8_t out[32]);

// Equal in time independent of where the first difference is.
bool digestEqual(const uint8_t* a, const uint8_t* b, size_t n);

// The password out of "Basic base64(user:password)" (the scheme in any
// case). The user name is not checked. Returns the password's length, with
// out zero-terminated, or -1 for a header that is not Basic or does not
// decode, or a password longer than outSize-1.
int basicPassword(const char* header, char* out, size_t outSize);
