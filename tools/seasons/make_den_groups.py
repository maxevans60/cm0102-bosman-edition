#!/usr/bin/env python3
"""Makes src/recomp_rt/win/season_den_groups_table.c from docs/research/rules-0.6.0/den-swe-clubs.tsv (0.7.4 slice 15b).

Usage:
    python3 -I tools/seasons/make_den_groups.py            write the file
    python3 -I tools/seasons/make_den_groups.py --check    exit 1 when the file is not what den-swe-clubs.tsv would give

One row per club of a group of the Danish 2nd Divisions (2005/06 to 2020/21) that the season's database holds: the start
year, the group of the season's page (0 for group 1) and the name of its record (Windows-1252). A new game in that season
puts the club in that group (season_den_groups.c).
"""
import csv
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SRC = os.path.join(ROOT, "docs", "research", "rules-0.6.0", "den-swe-clubs.tsv")
OUT = os.path.join(ROOT, "src", "recomp_rt", "win", "season_den_groups_table.c")
LABEL = re.compile(r"Danish 2nd Division group ([123])$")


def quoted(name):
    out = ""
    for b in name.encode("cp1252"):
        out += chr(b) if 32 <= b < 127 and chr(b) not in '"\\' else "\\%03o" % b
    return '"' + out + '"'


def text():
    rows = []
    with open(SRC, newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE):
            m = LABEL.match(r["division"])
            if m and r["db_club"]:
                rows.append((int(r["season"][:4]), int(m.group(1)) - 1, r["db_club"]))
    if not rows:
        sys.exit("make_den_groups.py: no rows")
    lines = ["/* The real groups of the clubs of the Danish 2nd Divisions (season_den_second_plan.h). Made by",
             " * tools/seasons/make_den_groups.py from docs/research/rules-0.6.0/den-swe-clubs.tsv. Do not edit by hand. */",
             '#include "season_den_second_plan.h"', "", "const Den2Club season_den2_clubs[] = {"]
    lines += [f"    {{{y}, {g}, {quoted(n)}}}," for y, g, n in sorted(rows)]
    lines += ["};", f"const int season_den2_club_count = {len(rows)};", ""]
    return "\n".join(lines)


def main(argv):
    want = text()
    if "--check" in argv:
        have = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
        if have != want:
            print("make_den_groups.py: season_den_groups_table.c is not up to date")
            return 1
        print("make_den_groups.py: season_den_groups_table.c is up to date")
        return 0
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(want)
    print("make_den_groups.py: wrote " + OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
