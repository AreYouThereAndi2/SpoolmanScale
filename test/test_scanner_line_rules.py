"""Compile the scanner's line rules (hardware/scanner_line_rules.h): what counts
as text, and that the search reaches every speed and polarity once."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "hardware/scanner_line_rules.h"
#include <cassert>
#include <cstring>
static bool clean(const char* s) { return scannerTextClean(s, strlen(s)); }
int main() {
  assert(clean("http://192.168.0.2:8000/inventory?spool=56"));
  assert(clean("4066168012345") && clean("PLA Gr\xC3\xBCn") && clean("a\x1D" "b"));
  // Garbage from the logs, a lone high byte, a cut UTF-8 letter, a NUL.
  assert(!clean("\xB3\xB3#\xB3##8") && !clean("4\x0B" "a;") && !clean("abc\xC3"));
  assert(!scannerTextClean("ab\0cd", 5) && !scannerTextClean("", 0));

  // Round once through the list: every setting, none twice.
  ScannerLine l = SCANNER_LINES[0];
  int seen[SCANNER_LINE_COUNT] = {0};
  for (size_t i = 0; i < SCANNER_LINE_COUNT; i++, l = scannerLineAfter(l))
    for (size_t k = 0; k < SCANNER_LINE_COUNT; k++)
      if (SCANNER_LINES[k].baud == l.baud && SCANNER_LINES[k].inverted == l.inverted) seen[k]++;
  for (int s : seen) assert(s == 1);
  assert(l.baud == 9600 && !l.inverted);
  assert(scannerLineAfter({1234, false}).baud == 9600);
  // The odd one comes right after the factory setting.
  assert(scannerLineAfter({9600, false}).baud == SCANNER_BAUD_ODD);
  return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    src = Path(tmp) / "t.cpp"
    src.write_text(source, encoding="utf-8")
    exe = Path(tmp) / "t"
    subprocess.run(["g++", "-std=c++11", "-Wall", "-Wextra", "-Werror", "-I", str(root / "src"),
                    str(src), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("scanner line rules: ok")
