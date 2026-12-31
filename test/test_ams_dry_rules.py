"""Compile the rules of the AMS drying reminder (services/ams_dry_rules.h):
when it speaks up, and that it stays quiet otherwise."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/ams_dry_rules.h"
#include <cassert>

static AmsDryLook damp() { return {1, 0, 58, true, true, false, true}; }

int main() {
  const int P = amsDryPercent(ADR_50);
  assert(P == 50 && amsDryPercent(ADR_OFF) == 0 && amsDryPercent(9) == 0);

  AmsDryWatch w{};
  assert(!amsDryLook(w, damp(), P, 0) && amsDryLook(w, damp(), P, 1));   // the second look
  assert(!amsDryLook(w, damp(), 0, 2));                                  // switched off

  // One damp look from an open lid does not count.
  AmsDryWatch lid{};
  AmsDryLook dry = damp(); dry.humidity = 20;
  for (int i = 0; i < 6; i++) assert(!amsDryLook(lid, i % 2 ? dry : damp(), P, i));

  // Nothing to dry, or not now.
  AmsDryLook no[6] = {damp(), damp(), damp(), damp(), damp(), damp()};
  no[0].can_dry = false; no[1].holds_spool = false; no[2].printer_free = false;
  no[3].drying = true;   no[4].humidity = -1;       no[5].humidity = 49;
  for (const AmsDryLook& l : no) {
    AmsDryWatch x{};
    for (int i = 0; i < 9; i++) assert(!amsDryLook(x, l, P, i));
    assert(!amsDryStillDue(l, P));
  }

  // "Later": again after 12 hours, across the wrap of millis().
  const unsigned long t = (unsigned long)-1000;
  amsDryQuiet(*amsDryUnit(w, 1, 0, false), false, t);
  assert(!amsDryLook(w, damp(), P, t + 5000));
  assert(!amsDryLook(w, damp(), P, t + ADR_AGAIN_MS) && amsDryLook(w, damp(), P, t + ADR_AGAIN_MS + 1));

  // "OK": not before it was dry once. Another unit is not affected.
  amsDryQuiet(*amsDryUnit(w, 1, 0, false), true, 0);
  for (int i = 0; i < 9; i++) assert(!amsDryLook(w, damp(), P, i * ADR_AGAIN_MS));
  AmsDryLook other = damp(); other.printer_id = 2;
  assert(!amsDryLook(w, other, P, 0) && amsDryLook(w, other, P, 1));
  assert(!amsDryLook(w, dry, P, 5));
  assert(!amsDryLook(w, damp(), P, 6) && amsDryLook(w, damp(), P, 7));

  // Straight after a cycle it stays quiet for a while.
  AmsDryLook run = damp(); run.drying = true;
  assert(!amsDryLook(w, run, P, 100));
  assert(!amsDryLook(w, damp(), P, 200) && !amsDryLook(w, damp(), P, 300));

  // More units than there is room for: no reminder, no overrun.
  AmsDryWatch full{};
  for (int i = 1; i <= ADR_UNITS + 4; i++) {
    AmsDryLook l = damp(); l.printer_id = i;
    amsDryLook(full, l, P, 0);
    assert(amsDryLook(full, l, P, 1) == (i <= ADR_UNITS));
  }
  return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    cpp, exe = Path(tmp) / "t.cpp", Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(root / "src"),
                    str(cpp), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("ams dry rules ok")
