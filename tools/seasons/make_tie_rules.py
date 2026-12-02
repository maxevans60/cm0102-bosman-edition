#!/usr/bin/env python3
"""Makes src/recomp_rt/win/season_tie_table.c from tools/seasons/tie_rules.tsv (0.7.4 slice 7, decision L11).

Usage:
    python3 -I tools/seasons/make_tie_rules.py            write season_tie_table.c
    python3 -I tools/seasons/make_tie_rules.py --check    exit 1 when season_tie_table.c is not the file that
                                                          tie_rules.tsv would give

tie_rules.tsv holds the tie rules, the bench and the substitutes used of cups and continental competitions, one row
per competition file and first season of new values. It is a table of its own beside the rules table, so that the
per-nation rules table files (0.7.4 slice 1) are not touched. A value holds until a later row of the file sets it.
Columns:
    file        the class file of the competition (bel_fa_cup, as comp_file in the rules table), or * for every
                competition (the IFAB end of the golden goal)
    season      the competition's year as the game holds it: the start year of a split season (2004 for
                2004/05), the year of the edition of a calendar-year competition (2005 for the Copa Libertadores
                2005), from 2001 to 2099
    golden      golden (golden goal in extra time, where the class has it), set (the game sets the golden goal in every
                round that has extra time, for a class that has none), silver (silver goal), none (full extra time), keep or unknown
                (the row does not set it). silver plays as full extra time,
                because the match engine has no silver goal (docs/research/2026-12-01-tie-rules.md)
    away_goals  yes, no, keep or unknown (the row does not set it)
    final       the away goals rule of a final of two legs, where it differs: no_away (no away goals rule in the final),
                no_away_et (and extra time in its second leg), as_rounds (ends an exception) or keep (the row does
                not set it)
    subs_used   a count, keep (the row does not set it) or unknown (not known in this season: the latest earlier
                count stays, as "unknown" does in the rules table, item 274)
    bench       as subs_used
    source      the URLs of the facts, separated by " ; " (none found for a row with no fact)
    note        one plain sentence or more
A bad row stops the tool with exit code 1.
"""
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
SRC = os.path.join(HERE, "tie_rules.tsv")
OUT = os.path.join(ROOT, "src", "recomp_rt", "win", "season_tie_table.c")
COLUMNS = ["file", "season", "golden", "away_goals", "final", "subs_used", "bench", "source", "note"]
FINAL = {"as_rounds": "SEASON_TIE_FINAL_AS_ROUNDS", "no_away": "SEASON_TIE_FINAL_NO_AWAY",
         "no_away_et": "SEASON_TIE_FINAL_NO_AWAY_ET", "keep": "SEASON_TIE_KEEP"}
GOLDEN = {"golden": "SEASON_TIE_GOLDEN", "set": "SEASON_TIE_SET", "silver": "SEASON_TIE_SILVER", "none": "SEASON_TIE_NONE",
          "keep": "SEASON_TIE_KEEP", "unknown": "SEASON_TIE_KEEP"}
AWAY = {"yes": "SEASON_TIE_AWAY_YES", "no": "SEASON_TIE_AWAY_NO", "keep": "SEASON_TIE_KEEP",
        "unknown": "SEASON_TIE_KEEP"}
FIRST, LAST = 2001, 2099


def fail(text):
    raise SystemExit("make_tie_rules.py: " + text)


def count(value, where, column):
    if value == "keep":
        return "SEASON_TIE_KEEP"
    if value == "unknown":
        return "SEASON_TIE_UNKNOWN"
    if not value.isdigit() or not 0 <= int(value) <= 30:
        fail(f"{where}: {column} must be a count from 0 to 30, keep or unknown, not {value!r}")
    return str(int(value))


def text():
    with open(SRC, newline="", encoding="utf-8") as f:
        rows = list(csv.reader(f, delimiter="\t", quoting=csv.QUOTE_NONE))
    if not rows or rows[0] != COLUMNS:
        fail("tie_rules.tsv: the first line must name " + ", ".join(COLUMNS))
    out, seen = [], set()
    for n, r in enumerate(rows[1:], 2):
        where = f"tie_rules.tsv line {n}"
        if len(r) != len(COLUMNS):
            fail(f"{where}: a row needs {len(COLUMNS)} columns separated by tabs")
        file, season, golden, away, final, used, bench, source, _note = r
        if file != "*" and (not file or not all(c.islower() or c.isdigit() or c == "_" for c in file)):
            fail(f"{where}: bad file {file!r}")
        if not season.isdigit() or not FIRST <= int(season) <= LAST:
            fail(f"{where}: the season must be a year from {FIRST} to {LAST}")
        if golden not in GOLDEN:
            fail(f"{where}: golden must be one of {', '.join(GOLDEN)}")
        if away not in AWAY:
            fail(f"{where}: away_goals must be one of {', '.join(AWAY)}")
        if final not in FINAL:
            fail(f"{where}: final must be one of {', '.join(FINAL)}")
        if not source:
            fail(f"{where}: no source (write none found)")
        key = (file, int(season))
        if key in seen:
            fail(f"{where}: a second row for {file} in {season}")
        seen.add(key)
        out.append((file, int(season), GOLDEN[golden], AWAY[away], count(used, where, "subs_used"),
                    count(bench, where, "bench"), FINAL[final]))
    out.sort(key=lambda x: (x[0], x[1]))
    lines = ["/* The tie rules, bench and substitutes used by competition and season (season_tie_rules.h). Made by",
             " * tools/seasons/make_tie_rules.py from tools/seasons/tie_rules.tsv. Do not edit by hand: change the",
             " * table and run the tool. */",
             '#include "season_tie_rules.h"',
             "",
             "const SeasonTieRow season_tie_rows[] = {"]
    for file, season, golden, away, used, bench, final in out:
        lines.append(f'    {{"{file}", {season}, {golden}, {away}, {used}, {bench}, {final}}},')
    lines += ["};", f"const int season_tie_row_count = {len(out)};", ""]
    return "\n".join(lines)


def main(argv):
    want = text()
    if "--check" in argv:
        have = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
        if have != want:
            print("make_tie_rules.py: season_tie_table.c is not up to date; run tools/seasons/make_tie_rules.py")
            return 1
        print("make_tie_rules.py: season_tie_table.c is up to date")
        return 0
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(want)
    print(f"make_tie_rules.py: wrote {OUT}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
