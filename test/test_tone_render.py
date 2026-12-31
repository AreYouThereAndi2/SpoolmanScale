"""The scale's sounds: they fit, do not click and do not clip."""
import os
import subprocess
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = r"""
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include "hardware/tone_render.h"
#define CHECK(c) if (!(c)) { printf("sound %d peak %d: %s\n", id, peak, #c); return 1; }
int main() {
  static int16_t b[TONE_MAX_SAMPLES];
  for (int id = 0; id <= SOUND_COUNT; id++) for (int peak : {2000, 18000, 32767}) {
    const size_t n = toneRender((SoundId)id, peak, b, TONE_MAX_SAMPLES);
    if (id == SOUND_NONE || id == SOUND_COUNT) { CHECK(n == 0); continue; }
    CHECK(n > 0);
    CHECK(toneRender((SoundId)id, peak, b, n - 1) == 0);
    int top = 0;
    for (size_t i = 0; i < n; i++) if (abs(b[i]) > top) top = abs(b[i]);
    CHECK(top <= peak);
    if (id == SOUND_WAKE) { CHECK(top == 0); continue; }
    CHECK(top > peak * 9 / 10);
    for (int i = 0; i < TONE_RATE / 1000 * TONE_LEAD_MS; i++) CHECK(b[i] == 0);
    CHECK(b[n - 1] == 0);
    // Between two steps the level passes through silence.
    size_t steps, at = TONE_RATE / 1000 * TONE_LEAD_MS;
    const ToneStep* s = toneSteps((SoundId)id, &steps);
    for (size_t i = 0; i < steps; i++) { CHECK(b[at] == 0); at += TONE_RATE / 1000 * s[i].ms; CHECK(b[at - 1] == 0); }
    CHECK(at == n);
  }
  // The numbers go over the cable: a bridge knows them by heart.
  static_assert(SOUND_TAG == 2 && SOUND_GOOD == 3 && SOUND_WARN == 4 && SOUND_BAD == 5, "renumbered");
  static_assert(VOLUME_QUIET == 1 && VOLUME_NORMAL == 2 && VOLUME_LOUD == 3, "renumbered");
  puts("ok");
}
"""

with tempfile.TemporaryDirectory() as d:
    cpp, exe = os.path.join(d, "t.cpp"), os.path.join(d, "t")
    open(cpp, "w").write(SRC)
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Werror", "-I", os.path.join(ROOT, "src"), "-I", os.path.join(ROOT, "shared"), cpp, "-o", exe], check=True)
    subprocess.run([exe], check=True)
