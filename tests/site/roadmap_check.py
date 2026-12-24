"""The site and the README announce no plans: no milestone list, no project board, no version after the newest release."""
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parents[2]
ver = lambda s: tuple(int(n) for n in s.split("."))
newest = max(ver(v) for v in re.findall(r"^## (\d+\.\d+\.\d+)", (root / "CHANGELOG.md").read_text(encoding="utf-8"), re.M))
bad = []
for name in ("site/index.html", "README.md"):
    text = (root / name).read_text(encoding="utf-8")
    bad += ["%s: links to or reads %s" % (name, w) for w in ("/milestones", "milestones?", "/projects/") if w in text]
    bad += ["%s: names version %s, newer than the changelog" % (name, v)
            for v in re.findall(r"\b[Vv]ersion (\d+\.\d+\.\d+)", text) if ver(v) > newest and not v.startswith("3.9.")]   # 3.9.x: the original game
print("\n".join(bad) or "no plans on the site or in the README")
sys.exit(bool(bad))
