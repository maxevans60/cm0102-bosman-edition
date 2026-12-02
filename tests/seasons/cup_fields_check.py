#!/usr/bin/env python3
"""ctest season_cup_fields_divisions: every division name of tools/seasons/cup_fields.tsv is a record name that the repo
holds: a name of src/recomp_rt/win/season_history_table.c, or a division of a database in docs/research/rules-0.6.0/
(column db_division of the clubs files). A name that no record has gives no club, so a whole division would stay out."""
import csv
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]


def table(path):
    with open(path, newline="", encoding="utf-8") as f:
        yield from csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE)


def main():
    known = set(re.findall(r'"([^"\\]+)"', (ROOT / "src/recomp_rt/win/season_history_table.c").read_text(encoding="ascii")))
    for path in sorted((ROOT / "docs/research/rules-0.6.0").glob("*-clubs.tsv")):
        known |= {r["db_division"] for r in table(path) if r.get("db_division")}
    count, bad = 0, []
    for r in table(ROOT / "tools/seasons/cup_fields.tsv"):
        for column in ("full", "near"):
            for name in re.split("[;/]", r[column]) if r[column] != "-" else []:
                count += 1
                if name not in known:
                    bad.append(f"{r['file']} {r['season']} {column}: no record has the name {name!r}")
    print("\n".join(bad) or f"{count} division names, each a record name")
    return 1 if bad or not count else 0


sys.exit(main())
