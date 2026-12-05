#!/usr/bin/env python3
"""Makes src/recomp_rt/win/season_careers_table.c from docs/research/careers-2007/careers.tsv (tools/seasons/
career_rows.py: the careers of November 2007 and September 2008 rebuilt from later Update Team rows, data reports of
5 December 2026).

Usage:
    python3 -I tools/seasons/make_careers_table.py            write season_careers_table.c
    python3 -I tools/seasons/make_careers_table.py --check    exit 1 when season_careers_table.c is not the table of
                                                             careers.tsv, or a row is not valid

A row is not valid when its year is not a real start year from 1900 to the season before its database's season, its club id is below -1, or a byte value is
above 255. The rows of one person stay together and in year order.
"""
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
SRC = os.path.join(ROOT, "docs", "research", "careers-2007", "careers.tsv")
OUT = os.path.join(ROOT, "src", "recomp_rt", "win", "season_careers_table.c")


def table():
    with open(SRC, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    dbs, bad = [], []
    for i, r in enumerate(rows):
        db, season = r["database"], int(r["season"])
        sid, y, club = int(r["staff_id"]), int(r["year"]), int(r["club_id"])
        b = [int(r["loan"]), int(r["apps"]), int(r["goals"])]
        if not 1900 <= y <= season - 1 or club < -1 or any(not 0 <= v <= 255 for v in b):
            bad.append(f"line {i + 2}: {r}")
        if not dbs or dbs[-1][0] != db:
            dbs.append([db, season, []])
        people = dbs[-1][2]
        if not people or people[-1][0] != sid:
            people.append([sid, []])
        people[-1][1].append((y, club, b))
    names = [d[0] for d in dbs]
    if len(names) != len(set(names)):
        bad.append("a database is in two places")
    for db, _, people in dbs:
        ids = [p[0] for p in people]
        if ids != sorted(set(ids)):
            bad.append(f"{db}: the people are not in staff id order, or one is in two places")
        for sid, rs in people:
            if [r[0] for r in rs] != sorted(r[0] for r in rs):
                bad.append(f"{db} staff {sid}: rows not in year order")
    if bad:
        raise SystemExit("make_careers_table.py: careers.tsv has rows that are not valid:\n  " + "\n  ".join(bad[:20]))
    out = ["/* Made by tools/seasons/make_careers_table.py from docs/research/careers-2007/careers.tsv. Do not edit. */",
           '#include "season_careers.h"', ""]
    tables = []
    for k, (db, season, people) in enumerate(dbs):
        out.append(f"static const SeasonCareerRow rows_{k}[] = {{    /* {db} */")
        line = [f"{{{y}, {club}, {b[0]}, {b[1]}, {b[2]}}}" for _, rs in people for y, club, b in rs]
        for j in range(0, len(line), 6):
            out.append("    " + ", ".join(line[j:j + 6]) + ",")
        out += ["};", "", f"static const SeasonCareerPerson people_{k}[] = {{"]
        at = 0
        for sid, rs in people:
            out.append(f"    {{{sid}, {at}, {len(rs)}}},")
            at += len(rs)
        out += ["};", ""]
        tables.append(f'    {{"{db}", {season}, people_{k}, {len(people)}u, rows_{k}, {at}u}},')
    out += ["const SeasonCareerTable season_careers_tables[] = {"] + tables + ["};",
            f"const int season_careers_tables_count = {len(tables)};", ""]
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
