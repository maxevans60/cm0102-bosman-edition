#!/usr/bin/env python3
"""The engine rows of the cup table against the ties of each round of the season pages (0.7.4 slice 23).

Usage: python3 -I tests/seasons/cup_ties_check.py [--self-test]

tools/seasons/cup_ties.tsv: for one cup and one season, the matches of each round that the named page gives (a two-leg
tie or a replay counts once, a walkover counts). The row that holds the season must be an engine row with no groups,
and its ties must be these, so an entry or a bye that is wrong fails. The round-count key (cup rounds:N) does not see
it. A row of 0.7.4 slice 23 that no season of cup_ties.tsv checks must be in UNCHECKED with its reason."""
import csv
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
spec = importlib.util.spec_from_file_location("make_cups_table", os.path.join(ROOT, "tools/seasons/make_cups_table.py"))
table = importlib.util.module_from_spec(spec)
spec.loader.exec_module(table)

CUPS = ("bel_fa_cup", "den_cup", "gre_cup", "hol_cup", "ita_cup", "jap_emp_cup", "rus_cup", "tur_cup")
LAST = 2026             # the last season with a page
UNCHECKED = {
    ("gre_cup", 2022): "the page's rounds do not add up (withdrawn clubs): open",
    ("hol_cup", 2003): "one winner of round 1 withdrew (41 ties, then 20): the engine has no withdrawal: open",
    ("hol_cup", 2008): "the page was not read by round",
    ("hol_cup", 2016): "the page gives no preliminary rounds: the split of 103 is an inference, open",
    ("hol_cup", 2020): "the rounds of COVID-19 (byes of excluded amateur clubs) are not played: open",
    ("ita_cup", 2005): "audit A read the page (2005/06, 2006/07)",
    ("ita_cup", 2008): "not read by round in 0.7.4 slice 23",
    ("ita_cup", 2021): "not read by round in 0.7.4 slice 23",
    ("ita_cup", 2024): "not read by round in 0.7.4 slice 23",
    ("jap_emp_cup", 2003): "the text of rules row aus-jap-kor-138",
    ("jap_emp_cup", 2004): "the text of rules row aus-jap-kor-139",
    ("jap_emp_cup", 2025): "the text of rules row aus-jap-kor-160",
}


def row_of(rows, file, season):
    best = None
    for r in rows.get(file, []):
        if r[0] <= season and (best is None or r[0] > best[0]):
            best = r
    return best


def check(rows, lines):
    bad, seen = [], set()
    for x in lines:
        file, season = x["file"], int(x["season"])
        r = row_of(rows, file, season)
        if not r or not r[2] or r[3]:
            bad.append(f"{file} {season}: no knockout engine row")
            continue
        seen.add((file, r[0]))
        ties = [t // 2 for t in table.round_teams(r[2])]
        want = [int(t) for t in x["ties"].split()]
        if ties != want:
            bad.append(f"{file} {season}: the row of {r[0]} plays the ties {ties}, the page gives {want}")
    for file in CUPS:
        for r in rows.get(file, []):
            key = (file, r[0])
            if r[2] and not r[3] and key not in seen and key not in UNCHECKED:
                bad.append(f"{file} {r[0]}: an engine row that cup_ties.tsv does not check")
            if key in seen and key in UNCHECKED:
                bad.append(f"{file} {r[0]}: in UNCHECKED, but cup_ties.tsv checks it")
    return bad


def main(argv):
    with open(os.path.join(ROOT, "tools/seasons/cup_ties.tsv"), encoding="utf-8", newline="") as f:
        lines = list(csv.DictReader(f, delimiter="\t"))
    rows = table.engine_rows()
    if "--self-test" in argv:
        wrong = {k: [list(r) for r in v] for k, v in rows.items()}
        for r in wrong["bel_fa_cup"]:
            if r[0] == 2023:
                r[2] = [32, 16, 16, 16, 16, 16, 0, 0, 0, 0]      # the row before 0.7.4 slice 23's third part (M5)
        bad = check(wrong, lines)
        if len(bad) != 1 or "bel_fa_cup 2023" not in bad[0]:
            print("self-test: a wrong entry did not fail once:", bad)
            return 1
        print("self-test: a wrong entry fails")
        return 0
    bad = check(rows, lines)
    for b in bad:
        print("FAIL", b)
    have = {(x["file"], int(x["season"])) for x in lines}
    for file in CUPS:
        # The seasons that a knockout engine row plays with no line of cup_ties.tsv: a list, not a failure (the Russian
        # Cup of 2015/16 plays the row of 2014: its two ties of losers do not fit the engine, an open form).
        left = [s for s in range(2002, LAST + 1)
                if (r := row_of(rows, file, s)) and r[2] and not r[3] and (file, s) not in have]
        print(f"not checked: {file} {left}")
    print(f"{len(lines)} seasons of cup_ties.tsv, {len(bad)} wrong")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
