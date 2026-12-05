#!/usr/bin/env python3
"""Makes src/recomp_rt/win/season_careers_table.c from docs/research/careers-2007/careers.tsv (tools/seasons/
career_rows.py: the November 2007 careers rebuilt from the September 2008 rows, data reports of 5 December 2026).

Usage:
    python3 -I tools/seasons/make_careers_table.py            write season_careers_table.c
    python3 -I tools/seasons/make_careers_table.py --check    exit 1 when season_careers_table.c is not the table of
                                                             careers.tsv, or a row is not valid

A row is not valid when its year is not a real start year (1900 to 2006), its club id is below -1, or a byte value is
above 255. The rows of one person stay together and in year order.
"""
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
SRC = os.path.join(ROOT, "docs", "research", "careers-2007", "careers.tsv")
OUT = os.path.join(ROOT, "src", "recomp_rt", "win", "season_careers_table.c")
DATABASE = "November 2007"


def table():
    with open(SRC, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    people, bad = [], []
    for i, r in enumerate(rows):
        sid, y, club = int(r["staff_id"]), int(r["year"]), int(r["club_id"])
        b = [int(r["loan"]), int(r["apps"]), int(r["goals"])]
        if not 1900 <= y <= 2006 or club < -1 or any(not 0 <= v <= 255 for v in b):
            bad.append(f"line {i + 2}: {r}")
        if not people or people[-1][0] != sid:
            people.append([sid, 0, []])
        people[-1][2].append((y, club, b))
    ids = [p[0] for p in people]
    if ids != sorted(set(ids)):
        bad.append("the people are not in staff id order, or one is in two places")
    for sid, _, rs in people:
        if [r[0] for r in rs] != sorted(r[0] for r in rs):
            bad.append(f"staff {sid}: rows not in year order")
    if bad:
        raise SystemExit("make_careers_table.py: careers.tsv has rows that are not valid:\n  " + "\n  ".join(bad[:20]))
    out = ["/* Made by tools/seasons/make_careers_table.py from docs/research/careers-2007/careers.tsv. Do not edit. */",
           '#include "season_careers.h"', "", "static const SeasonCareerRow rows[] = {"]
    for _, _, rs in people:
        line = []
        for y, club, b in rs:
            line.append(f"{{{y}, {club}, {b[0]}, {b[1]}, {b[2]}}}")
        for k in range(0, len(line), 6):
            out.append("    " + ", ".join(line[k:k + 6]) + ",")
    out += ["};", "", "static const SeasonCareerPerson people[] = {"]
    at = 0
    for sid, _, rs in people:
        out.append(f"    {{{sid}, {at}, {len(rs)}}},")
        at += len(rs)
    out += ["};", "", f'const SeasonCareerTable season_careers_tables[] = {{{{"{DATABASE}", 2007, people, '
            f"{len(people)}u, rows, {at}u}}}};",
            "const int season_careers_tables_count = 1;", ""]
    return "\n".join(out)


def main(argv):
    text = table()
    if "--check" in argv:
        have = open(OUT, encoding="utf-8", newline="").read() if os.path.exists(OUT) else ""
        if have != text:
            print("season_careers_table.c is not the table of careers.tsv: run the tool")
            return 1
        print("season_careers_table.c ok")
        return 0
    with open(OUT, "w", encoding="utf-8", newline="") as f:
        f.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
