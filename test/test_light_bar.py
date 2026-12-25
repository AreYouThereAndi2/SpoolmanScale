"""The status light's progress bar: one LED per quarter of a print."""
import os
import subprocess
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = r"""
#include <initializer_list>
#include <stdio.h>
#include "wire_frame.h"
int main() {
  // percent, then how many LEDs are full and how many faint
  const int CASES[][3] = { {0,0,1}, {1,0,1}, {24,0,1}, {25,1,1}, {49,1,1}, {50,2,1},
                           {75,3,1}, {99,3,1}, {100,4,0} };
  for (int level : {24, 90}) for (auto& c : CASES) {
    int full = 0, faint = 0;
    for (int i = 0; i < LIGHT_LEDS; i++) {
      const int v = lightBarLevel(i, c[0], level);
      if (v == level) full++;
      else if (v) faint++;
      if (v != level && i < full) { printf("%d%%: gap\n", c[0]); return 1; }
    }
    if (full != c[1] || faint != c[2]) { printf("%d%%: %d full, %d faint\n", c[0], full, faint); return 1; }
  }
  for (int i = 0; i < LIGHT_LEDS; i++) if (lightBarLevel(i, 60, 0)) { printf("lit while off\n"); return 1; }
  printf("ok\n");
  return 0;
}
"""
with tempfile.TemporaryDirectory() as d:
    src, exe = os.path.join(d, "t.cpp"), os.path.join(d, "t")
    open(src, "w").write(SRC)
    subprocess.run(["g++", "-std=c++17", "-Wall", "-I", os.path.join(ROOT, "shared"), src, "-o", exe], check=True)
    subprocess.run([exe], check=True)
