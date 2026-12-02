#!/usr/bin/env python3
"""Makes src/recomp_rt/win/season_academy_table.c from docs/research/rules-0.6.0/eng-academy.tsv (0.7.4 slice 24, C18).

Usage: python3 -I tools/seasons/make_academy_table.py [--check]

One row for each academy side of the EFL Trophy: the start year of the season and the parent club (column club)."""
import csv
import os
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SRC = os.path.join(ROOT, "docs", "research", "rules-0.6.0", "eng-academy.tsv")
OUT = os.path.join(ROOT, "src", "recomp_rt", "win", "season_academy_table.c")


def text():
    with open(SRC, newline="", encoding="utf-8") as f:
        rows = [r for r in csv.DictReader(f, delimiter="\t") if r["cup"] == "EFL Trophy"]
    out = sorted((int(r["season"][:4]), r["club"]) for r in rows)
    for year in {y for y, _ in out}:
        if sum(1 for y, _ in out if y == year) != 16:
            raise SystemExit(f"make_academy_table.py: {year} does not have 16 sides")
    lines = ["/* The academy sides of the EFL Trophy by season (season_cups.h). Made by tools/seasons/make_academy_table.py",
             " * from docs/research/rules-0.6.0/eng-academy.tsv. Do not edit by hand. */",
             '#include "season_cups.h"', "", "const SeasonAcademy season_academy_rows[] = {"]
    lines += [f'    {{{y}, "{c}"}},' for y, c in out]
    lines += ["};", f"const int season_academy_row_count = {len(out)};", ""]
    return "\n".join(lines)


def main():
    want = text()
    if "--check" in sys.argv:
        have = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
        if have != want:
            print("season_academy_table.c is not the file that eng-academy.tsv gives")
            return 1
        return 0
    open(OUT, "w", encoding="utf-8").write(want)
    return 0


if __name__ == "__main__":
    sys.exit(main())
