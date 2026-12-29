"""Compile the rules that find the bay a spool was just put into and run them
through what a printer really reports, BamBuddy's known hiccups included
(services/ams_autobay_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/ams_autobay_rules.h"
#include <cassert>

static AutoBayWatch w;
static uint32_t t;

// One reading of printer 1's first unit, two seconds after the last one.
static AutoBayVerdict rd(const char* bays, bool detect, const AutoBay** hit = nullptr) {
  t += 2000;
  for (uint8_t i = 0; bays[i]; i++) autoBayFeed(w, 1, 0, i, bays[i] == 'x', t, detect);
  autoBayReadDone(w, 1);
  return autoBayVerdict(w, hit);
}
static void start() { autoBayReset(w); t = 0xFFFFF000u; }   // over the wrap

int main() {
  const AutoBay* hit = nullptr;

  // The plain case: bay 3 empty all along, filled after the lift.
  start();
  for (int i = 0; i < 3; i++) assert(rd("xx.x", false) == ABV_NONE);
  assert(rd("xx.x", true) == ABV_NONE);
  assert(rd("xxxx", true) == ABV_NONE);          // one reading is not enough
  assert(rd("xxxx", true, &hit) == ABV_ONE);
  assert(hit->printer_id == 1 && hit->ams_id == 0 && hit->tray_id == 2);

  // Swapped: the old spool comes out during the question, the new one goes in.
  start();
  rd("xxxx", false); rd("xxxx", true);
  rd("x.xx", true); rd("x.xx", true); rd("x.xx", true);
  assert(rd("xxxx", true) == ABV_NONE);
  assert(rd("xxxx", true, &hit) == ABV_ONE && hit->tray_id == 1);

  // One bay flickers empty for a single reading: nobody touched it.
  start();
  rd("xxxx", true); rd("xx.x", true);
  for (int i = 0; i < 5; i++) assert(rd("xxxx", true) == ABV_NONE);

  // A whole unit is cleared for a while and comes back (BamBuddy #3186),
  // whatever is left in it. Even when only one of the spools returns first.
  start();
  rd("x.x.", true); rd("x.x.", true); rd("x.x.", true);
  for (int i = 0; i < 20; i++) assert(rd("....", true) == ABV_NONE);
  for (int i = 0; i < 5; i++) assert(rd("x...", true) == ABV_NONE);
  for (int i = 0; i < 5; i++) assert(rd("x.x.", true) == ABV_NONE);
  // The bay that really was empty still works afterwards.
  rd("xxx.", true);
  assert(rd("xxx.", true, &hit) == ABV_ONE && hit->tray_id == 1);

  // Filled while the weighed spool still lies on the scale: another spool.
  start();
  rd("x...", false); rd("x...", false); rd("x...", false);
  rd("xx..", false); rd("xx..", false);
  assert(rd("xx..", true) == ABV_NONE);
  assert(rd("xx..", true) == ABV_NONE);
  // Seen once before the lift is not carried over either.
  rd("xx..", false); rd("xx.x", false);
  for (int i = 0; i < 4; i++) assert(rd("xx.x", true) == ABV_NONE);
  // The right one after it is found.
  rd("xxxx", true);
  assert(rd("xxxx", true, &hit) == ABV_ONE && hit->tray_id == 2);

  // Two at once: the user decides. One just behind the other as well.
  start();
  rd("....", true); rd("....", true); rd("....", true);
  rd("xx..", true);
  assert(rd("xx..", true) == ABV_SEVERAL);
  start();
  rd("....", true); rd("....", true); rd("....", true);
  rd("x...", true);
  assert(rd("xx..", true) == ABV_NONE);
  assert(rd("xx..", true) == ABV_SEVERAL);

  // The first reading already shows the spool: it proves nothing.
  start();
  for (int i = 0; i < 5; i++) assert(rd("x", true) == ABV_NONE);

  // Offline in between: starts over, so what went in meanwhile is not claimed.
  start();
  rd("x...", true); rd("x...", true); rd("x...", true);
  autoBayForget(w, 1);
  assert(w.count == 0);
  for (int i = 0; i < 5; i++) assert(rd("xx..", true) == ABV_NONE);

  // Two printers with the same bay numbers are kept apart, an AMS HT too.
  start();
  for (int i = 0; i < 4; i++) {
    t += 2000;
    autoBayFeed(w, 1, 0, 0, false, t, true);   autoBayReadDone(w, 1);
    autoBayFeed(w, 2, 0, 0, true, t, true);
    autoBayFeed(w, 2, 128, 0, false, t, true); autoBayReadDone(w, 2);
  }
  autoBayForget(w, 1);
  assert(w.count == 2);
  for (int i = 0; i < 2; i++) {
    t += 2000;
    autoBayFeed(w, 2, 128, 0, true, t, true); autoBayReadDone(w, 2);
  }
  assert(autoBayVerdict(w, &hit) == ABV_ONE);
  assert(hit->printer_id == 2 && hit->ams_id == 128);

  // Full: more bays than it holds are left out, nothing is written past it.
  start();
  for (int i = 0; i < 300; i++) autoBayFeed(w, i, 0, 0, false, t, true);
  assert(w.count == AUTOBAY_MAX);
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
                    f"-I{root / 'src'}", str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("ams autobay rules: ok")
