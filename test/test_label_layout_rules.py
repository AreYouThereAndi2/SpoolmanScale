"""Compile the production rules for the label's layout size and shape and
check them against the print bridge's rolls: which size each roll is laid
out at in reading orientation, the receipt roll at 30 mm, the limits, and
that 50 x 30 keeps the layout it always had (services/label_layout_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/label_layout_rules.h"
#include <cassert>

static bool size(LabelRollSpec r, uint16_t w, uint16_t h) {
  uint16_t lw = 0, lh = 0;
  return labelLayoutForRoll(r, &lw, &lh) && lw == w && lh == h;
}

int main() {
  // The built-ins as the bridge lists them, with and without its derived
  // sizes: the scale's own derivation must come to the same.
  assert(size({false, 50, 30, 0, 400, 240}, 400, 240));
  assert(size({false, 50, 30, 0, 0, 0}, 384, 240));       // head-wide: 384, not 400
  assert(size({false, 36, 89, 90, 712, 288}, 712, 288));
  assert(size({false, 36, 89, 90, 0, 0}, 712, 288));      // read landscape
  assert(size({false, 36, 89, 270, 0, 0}, 712, 288));
  assert(size({false, 36, 89, 0, 0, 0}, 288, 712));       // as fed: portrait
  assert(size({false, 54, 70, 0, 384, 560}, 384, 560));
  assert(size({false, 54, 70, 0, 0, 0}, 384, 560));
  assert(size({false, 54, 70, 180, 0, 0}, 384, 560));
  // A receipt roll: across the roll, 30 mm long, whatever it says.
  assert(size({true, 50, 0, 0, 384, 0}, 384, 240));
  assert(size({true, 58, 0, 0, 0, 0}, 384, 240));
  assert(size({true, 80, 0, 90, 640, 0}, 384, 240));
  assert(size({true, 38, 0, 0, 0, 0}, 304, 240));
  // A custom roll larger than the canvas may be: as wide as it is, as long
  // as the PSRAM allows; the bridge centres it.
  uint16_t w = 0, h = 0;
  assert(labelLayoutForRoll({false, 48, 300, 0, 0, 0}, &w, &h));
  assert(w == 384 && uint32_t(w) * h <= LABEL_LAYOUT_MAX_DOTS && h > 800);
  assert(labelLayoutForRoll({false, 48, 200, 90, 0, 0}, &w, &h));
  assert(w == LABEL_LAYOUT_MAX_W && uint32_t(w) * h <= LABEL_LAYOUT_MAX_DOTS);
  // Too small for anything.
  assert(!labelLayoutForRoll({false, 50, 5, 0, 0, 0}, &w, &h));
  assert(!labelLayoutForRoll({false, 0, 30, 0, 0, 0}, &w, &h));

  // The print size: the whole label, a share of it in the middle, or 50 x 30.
  LabelBox b = labelFitBox(712, 288, LABEL_FIT_FILL);
  assert(b.w == 712 && b.h == 288 && !b.x && !b.y && b.shape.side && b.shape.tall);
  b = labelFitBox(712, 288, LABEL_FIT_80);
  assert(b.w == 568 && b.h == 224 && b.x == 72 && b.y == 32 && b.shape.side && !b.shape.tall && b.shape.small == 1);
  b = labelFitBox(712, 288, LABEL_FIT_70);
  assert(b.w == 496 && b.h == 200 && b.shape.side);
  b = labelFitBox(712, 288, LABEL_FIT_50X30);
  assert(b.w == 400 && b.h == 240 && b.x == 156 && !b.shape.side && !b.shape.roomy);
  // A small label stays whole: its code has no dots to give away.
  for (uint8_t f = 0; f < LABEL_FIT_COUNT; f++) {
    b = labelFitBox(320, 240, f);
    assert(b.w == 320 && b.h == 240 && !b.x && !b.y);
    b = labelFitBox(240, 160, f);
    assert(b.w == 240 && b.h == 160);
  }
  b = labelFitBox(384, 560, LABEL_FIT_80);
  assert(b.w == 320 && b.h == 448 && b.x == 32 && b.y == 56);

  // 50 x 30 and the receipt label: today's layout, no extra lines.
  LabelShape s = labelShapeFor(400, 240);
  assert(!s.side && !s.tall && !s.roomy);
  s = labelShapeFor(384, 240);
  assert(!s.side && !s.tall && !s.roomy);
  s = labelShapeFor(320, 240);                  // 40 x 30 on the M220
  assert(!s.side && !s.tall && !s.roomy);
  // The Dymo 99012 read landscape: the code in its own column, large type.
  s = labelShapeFor(712, 288);
  assert(s.side && s.tall && s.roomy);
  // The Dymo 99015: portrait, large type, room for more lines.
  s = labelShapeFor(384, 560);
  assert(!s.side && s.tall && s.roomy);
  // A narrow flat strip is not "side": no room for the column.
  s = labelShapeFor(480, 160);
  assert(!s.side && !s.tall);
  return 0;
}
"""

with tempfile.TemporaryDirectory() as d:
    c = Path(d) / "t.cpp"
    exe = Path(d) / "t"
    c.write_text(source)
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Werror", "-I", str(root / "src"),
                    str(c), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("label layout rules: ok")
