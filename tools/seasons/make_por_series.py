#!/usr/bin/env python3
"""Makes src/recomp_rt/win/season_por_series_table.c from docs/research/rules-0.6.0/por-clubs.tsv (0.7.4 slice 12c).

Usage:
    python3 -I tools/seasons/make_por_series.py            write the file
    python3 -I tools/seasons/make_por_series.py --check    exit 1 when the file is not what por-clubs.tsv would give

One row per club of a real series (Segunda Divisão Série A to D, Zona Norte, Centro and Sul, Campeonato ... Série A to H):
the start year, the series (0 A, or Norte) and the long name of its record in the season's database, or the name of the list
when that database has none (Windows-1252; another database can hold the club). A new game in that season puts the club in
that series (season_divisions.c, series_table), and a season change takes these clubs first.
"""
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import make_clubs  # noqa: E402

ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
SRC = os.path.join(ROOT, "docs", "research", "rules-0.6.0", "por-clubs.tsv")
OUT = os.path.join(ROOT, "src", "recomp_rt", "win", "season_por_series_table.c")
LABEL = re.compile(r"(?:Segunda Divisão|Campeonato .*) Série ([A-H])$|Segunda Divisão(?: B)? Zona (Norte|Centro|Sul)$")

ZONES = ["Norte", "Centro", "Sul"]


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
            if m:
                series = "ABCDEFGH".index(m.group(1)) if m.group(1) else ZONES.index(m.group(2))
                rows.append((int(r["season"][:4]), series, r["db_club"] or make_clubs.plain(r["club"])))
    if not rows:
        sys.exit("make_por_series.py: no rows")
    lines = ["/* The real series of the clubs of Portugal's third tier (season_por_third_plan.h). Made by",
             " * tools/seasons/make_por_series.py from docs/research/rules-0.6.0/por-clubs.tsv. Do not edit by hand. */",
             '#include "season_por_third_plan.h"', "", "const PorSeriesClub season_por_series_clubs[] = {"]
    lines += [f"    {{{y}, {s}, {quoted(n)}}}," for y, s, n in sorted(rows)]
    lines += ["};", f"const int season_por_series_club_count = {len(rows)};", ""]
    return "\n".join(lines)


def main(argv):
    want = text()
    if "--check" in argv:
        have = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
        if have != want:
            print("make_por_series.py: season_por_series_table.c is not up to date")
            return 1
        print("make_por_series.py: season_por_series_table.c is up to date")
        return 0
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(want)
    print("make_por_series.py: wrote " + OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
