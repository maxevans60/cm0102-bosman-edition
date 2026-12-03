#!/usr/bin/env python3
"""Checks that every place of the Copa Libertadores, its qualifying and the Copa Sudamericana has a club of its nation.

Usage:
    python3 -I tests/seasons/conmebol_places_check.py <stderr log>
    python3 -I tests/seasons/conmebol_places_check.py --self-test

The log is the stderr of a game with RECOMP_RULES_REPORT, with the lines of season_club_cups.c place_log:
    recomp: conmebol place: <cup> <year> [<nation of the place>] <club> [<nation of the club>]
Fails on a club of another nation, on a place that a net filled ("none") and on a log with no line of one of the two cups.
It fails too on a club with no division in a nation whose leagues are in the game ("conmebol no division": the league
order is wrong there). An empty place ("empty") and a place of no nation ("any": a holder) pass.
"""
import re
import sys

LINE = re.compile(r"^recomp: conmebol place: (\S+) (\d+) \[(.*?)\] (.*) \[(.*?)\]$")
WANT = ("libertadores", "new_sudamericana")


def check(lines):
    bad, seen, empty, loose = [], {}, 0, 0
    for n, line in enumerate(lines, 1):
        line = line.rstrip("\r\n")
        if line.startswith("recomp: conmebol no division:"):
            bad.append(f"line {n}: {line[30:]}: in no division of its nation, whose leagues are in the game")
            continue
        if not line.startswith("recomp: conmebol place:"):
            continue
        m = LINE.match(line)
        if not m:
            bad.append(f"line {n}: cannot read: {line}")
            continue
        cup, year, place, club, nation = m.groups()
        seen[cup] = seen.get(cup, 0) + 1
        if club == "empty":
            empty += 1
        elif place == "any":
            loose += 1
        elif place != nation:
            bad.append(f"line {n}: {cup} {year}: the place of {place} has {club} of {nation}")
    bad += [f"no place of {c} in the log" for c in WANT if not seen.get(c)]
    return bad, seen, empty, loose


def self_test():
    p = "recomp: conmebol place: "
    good = [p + "libertadores 2026 [Venezuela] Caracas FC [Venezuela]\n", p + "new_sudamericana 2026 [Venezuela] empty [-]\n",
            p + "new_sudamericana 2026 [Brazil] Am\xe9rica Futebol Clube (MG) [Brazil]\n", "another line\n",
            p + "libertadores 2026 [any] Lan\xfas [Argentina]\n"]
    assert check(good)[0] == [] and check(good)[2:] == (1, 1)
    for wrong in (p + "new_sudamericana 2026 [Venezuela] Red Bull Bragantino [Brazil]\n",
                  p + "libertadores 2026 [none] Flamengo [Brazil]\n", p + "libertadores 2026 broken\n",
                  "recomp: conmebol no division: libertadores 2018 Nacional Futebol Clube (AM)\n"):
        assert len(check(good + [wrong])[0]) == 1, wrong
    assert len(check(good[1:4])[0]) == 1 and len(check([])[0]) == 2
    print("conmebol_places_check: self-test ok")


def main():
    if sys.argv[1:] == ["--self-test"]:
        self_test()
        return 0
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    with open(sys.argv[1], encoding="latin-1", newline="\n") as f:
        bad, seen, empty, loose = check(f)
    for b in bad:
        print("FAIL " + b)
    print(f"{seen}, {empty} empty, {loose} of no nation, {len(bad)} failures")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
