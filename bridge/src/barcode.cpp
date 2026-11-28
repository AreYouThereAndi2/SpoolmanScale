#include "barcode.h"

#include <string.h>

// Code 128 symbols 0..105, 11 modules each, MSB = first module.
static const uint16_t C128[106] = {
  0x6CC, 0x66C, 0x666, 0x498, 0x48C, 0x44C, 0x4C8, 0x4C4,
  0x464, 0x648, 0x644, 0x624, 0x59C, 0x4DC, 0x4CE, 0x5CC,
  0x4EC, 0x4E6, 0x672, 0x65C, 0x64E, 0x6E4, 0x674, 0x76E,
  0x74C, 0x72C, 0x726, 0x764, 0x734, 0x732, 0x6D8, 0x6C6,
  0x636, 0x518, 0x458, 0x446, 0x588, 0x468, 0x462, 0x688,
  0x628, 0x622, 0x5B8, 0x58E, 0x46E, 0x5D8, 0x5C6, 0x476,
  0x776, 0x68E, 0x62E, 0x6E8, 0x6E2, 0x6EE, 0x758, 0x746,
  0x716, 0x768, 0x762, 0x71A, 0x77A, 0x642, 0x78A, 0x530,
  0x50C, 0x4B0, 0x486, 0x42C, 0x426, 0x590, 0x584, 0x4D0,
  0x4C2, 0x434, 0x432, 0x612, 0x650, 0x7BA, 0x614, 0x47A,
  0x53C, 0x4BC, 0x49E, 0x5E4, 0x4F4, 0x4F2, 0x7A4, 0x794,
  0x792, 0x6DE, 0x6F6, 0x7B6, 0x578, 0x51E, 0x45E, 0x5E8,
  0x5E2, 0x7A8, 0x7A2, 0x5DE, 0x5EE, 0x75E, 0x7AE, 0x684,
  0x690, 0x69C,
};
// Stop: 2331112, 13 modules.
static const uint16_t C128_STOP = 0x18EB;
#define C128_START_B 104
#define C128_START_C 105
#define C128_CODE_B  100
#define C128_CODE_C  99

struct Bits {
  uint8_t* buf;
  size_t cap;    // bytes
  int n;
  bool ok;
  void put(uint32_t pattern, int len) {
    for (int i = len - 1; i >= 0; i--) {
      if ((size_t)(n >> 3) >= cap) {
        ok = false;
        return;
      }
      const uint8_t m = (uint8_t)(0x80 >> (n & 7));
      if ((pattern >> i) & 1) buf[n >> 3] |= m;
      else buf[n >> 3] &= (uint8_t)~m;
      n++;
    }
  }
};

static int digitRun(const char* s) {
  int n = 0;
  while (s[n] >= '0' && s[n] <= '9') n++;
  return n;
}

int code128Encode(const char* data, uint8_t* modules, size_t cap) {
  const size_t len = strlen(data);
  if (len == 0 || len > CODE128_MAX_DATA) return 0;
  for (size_t i = 0; i < len; i++) {
    if ((uint8_t)data[i] < 32 || (uint8_t)data[i] > 126) return 0;
  }
  int syms[CODE128_MAX_DATA * 2 + 2];
  int ns = 0;
  // Set C pays off for 4 or more digits at the start or the end, 6 or more
  // in the middle; an odd run gives its first digit to set B.
  bool inC;
  const char* p = data;
  {
    const int run = digitRun(p);
    inC = run >= 4 && run % 2 == 0;
    syms[ns++] = inC ? C128_START_C : C128_START_B;
  }
  while (*p) {
    const int run = digitRun(p);
    if (inC) {
      if (run >= 2) {
        syms[ns++] = (p[0] - '0') * 10 + (p[1] - '0');
        p += 2;
        continue;
      }
      syms[ns++] = C128_CODE_B;
      inC = false;
      continue;
    }
    const bool atEnd = p[run] == '\0';
    if (run >= 6 || (run >= 4 && atEnd)) {
      if (run % 2 == 1) {
        syms[ns++] = *p - 32;
        p++;
      }
      syms[ns++] = C128_CODE_C;
      inC = true;
      continue;
    }
    syms[ns++] = *p - 32;
    p++;
  }
  int sum = syms[0];
  for (int i = 1; i < ns; i++) sum += syms[i] * i;
  syms[ns++] = sum % 103;
  Bits b = { modules, cap, 0, true };
  for (int i = 0; i < ns; i++) b.put(C128[syms[i]], 11);
  b.put(C128_STOP, 13);
  return b.ok ? b.n : 0;
}

// EAN: set A ("L"), its complement is set C ("R"), reversed set C is "G".
static const uint8_t EAN_L[10] = { 0x0D, 0x19, 0x13, 0x3D, 0x23, 0x31, 0x2F, 0x3B, 0x37, 0x0B };
// Which of the six left digits use G, by the first digit (bit 5 = digit 2).
static const uint8_t EAN_PARITY[10] = { 0x00, 0x0B, 0x0D, 0x0E, 0x13, 0x19, 0x1C, 0x15, 0x16, 0x1A };

static uint8_t rev7(uint8_t v) {
  uint8_t r = 0;
  for (int i = 0; i < 7; i++)
    if (v & (1 << i)) r |= (uint8_t)(1 << (6 - i));
  return r;
}

int ean13Check(const char* d) {
  int sum = 0;
  for (int i = 0; i < 12; i++) sum += (d[i] - '0') * ((i % 2) ? 3 : 1);
  return (10 - sum % 10) % 10;
}

int ean13Encode(const char* data, uint8_t* modules, size_t cap, char* digits13) {
  const size_t len = strlen(data);
  if (len != 12 && len != 13) return 0;
  for (size_t i = 0; i < len; i++) {
    if (data[i] < '0' || data[i] > '9') return 0;
  }
  char d[14];
  memcpy(d, data, 12);
  const int check = ean13Check(d);
  if (len == 13 && data[12] - '0' != check) return 0;
  d[12] = (char)('0' + check);
  d[13] = '\0';
  if (digits13) memcpy(digits13, d, 14);
  Bits b = { modules, cap, 0, true };
  b.put(0x5, 3);
  const uint8_t par = EAN_PARITY[d[0] - '0'];
  for (int i = 1; i <= 6; i++) {
    const uint8_t l = EAN_L[d[i] - '0'];
    const bool g = (par >> (6 - i)) & 1;
    b.put(g ? rev7((uint8_t)(~l & 0x7F)) : l, 7);
  }
  b.put(0x0A, 5);
  for (int i = 7; i <= 12; i++) b.put((uint8_t)(~EAN_L[d[i] - '0'] & 0x7F), 7);
  b.put(0x5, 3);
  return b.ok ? b.n : 0;
}
