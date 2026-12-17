"""Compile the production rule that tells a Bambu chip of another spool from
the second chip of the spool the second tag question is about, and check that
the tray uuids decide where both are known and the data compare otherwise
(ui/second_tag_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "ui/second_tag_rules.h"
#include <cassert>

int main() {
  // Two tray uuids decide on their own: the same spool's other chip links
  // even when the data compare would object, another spool's chip of the
  // very same filament does not.
  const char* a = "D12461A84CE0476286B4E47FD62390C3";
  const char* b = "0A0B0C0D0E0F10111213141516171819";
  assert(!tag2BambuOtherSpool(a, a, true));
  assert(tag2BambuOtherSpool(a, b, false));
  // The spool's first tag was no Bambu tag: the data compare decides.
  assert(tag2BambuOtherSpool("", a, true));
  assert(!tag2BambuOtherSpool("", a, false));
  // The new chip's uuid did not read: the data compare decides as well.
  assert(tag2BambuOtherSpool(a, "", true));
  assert(!tag2BambuOtherSpool(a, "", false));
  // A cut tray uuid is no tray uuid.
  assert(!tag2BambuOtherSpool("D12461A8", a, false));
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", f"-I{root / 'src'}", str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("second tag rules: ok")
