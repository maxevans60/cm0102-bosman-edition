#!/usr/bin/env python3
"""Unit test of rules_report_check.league_stalls on the real rules table (ctest season_league_stalls).

F135: the OFC Champions League (oceania_club_champ, a continental row with tier 1) is not held in 2020/21. In a game
played on from 2019/20 its object keeps the edition of 2019/20 (year 2019) until the edition of 2021/22 starts on its
own day, so the end of 2020/21 holds 2019 as the end of 2019/20 did. That is no stall. The same pattern in a season
that the table holds (2017/18 after 2016/17) is one.

F138: the Copa Sul-Sudeste (new_bra_sul) has one edition, 2026. The CBF cancelled the 2027 edition (16 November 2026),
and the form table does not play it from 2027 (new_cup_forms.tsv, form "-"). Its object keeps year 2026 through 2026/27
and 2027/28. The rows of those seasons said unknown, so the check counted the cup as held and gave a stall.

F323: the same rows for the Copa de la Liga (new_arg_lge_cup): no edition after 2024 in the form table, rows of 2026/27
and 2027/28 unknown. league_stalls gives no line there (its rows have tier 1 and its object is a cup), so only
not_played_forms finds it. not_played_forms checks the whole class: every season that a form "-" of new_cup_forms.tsv covers must
have rows that say not held (or not played in the game)."""
import csv
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rules_report_check as rrc  # noqa: E402


def comp(season, year, file="oceania_club_champ", name="OFC Champions League"):
    return {"season": season, "phase": "end", "slot": "t109", "file": file, "kind": "league", "year": year, "name": name}


FORMS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "seasons", "new_cup_forms.tsv")


def not_played_forms(rows):
    """The seasons that a form "-" (not played from that edition) covers, up to the next form row of the file, whose
    rows do not say not held: lines "<file> <season>: <row id>"."""
    with open(FORMS, newline="", encoding="utf-8") as f:
        forms = list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))
    out = []
    for i, f in enumerate(forms):
        if f["form"] != "-":
            continue
        later = [g for g in forms[i + 1:] if g["file"] == f["file"]]
        first = int(f["from"]) - int(f["shift"])
        end = int(later[0]["from"]) - int(later[0]["shift"]) if later else 9999
        for r in rows:
            if f["file"] in rrc.row_files(r) and first <= r["season"] < end:
                if "not_held" not in (r["clubs"], r["format"]) and not rrc.not_played(r):
                    out.append(f"{f['file']} {r['season']}: {r['id']}")
    return out


def main():
    rows = rrc.make_rules.read_rows()
    bad = 0
    gap = rrc.league_stalls([comp(2019, 2019), comp(2020, 2019), comp(2021, 2021)], rows)
    if gap:
        print("FAIL: F135: the not-held 2020/21 of the OFC Champions League gives a stall:", gap)
        bad += 1
    held = rrc.league_stalls([comp(2016, 2016), comp(2017, 2016)], rows)
    if len(held) != 1 or not held[0].startswith("2017: oceania_club_champ"):
        print("FAIL: a stall in a season that the table holds is not found:", held)
        bad += 1
    sul = [dict(comp(s, 2026, "new_bra_sul", "Copa Sul-Sudeste"), kind="cup", slot="t522") for s in (2025, 2026, 2027)]
    gone = rrc.league_stalls(sul, rows)
    if gone:
        print("FAIL: F138: the Copa Sul-Sudeste that is not played after 2026 gives a stall:", gone)
        bad += 1
    left = not_played_forms(rows)
    if left:
        print("FAIL: F138, F323: a cup that the form table does not play has rows that do not say not held:", left)
        bad += 1
    print("league_stalls:", "FAIL" if bad else "ok")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
