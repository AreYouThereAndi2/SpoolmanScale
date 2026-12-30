"""Compile the rules for "switch off after the print" (services/print_end_rules.h)
and check that a question box never treats the string Cancel, which is number
0 of the table, as "no button here"."""
import re
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/print_end_rules.h"
#include <cassert>

static PrintEnd run(PrintEndWait& w, const char* s) { return printEndLook(w, true, s); }

int main() {
  // Asked for before the print: an idle printer is not a finished one.
  PrintEndWait w{};
  for (int i = 0; i < 9; i++) assert(run(w, "IDLE") == PE_WAIT);
  assert(run(w, "FINISH") == PE_WAIT && run(w, "FINISH") == PE_WAIT);   // the print before
  assert(run(w, "PREPARE") == PE_WAIT && run(w, "RUNNING") == PE_WAIT);
  // A pause is no end, and neither is a single stray look or a lost printer.
  for (int i = 0; i < 9; i++) assert(run(w, "PAUSE") == PE_WAIT);
  assert(run(w, "IDLE") == PE_WAIT && run(w, "RUNNING") == PE_WAIT);
  for (int i = 0; i < 9; i++) assert(printEndLook(w, false, "FINISH") == PE_WAIT);
  for (int i = 0; i < 9; i++) assert(run(w, "") == PE_WAIT && run(w, "UNKNOWN") == PE_WAIT);
  assert(run(w, "FINISH") == PE_WAIT && run(w, "FINISH") == PE_DONE);

  PrintEndWait f{};
  run(f, "RUNNING");
  assert(run(f, "FAILED") == PE_WAIT && run(f, "FAILED") == PE_FAILED);
  return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    cpp, exe = Path(tmp) / "t.cpp", Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", str(root / "src"),
                    str(cpp), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

box = (root / "src/ui/question_box.cpp").read_text(encoding="utf-8")
assert re.search(r"if \(str < 0\) return;", box), "addButton() drops string 0, which is Cancel"
for path in (root / "src").rglob("*.cpp"):
    for call in re.findall(r"\b(?:showBox|questionBoxCreate)\(([^;]*)\);", path.read_text(encoding="utf-8")):
        assert not re.search(r",\s*0\s*(?:,|$)", call), f"{path.name}: use QB_NO_BUTTON instead of 0"
print("print end rules ok")
