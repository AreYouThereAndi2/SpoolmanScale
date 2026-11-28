#include "scratch.h"

#include <Preferences.h>
#include <esp_partition.h>

#include "bridge.h"

#define SECTOR 4096
static const uint32_t REGION_START[2] = { 0, 32 * 1024 };
static const uint32_t REGION_SIZE[2]  = { 32 * 1024, 96 * 1024 };
static const char* RING_KEY[2] = { "ring_b", "ring_f" };

static const esp_partition_t* s_part = nullptr;
static uint32_t s_next[2] = { 0, 0 };   // next sector within the region

void scratchBegin() {
  s_part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
  if (!s_part || s_part->size < REGION_START[1] + REGION_SIZE[1]) {
    logLine("Scratch: no 128 kB data partition, turned labels and documents will fail");
    s_part = nullptr;
    return;
  }
  Preferences p;
  p.begin("bridge", true);
  for (int r = 0; r < 2; r++) s_next[r] = p.getUInt(RING_KEY[r], 0) % (REGION_SIZE[r] / SECTOR);
  p.end();
  logLine("Scratch: %u kB at 0x%06X", (unsigned)(s_part->size / 1024), (unsigned)s_part->address);
}

size_t scratchMax(ScratchRegion r) {
  return s_part ? REGION_SIZE[r] : 0;
}

bool scratchAlloc(ScratchRegion r, size_t size, ScratchArea* a) {
  if (!s_part || size == 0 || size > REGION_SIZE[r]) return false;
  const uint32_t sectors = (size + SECTOR - 1) / SECTOR;
  const uint32_t total = REGION_SIZE[r] / SECTOR;
  uint32_t first = s_next[r];
  if (first + sectors > total) first = 0;
  a->off = REGION_START[r] + first * SECTOR;
  a->size = size;
  const esp_err_t e = esp_partition_erase_range(s_part, a->off, sectors * SECTOR);
  if (e != ESP_OK) {
    logLine("Scratch: erase failed (%d)", (int)e);
    return false;
  }
  s_next[r] = (first + sectors) % total;
  Preferences p;
  p.begin("bridge", false);
  p.putUInt(RING_KEY[r], s_next[r]);
  p.end();
  return true;
}

bool scratchWrite(const ScratchArea& a, size_t pos, const void* data, size_t len) {
  if (!s_part || pos + len > a.size) return false;
  return esp_partition_write(s_part, a.off + pos, data, len) == ESP_OK;
}

const uint8_t* scratchMap(const ScratchArea& a, uint32_t* handle) {
  if (!s_part) return nullptr;
  const void* ptr = nullptr;
  esp_partition_mmap_handle_t h;
  if (esp_partition_mmap(s_part, a.off, a.size, ESP_PARTITION_MMAP_DATA, &ptr, &h) != ESP_OK) {
    logLine("Scratch: mmap failed");
    return nullptr;
  }
  *handle = (uint32_t)h;
  return (const uint8_t*)ptr;
}

void scratchUnmap(uint32_t handle) {
  esp_partition_munmap((esp_partition_mmap_handle_t)handle);
}

bool ScratchFrameSink::flush() {
  if (_n && _ok) _ok = scratchWrite(_a, _pos, _buf, _n);
  _pos += _n;
  _n = 0;
  return _ok;
}

bool ScratchFrameSink::row(const uint8_t* bits) {
  if (_y >= _h || !_ok) return _ok;
  const size_t rb = rowBytes(_w);
  for (size_t i = 0; i < rb;) {
    size_t k = sizeof(_buf) - _n;
    if (k > rb - i) k = rb - i;
    memcpy(_buf + _n, bits + i, k);
    _n += k;
    i += k;
    if (_n == sizeof(_buf) && !flush()) return false;
  }
  _y++;
  return _ok;
}

bool ScratchFrameSink::finish() {
  // An erased sector reads 0xFF, which would be black: the rest is written
  // white explicitly.
  uint8_t blank[64];
  memset(blank, 0, sizeof(blank));
  const size_t rb = rowBytes(_w);
  while (_y < _h && _ok) {
    for (size_t i = 0; i < rb && _ok; i += sizeof(blank)) {
      const size_t k = rb - i < sizeof(blank) ? rb - i : sizeof(blank);
      size_t done = 0;
      while (done < k) {
        size_t m = sizeof(_buf) - _n;
        if (m > k - done) m = k - done;
        memcpy(_buf + _n, blank, m);
        _n += m;
        done += m;
        if (_n == sizeof(_buf)) flush();
      }
    }
    _y++;
  }
  return flush();
}
