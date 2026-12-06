#!/usr/bin/env python3
"""Unit test of rules_report_check.league_stalls on the real rules table (ctest season_league_stalls).

F135: the OFC Champions League (oceania_club_champ, a continental row with tier 1) is not held in 2020/21. In a game
played on from 2019/20 its object keeps the edition of 2019/20 (year 2019) until the edition of 2021/22 starts on its
own day, so the end of 2020/21 holds 2019 as the end of 2019/20 did. That is no stall. The same pattern in a season
that the table holds (2017/18 after 2016/17) is one.

F138: the Copa Sul-Sudeste (new_bra_sul) has one edition, 2026. The CBF cancelled the 2027 edition (16 November 2026),
and the form table does not play it from 2027 (new_cup_forms.tsv, form "-"). Its object keeps year 2026 through 2026/27
and 2027/28. The rows of those seasons said unknown, so the check counted the cup as held and gave a stall."""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rules_report_check as rrc  # noqa: E402


def comp(season, year, file="oceania_club_champ", name="OFC Champions League"):
    return {"season": season, "phase": "end", "slot": "t109", "file": file, "kind": "league", "year": year, "name": name}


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
    print("league_stalls:", "FAIL" if bad else "ok")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
