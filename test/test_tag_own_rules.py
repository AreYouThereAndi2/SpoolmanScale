"""Compile the production rule that decides whether "always write" may write
the tag on the reader without asking, and check that a maker's record, an
unreadable one, one not read yet and a tag without a UID are asked about, while
a blank tag and the scale's own records are written as before
(services/tag_own_rules.h)."""
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).parents[1]
source = r"""
#include "services/tag_own_rules.h"
#include <cassert>

static bool asks(const char* fmt, const char* sku = "", int id = 0) {
  return tagAlwaysWriteAsks(true, true, true, fmt, sku, id);
}

int main() {
  // Written as before: a blank tag, the scale's own records.
  assert(!asks("blank"));
  assert(!asks("ACE", "SM123"));
  assert(!asks("OpenSpool", "", 42));
  assert(!asks("FilaMan", "", 7));
  // A maker's record: an original ACE tag, an eSun or Elegoo OpenSpool tag.
  assert(asks("ACE", "AHYGKP-101"));
  assert(asks("ACE", "SM"));
  assert(asks("ACE", "SM12a"));
  assert(asks("ACE", ""));
  assert(asks("OpenSpool", "", 0));
  // Not readable, or not read yet.
  assert(asks("unknown"));
  assert(asks(""));
  assert(tagAlwaysWriteAsks(true, true, true, nullptr, nullptr, 0));
  // The cache holds another tag's read: asked.
  assert(tagAlwaysWriteAsks(true, true, false, "blank", "", 0));
  // No UID any more: asked.
  assert(tagAlwaysWriteAsks(false, false, false, "", "", 0));
  assert(tagAlwaysWriteAsks(false, true, true, "blank", "", 0));
  // Not an NTAG: nothing to protect here, the writer refuses it anyway.
  assert(!tagAlwaysWriteAsks(true, false, false, "", "", 0));

  assert(tagRecordIsOwn("ACE", "SM1", 0));
  assert(!tagRecordIsOwn("ACE", nullptr, 5));
  assert(tagRecordIsOwn("OpenSpool", nullptr, 5));
  return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / "t.cpp"
    binary = Path(tmp) / "t"
    cpp.write_text(source, encoding="utf-8")
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", f"-I{root / 'src'}", str(cpp), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("tag own rules: ok")
