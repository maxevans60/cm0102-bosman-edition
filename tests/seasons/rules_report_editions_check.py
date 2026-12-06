#!/usr/bin/env python3
"""ctest of two rules of the rules report check, with no game (expected files of 6 December 2026).

Usage:
    python3 -I tests/seasons/rules_report_editions_check.py

1. The cups of 0.7.4 slice 26 (season_cups_more.c new_keys) report the file of their def (new_bra_nordeste) and
   their rows have comp_file "new". Without a NEW_FILES pair the check gave the object a no_row line and the row a
   not_in_game line (the Copa do Nordeste of a 2002 start). The Libertadores qualifying (new_liber_qual) has no rows
   of its own (season_club_cups.c), so it gives no no_row line.
2. A start report alone: a Brazilian division holds the edition of its year (0.7.4 slice 21b), which plays the row of
   that edition (season_league_edition_row, season_league.c) and takes its club list (season_clubs_list_season,
   season_clubs.c). At the start of 2002/03 the Série A plays the real 2002 (row bra-28: 26 clubs, 4 down), not row
   bra-29 (24 clubs, 2 down). A full run (start and end lines) keeps the row of the season.
Exit code 0 when every case passes.
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rules_report_check as rrc  # noqa: E402

ROWS = None


def rows():
    global ROWS
    if ROWS is None:
        ROWS = rrc.make_rules.read_rows()
    return ROWS


def comp(file, kind, phase, year, clubs, name, record=272, down=0, rounds=1):
    return {"season": 2002, "phase": phase, "slot": f"t{record}", "record": record, "file": file, "class": "?",
            "kind": kind, "vtable": "0x0", "year": year, "clubs": clubs, "rounds": rounds, "subs_used": 3,
            "bench": 7, "matches": 0, "up": 0, "playoff_up": 0, "playoff_down": 0, "down": down, "flags": "0x3",
            "above": -1, "below": -1, "name": name}


def seasons(phases):
    return [{"season": 2002, "phase": p, "date": "", "start": 2002, "rules": "off"} for p in phases]


def lines(comps, phases):
    return rrc.differences(seasons(phases), comps, [r for r in rows() if r["season"] == 2002 or
                                                    (r["season"] == 2001 and r["nation"] == "Brazil")])


def main():
    fails = []
    # 1. The Copa do Nordeste of 2002/03 (row bra-218) and the Libertadores qualifying.
    got = lines([comp("new_bra_nordeste", "cup", "start", 2003, 12, "Copa do Nordeste"),
                 comp("new_liber_qual", "cup", "start", 2003, 4, "Copa Libertadores Qualifying", record=273),
                 comp("new_acn_qual", "cup", "start", 2003, 48, "Africa Cup of Nations Qualifying", record=274)],
                ["start"])
    for s, kind, text in got:
        if kind == "no_row" or (kind == "not_in_game" and "Copa do Nordeste" in text):
            fails.append(f"not wanted: {kind} {text}")
    # 2. The Série A at the start of 2002/03: 26 clubs, 4 down, the 2002 edition.
    serie_a = [comp("bra_nat_first", "league", "start", 2002, 26, "Campeonato Brasileiro Série A", record=50, down=4)]
    for x in serie_a:
        x["tier"] = 1
    got = [(k, t) for _, k, t in lines(serie_a, ["start"]) if t.startswith("bra_nat_first")]
    if any(k in ("clubs", "down") for k, _ in got):
        fails.append(f"start alone, edition 2002: not wanted {got}")
    # The same object with an end line of edition 2003 (24 clubs, 2 down): the row of the season, bra-29.
    full = serie_a + [comp("bra_nat_first", "league", "end", 2003, 24, "Campeonato Brasileiro Série A", record=50,
                           down=2)]
    got = [(k, t) for _, k, t in lines(full, ["start", "end"]) if t.startswith("bra_nat_first")]
    if any("row bra-28" in t for _, t in got):
        fails.append(f"full run: the edition row was taken {got}")
    # 3. The club list season: Brazil takes the edition's row, and from F134 (first F126) every calendar-year league
    #    too (a 2007 start plays Allsvenskan row 2006, the real 2007); an August to May league the season.
    by = collections.defaultdict(list)
    for r in rows():
        for f in rrc.row_files(r):
            by[(r["season"], f)].append(r)
    listed = {(2001, "Brazilian National Third Division")}
    if rrc.list_season("Brazilian National First Division", 2002, by, listed) != 2001:
        fails.append("Brazil 2002: the list of row 2001 not taken")
    if rrc.list_season("Brazilian National First Division", 2002, by, set()) != 2002:
        fails.append("Brazil 2002 with no Série C list of 2001: not the season's list")
    for division, season, want in (("Swedish Premier Division", 2007, 2006), ("Swedish First Division", 2007, 2006),
                                   ("Norwegian Premier Division", 2008, 2007), ("Norwegian First Division", 2008, 2007),
                                   ("Japanese J-League 1", 2020, 2019), ("American Major League", 2010, 2009),
                                   ("Russian Premier Division", 2010, 2009), ("Russian Premier Division", 2012, 2012),
                                   ("English Premier Division", 2007, 2007)):
        got = rrc.list_season(division, season, by, listed)
        if got != want:
            fails.append(f"{division} {season}: the list of row {got}, want {want}")
    for f in fails:
        print("FAIL  " + f)
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
