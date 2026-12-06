#!/usr/bin/env python3
"""Start audit of the club moves table against the reference (0.8.0, H6a faults).

Usage: python3 -I tests/reference/start_lists_check.py

Two checks, data only (the game is not run):

1. Every top-division list of the club moves table (tools/seasons/make_clubs.py build) of the 15 nations of
   tests/reference/top_divisions.tsv holds the clubs of the reference of that season: the same club record ids,
   and a list row with no record id for each reference club with no record (matched by plain name).
2. Every start that the season database gets wrong (docs/research/2026-12-05-reference-start-check.tsv: start
   from the database, a real club with a record missing from the database's top division) has a list. Without
   one the start keeps the clubs of the database (src/recomp_rt/win/season_clubs.c moves only listed divisions).
   A missing club whose record is in the extra column under another name form is no fault (Benfica).
   Brazil is left out of check 2: a start in Y plays the Brazilian edition of the real year Y, the list of row Y - 1
   (season_clubs_list_season in src/recomp_rt/win/season_clubs.c, 0.7.4 slice 21b), while the reference row Y
   holds the real Y + 1. Check 1 still compares each Brazilian list with the reference row of its own season.
   F134 (first F126): Sweden, Norway and the United States take the list of row Y - 1 the same way, so check 2 leaves
   them out too.
3. F134: each start of a nation of EDITION_LAG but Brazil (whose three lists go together, check of
   tests/seasons/bra_lists_check.py) that has a list holds the club count of the rules row it plays: the list of
   row Y - 1 has as many clubs as the reference row Y - 1 (the real Y), which agrees with the rules table count.

A reference row that names two clubs (an open play-off, "X or Y") cannot be listed yet: the check prints it as
open and does not fail. The base game (2001) keeps the original's data by design and is not checked.
Exit code 1 on a difference.
"""
import collections
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "seasons"))
import make_clubs  # noqa: E402

# The database division of the top division of each nation (TARGETS of make_clubs.py).
TOP = {
    "Argentina": "Argentine Premier Division", "Belgium": "Belgian First Division",
    "Brazil": "Brazilian National First Division", "Denmark": "Danish Premier Division",
    "England": "English Premier Division", "France": "French First Division", "Germany": "German First Division",
    "Holland": "Dutch Premier Division", "Italy": "Italian Serie A", "Norway": "Norwegian Premier Division",
    "Portugal": "Portuguese Premier League", "Scotland": "Scottish Premier Division",
    "Spain": "Spanish First Division", "Sweden": "Swedish Premier Division",
    "United States": "American Major League",
}

# Nations whose start takes the list of the season before (see above). F134 (first F126): Sweden, Norway and the
# United States too (calendar-year leagues: a start in Y plays the edition of the real Y, row Y - 1, and takes that
# row's list). Check 3 compares those starts.
EDITION_LAG = {"Brazil", "Sweden", "Norway", "United States"}


def read(path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))


def main():
    ref = collections.defaultdict(list)
    for r in read(os.path.join(HERE, "top_divisions.tsv")):
        ref[(int(r["season"]), r["nation"])].append(r)
    lists = collections.defaultdict(list)
    for season, division, club_id, club, real in make_clubs.build()[0]:
        lists[(season, division)].append((club_id, real))
    faults, opens = [], []

    # 1. Each top-division list against the reference.
    for (season, nation), rows in sorted(ref.items()):
        listed = lists.get((season, TOP[nation]))
        if season == 2001 or not listed:
            continue
        have = {i for i, _ in listed if i >= 0}
        names = {make_clubs.plain_name(n) for i, n in listed if i < 0}
        want = set()
        for r in rows:
            if r["db_club_id"]:
                want.add(int(r["db_club_id"]))
            elif " or " in r["club"]:
                opens.append(f"{season} {nation}: open reference row {r['club']!r}")
            elif make_clubs.plain_name(r["club"]) not in names:
                faults.append(f"{season} {nation}: the list lacks {r['club']!r} (no record)")
        for i in sorted(want - have):
            faults.append(f"{season} {nation}: the list lacks record {i}")
        for i in sorted(have - want):
            faults.append(f"{season} {nation}: the list holds record {i}, which the reference does not")

    # 2. Each start that the database gets wrong needs a list.
    by_name = {(s, n): {r["club"]: r for r in rows} for (s, n), rows in ref.items()}
    starts = 0
    for r in read(os.path.join(ROOT, "docs", "research", "2026-12-05-reference-start-check.tsv")):
        season, nation = int(r["season"]), r["nation"]
        if season == 2001 or nation in EDITION_LAG or r["start_source"] != "database" or not r["missing_at_start"]:
            continue
        extra = {e.strip() for e in r["extra_at_start"].split(";")}
        real = []
        for name in (m.strip() for m in r["missing_at_start"].split(";")):
            row = by_name[(season, nation)].get(name)
            if row and row["db_club_id"] and row["db_club"] not in extra:
                real.append(name)
        if not real:
            continue
        starts += 1
        if not lists.get((season, TOP[nation])):
            faults.append(f"{season} {nation}: the database lacks {', '.join(real)} and the table has no list")

    # 3. F134: the list a calendar-year start takes (row Y - 1) holds the count of the row it plays.
    for (season, nation), rows in sorted(ref.items()):
        if nation not in EDITION_LAG or nation == "Brazil" or season + 1 > 2026:
            continue
        listed = lists.get((season, TOP[nation]))
        if listed and len(listed) != int(rows[0]["clubs"]):
            faults.append(f"{season + 1} {nation} start: the list of row {season} holds {len(listed)} clubs, the "
                          f"row it plays {rows[0]['clubs']}")

    for line in opens:
        print("open:", line)
    for line in faults:
        print("FAIL:", line)
    print(f"start_lists_check: {len(faults)} differences, {starts} starts that need a list, {len(opens)} open rows")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
