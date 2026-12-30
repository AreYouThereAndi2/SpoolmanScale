"""The AMS page has to show its bays whatever runs beside it. The tiles once
asked for internal RAM and were left out below its reserve, so with the bay
watch's 16 kB stack taken the page came up without a single bay. And a note
about the grid took the printer chip away, so nobody could tell whose AMS it
was. Reads the source without a compiler."""
import re
import sys
from pathlib import Path

root = Path(__file__).parents[1]
sys.path.insert(0, str(root / "scripts"))
import check_conventions as cc  # noqa: E402


def bodies(rel):
    source = cc.Source((root / rel).read_text(encoding="utf-8"))
    return {name: source.code[a + 1:b] for name, a, b in cc.find_functions(source.code)}


view = bodies("src/ui/ams_view.cpp")
card = bodies("src/ui/ams_detail_popup.cpp")
problems = []
for where, fns in (("ams_view", view), ("ams_detail_popup", card)):
    for name, body in fns.items():
        if re.search(r"\blvPoolHasRoomForRow\s*\(", body):
            problems.append(f"{where}: {name}() refuses to draw below the internal reserve")
if not re.search(r"\blvListRowFits\s*\(", view.get("layoutGrid", "")):
    problems.append("ams_view: layoutGrid() does not ask lvListRowFits()")
for name in ("layoutGrid", "tileClicked"):
    if re.search(r"\bsetStatus\s*\(", view.get(name, "setStatus(")):
        problems.append(f"ams_view: {name}() hides the printer chip, use setNote()")

for p in problems:
    print("FAIL", p)
sys.exit(1 if problems else 0)
