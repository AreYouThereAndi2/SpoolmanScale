"""Compile the production rules for the empty spool question and check when a
weighed spool counts as empty and when a refusal still holds
(services/empty_spool_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/empty_spool_rules.h"
#include <cassert>

int main() {
  // At or below the limit, negatives included.
  assert(emptySpoolIsEmpty(0.0f, 250.0f));
  assert(emptySpoolIsEmpty(10.0f, 250.0f));
  assert(emptySpoolIsEmpty(-15.0f, 250.0f));
  assert(!emptySpoolIsEmpty(10.5f, 250.0f));
  assert(!emptySpoolIsEmpty(800.0f, 250.0f));
  // No stored empty weight: never.
  assert(!emptySpoolIsEmpty(0.0f, 0.0f));

  // "Not now" holds for this spool at this reading.
  assert(emptySpoolRefused(7, 251.0f, 7, 250.0f));
  assert(emptySpoolRefused(7, 249.0f, 7, 250.0f));
  assert(!emptySpoolRefused(7, 253.0f, 7, 250.0f));
  assert(!emptySpoolRefused(8, 250.0f, 7, 250.0f));
  return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    cpp.write_text(source)
    exe = Path(tmp) / "t"
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Werror", f"-I{root / 'src'}", str(cpp), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("empty spool rules: ok")
