"""Compile the frames of the cable between scale and print bridge
(shared/wire_frame.h) and the DHT11 decoding (bridge/src/dht11_rules.h) with
the host compiler: round trips of every size, every single damaged byte,
boot chatter before a frame, a frame that stops half way, a wrong length,
the hello, and the sensor's edge times with jitter, wrong checksums and
frost."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]

source = r"""
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include "wire_frame.h"
#include "dht11_rules.h"

static int frames(WireParser& p, const std::vector<uint8_t>& bytes, uint32_t now, int* damaged = nullptr) {
  int n = 0;
  for (uint8_t b : bytes) {
    const WireFeed f = p.feed(b, now);
    if (f == WIRE_FRAME) n++;
    if (f == WIRE_DAMAGED && damaged) (*damaged)++;
  }
  return n;
}

static std::vector<uint8_t> make(uint8_t type, uint8_t seq, const std::vector<uint8_t>& d) {
  std::vector<uint8_t> out(d.size() + WIRE_OVERHEAD);
  assert(wireEncode(type, seq, d.data(), d.size(), out.data()) == out.size());
  return out;
}

static void edges(const uint8_t* b, uint32_t* t, int jitter) {
  uint32_t at = 0xFFFFFF00u;   // the clock runs over in the middle
  t[0] = at;
  t[1] = at += 160;
  for (int i = 0; i < 40; i++) {
    const bool one = b[i / 8] >> (7 - i % 8) & 1;
    at += (one ? 120 : 78) + (i % 2 ? jitter : -jitter);
    t[i + 2] = at;
  }
}

int main() {
  // CRC-16/CCITT-FALSE, the published check value.
  uint16_t crc = 0xFFFF;
  for (const char* c = "123456789"; *c; c++) crc = wireCrc(crc, (uint8_t)*c);
  assert(crc == 0x29B1);

  static WireParser p;
  for (size_t len : {0, 1, 255, 256, 511, 512}) {
    std::vector<uint8_t> d(len);
    d.reserve(1);   // no null pointer for the empty one
    for (size_t i = 0; i < len; i++) d[i] = (uint8_t)(i * 7 + 0xA5);
    assert(frames(p, make(WIRE_DATA, 9, d), 0) == 1);
    assert(p.type == WIRE_DATA && p.seq == 9 && p.len == len);
    assert(!memcmp(p.payload, d.data(), len) && p.payload[len] == 0);
  }
  uint8_t big[WIRE_PAYLOAD_MAX + 1 + WIRE_OVERHEAD] = {};
  assert(wireEncode(WIRE_DATA, 0, big, WIRE_PAYLOAD_MAX + 1, big) == 0);

  // One wrong byte anywhere: never a frame, and the next one arrives after
  // the pause that follows.
  const std::vector<uint8_t> good = make(WIRE_REQUEST, 3, {1, 2, 3, WIRE_START, 5, 6, 7, 8});
  uint32_t now = 1000;
  for (size_t i = 0; i < good.size(); i++) {
    std::vector<uint8_t> bad = good;
    bad[i] ^= 0x10;
    assert(frames(p, bad, now) == 0);
    now += WIRE_GAP_MS + 1;
    assert(frames(p, good, now) == 1);
  }

  // Boot chatter first, and half a frame that never ends.
  const char* boot = "ets Jul 29 2019 12:21:46\r\nrst:0x1 (POWERON_RESET)\r\n";
  std::vector<uint8_t> s(boot, boot + strlen(boot));
  s.insert(s.end(), good.begin(), good.end());
  assert(frames(p, s, now) == 1);
  assert(frames(p, std::vector<uint8_t>(good.begin(), good.begin() + 9), now) == 0);
  assert(frames(p, good, now + WIRE_GAP_MS + 1) == 1);

  // Two in one go.
  s = good;
  s.insert(s.end(), good.begin(), good.end());
  assert(frames(p, s, now + 500) == 2);

  WireHello h = {}, back = {};
  h.protocol = WIRE_PROTOCOL; h.climate = true; h.temp_deci = -35; h.rh_deci = 455;
  strcpy(h.version, "0.3.0");
  uint8_t buf[WIRE_HELLO_MIN + sizeof(h.version)];
  size_t n = wireHelloPack(h, buf);
  assert(wireHelloUnpack(buf, n, &back));
  assert(back.climate && back.temp_deci == -35 && back.rh_deci == 455 && !strcmp(back.version, "0.3.0"));
  assert(!wireHelloUnpack(buf, WIRE_HELLO_MIN - 1, &back));
  buf[0] = WIRE_PROTOCOL + 1;
  assert(!wireHelloUnpack(buf, n, &back));

  uint32_t t[DHT11_EDGES];
  Dht11Reading r;
  const uint8_t room[5] = {45, 0, 22, 5, 72};
  for (int j : {0, 5, 12}) {
    edges(room, t, j);
    assert(dht11Decode(t, DHT11_EDGES, &r) && r.temp_deci == 225 && r.rh_deci == 450);
  }
  assert(!dht11Decode(t, DHT11_EDGES - 1, &r));
  const uint8_t frost[5] = {60, 0, 3, 0x84, (uint8_t)(60 + 3 + 0x84)};
  edges(frost, t, 0);
  assert(dht11Decode(t, DHT11_EDGES, &r) && r.temp_deci == -34);
  const uint8_t sum[5] = {45, 0, 22, 5, 73};
  edges(sum, t, 0);
  assert(!dht11Decode(t, DHT11_EDGES, &r));
  const uint8_t dead[5] = {0, 0, 0, 0, 0};   // a line held low sums up too
  edges(dead, t, 0);
  assert(!dht11Decode(t, DHT11_EDGES, &r));
  edges(room, t, 0);
  t[20] += 90;                               // an edge the radio delayed
  assert(!dht11Decode(t, DHT11_EDGES, &r));
  puts("ok");
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
                    "-I", str(root / "shared"), "-I", str(root / "bridge" / "src"), str(cpp), "-o", str(binary)],
                   check=True)
    subprocess.run([str(binary)], check=True)
print("Bridge cable and DHT11 tests: PASS")
