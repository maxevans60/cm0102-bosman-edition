#!/usr/bin/env python3
"""Rules report check (0.6.0 slice 12, Q265): the competitions that the game holds in each season, compared
with the rules table.

Usage:
    python3 tests/seasons/rules_report_check.py <report> [--expected <name>] [--update-expected]
        [--data <data folder>] [--start-only]
        compares a report with the rules table and lists each difference (--data: the club checks against the
        database of the run)
    python3 tests/seasons/rules_report_check.py --run <cm0102_recomp> <game folder> [--year y] [--last y]
        [--database <folder>] [--nations england|all|all,-<name>,...|<name,name,...>]
        [--extra conference,regional,c2,spain,portugal]
        [--databases <folder>] [--own-dbs <folder>] [--keep <folder>] [--timeout s] [--start-only]
        [--update-expected] [--changing-rules on|off]
        plays the season jump, then compares its report

    python3 tests/seasons/rules_report_check.py --run <cm0102_recomp> <game folder> --formats --starts all|Y,Y,...
        [--nations ...] [--format-nations <row nations>] [--release] [--keep <new folder>]
    python3 tests/seasons/rules_report_check.py <report> --formats [--last y] [--format-nations ...]
        [--edit-shape <row id>=<shape>] [--release]
    python3 tests/seasons/rules_report_check.py --formats-self-test
        the format-row check (0.7.4 slice 1): changing rules on, one run per start (at most 4 at once), the shape
        key that the game built against the format table (tools/seasons/make_format_table.py). The shape keys,
        statuses and limits: docs/research/2026-12-01-format-shapes.md

    python3 tests/seasons/rules_report_check.py --league-advance <report> [<report> ...]
        the gate check of the divisions (league_stalls): at the end of each season every division's edition must
        have moved on since the end of the season before; the reports of the legs of one soak read in leg order

Runs:
    per slice   --year X --last X+1: two seasons from the start in X (about 6 minutes with England alone)
    release     the base game from 2001 with --last 2027: 27 seasons (about 65 minutes with England alone)
    start only  --year X --start-only: the report of the first day of a season game, then the program ends
                (RECOMP_RULES_REPORT_STOP=start): the club moves and names of that start (slice 15). Its
                expected file has the name <year>-<nations>-start

The run: a new game (Arsenal, as in tests/smoke/smoke_run.py) with changing_rules = off, then Go on Holiday.
RECOMP_SEASON_JUMP=<last> turns the match engine off, so the original's quick result engine plays every match
in the real day loop. RECOMP_RULES_REPORT writes the competitions at the start of each season (the first day,
then 1 August) and at its end (1 June of the next year) (src/recomp_rt/win/season_report.c). The run ends after
the end report of the last season. --year starts the game in that season (RECOMP_START_SEASON) with the
database folder. Without --database a start year plays the database that its expected files were written on
(docs/research/2026-10-21-expected-files-060.md; 0.6.2 open item 129): the folder of --databases (default
/Users/max/Projects/cm0102/test-fixtures/databases) whose name starts with SEASON_DATABASES[year], or for 2004 and
2006 our own database (Summer 2004.zip, Summer 2006.zip in --own-dbs, default /Users/max/Projects/cm0102/own-dbs),
unpacked for the run and deleted after it. 2001 and 2002 play the base data (3.9.68). --nations picks the leagues on
the Select League(s) screen: england (the default selection), all (Select All), all,-france (Select All, then
France out), or names of the first 16 rows (Argentina to Norway). --extra adds the lower
divisions of the screen: the English Conference, the German regional divisions and Serie C2. --changing-rules on
plays the jump with changing rules on (slice 22; the default is off, the start season's rules). --keep keeps the
report and the log there.

The checks that fail the test (exit code 1):
    - the run ends with code 0 and its report holds the start and end of every season from the start year to
      the last year
    - every competition of the report has a known class (its vtable is in the class table of the build)
    - base game (start 2001): the name of each competition record is the name of that record in
      club_comp.dat or nation_comp.dat of the game folder, and each English division holds as many clubs as
      club.dat puts in it
    - a difference with the rules table that the expected file does not list. The expected files are
      tests/seasons/rules_report_expected/<start year>-<nations>.tsv: one line per difference (season, kind,
      text). A slice that brings a rule removes its lines with --update-expected; a difference that has gone
      is listed, and does not fail the check.
    - (--run, changing rules on, which logs the news with RECOMP_SEASON_CHANGE_LOG=1) no competition gets both
      "The X is played for the first time." and "The X is played again ..." in one season, and the cups of
      NEWS_KIND get their sentence (the Conference Cup of 2004/05 and the Setanta Sports Cup of 2009/10 again, the
      Superfinalen of 2009 and the Setanta Cup of 2004/05 for the first time) (0.6.2 items 135 and 145)

The differences, by kind:
    clubs, subs_used, bench     the game's value at the start and at the end differ from the count of the row
    up, down                    a division's promotion places (+0xbe) or relegation places (+0xc1) differ from
                                the row (a row with a numbered tier); the row's count can also hold the
                                play-off winner (+0xbf) or the play-out losers (+0xc0)
    playoffs                    a division's promotion play-off places (+0xbf) or relegation play-off places
                                (+0xc0) differ from the places of the row's play-off text, as
                                tools/seasons/encode_leagues.py reads it (slice 19). A play-off that moves no
                                club between tiers (a finals series, a European play-off, a tie-break) has no
                                places. For a text that the tool reads only in part, only whether the division
                                has play-off places at all is compared
    name                        the game's name differs from the table's name of that season and from its shown
                                form (tools/seasons/make_names.py shown_name)
    no_row                      the game holds a competition whose file has no row in that season
    not_held                    the game holds a competition (its year is the season, one year before or one
                                after) that the table marks not held in that season
    idle                        the game's object waits for a later edition (its year is later), but the
                                table holds the competition in that season (a row that is not_played counts as not
                                held here and in not_held)
    club_list                   (a season game, its start season) a division with a club list of the club moves
                                table (tools/seasons/make_clubs.py) whose listed clubs that the database holds
                                are not all in it, or that holds other clubs too: the division keeps the count of
                                its class (slice 18 brings the real count), or the list lacks clubs of the
                                database. The line names each club, so another fill is a new difference
    division_clubs              (slice 18) a league of the size table whose division holds another number of clubs
                                at a season start than its table has rows
    meetings                    (0.7.2 slice 1) a division's meetings of each pair (+0x3c, the rounds column of a
                                league line) differ from the encoded row's meetings (tools/seasons/encode_leagues.py)
    rounds                      (0.7.2 slice 1) the rounds of a division's table, meetings x (n' - 1) with n' the
                                game's count rounded up to even, differ from the encoded row's rounds (the row's
                                meetings and count). Only rows of one table with no derby or inter-zone rounds
    format                      the stages of the Champions League at the end of a season (the uefa line of the
                                report, slice 22): the second group stage and the first knockout round differ
                                from the "Rounds (clubs):" list of the row ("Groups 2 16, KO 8" or "KO 16")
    not_in_game                 a row with no competition in the game, of a nation (or body, such as UEFA)
                                that has a numbered tier in the report, or of a file of the report; not for a row whose
                                notes say "not played in the game" (not_played, Q336)

The row of a competition: the rows of its file in that season; of those, a row with this file alone before a
row of two files; a row that is not a qualifying path ("qualifying" in comp); then the k-th row for the k-th
object of the same file (the Regionalliga groups).
"""
import collections
import os
import re
import struct
import subprocess
import sys
import shutil
import tempfile
import time
import zipfile


# Friendly competitions: made by chance, not in the rules table.
FRIENDLY_FILES = {"mini_cup", "mini_league"}

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
EXPECTED_DIR = os.path.join(HERE, "rules_report_expected")
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(ROOT, "tools", "seasons"))
import make_rules  # noqa: E402
import make_names  # noqa: E402
import make_clubs  # noqa: E402
import encode_leagues  # noqa: E402   slice 19: the play-off places of each league row
import make_format_table  # noqa: E402   0.7.4 slice 1: the format table of the format-row check

COLS = ["season", "phase", "slot", "record", "file", "class", "kind", "vtable", "year", "clubs", "rounds",
        "subs_used", "bench", "matches", "up", "playoff_up", "playoff_down", "down", "flags", "above", "below",
        "name"]
INTS = ["season", "record", "year", "clubs", "rounds", "subs_used", "bench"]
LEAGUE_INTS = ["matches", "up", "playoff_up", "playoff_down", "down", "above", "below"]
RECORD = 0x6b
NATION_ROWS = ["Argentina", "Australia", "Belgium", "Brazil", "Croatia", "Denmark", "England", "Finland", "France",
               "Germany", "Greece", "Holland", "Italy", "Japan", "Northern Ireland", "Norway"]
# The 11 nations below Norway in the list of the base data (3.9.68), Poland to Wales: the list holds 27 rows and shows
# 16. A click on one of these comes after SCROLL clicks on the list's down arrow (768 517), enough to bring the list to
# its end, so the last row is Wales and the rows show the last 16 nations. The first version counted 10 clicks and a
# list of 26 (it lacked Wales): the list stops at 11 clicks, so every click selected the next nation, Portugal gave
# the Republic of Ireland (open item 231). tests/seasons/nation_click_run.py reads the nation that a click selects
# from the start report, for each nation on each data set.
NATION_ROWS_BELOW = ["Poland", "Portugal", "Republic of Ireland", "Russia", "Scotland", "South Korea", "Spain", "Sweden",
                     "Turkey", "United States", "Wales"]
VISIBLE = 16
DOWN_ARROW, SCROLL = "768 517", 14


def below_y(nation):
    """The y of a nation of NATION_ROWS_BELOW on the list scrolled to its end (the last VISIBLE rows show)."""
    rows = NATION_ROWS + NATION_ROWS_BELOW
    return 188 + 22 * (rows.index(nation) - (len(rows) - VISIBLE))
EXTRA = {"conference": 320, "regional": 385, "c2": 451}     # y of the row; the extra division is at x 675
ENV_EXTRA = {"spain", "portugal", "sweden"}                 # slice 20: set by RECOMP_TEST_EXTRA, not by a click


UEFA_LINES = []          # the uefa lines of the last report that read_report read (slice 22)
FORMAT_LINES = []        # the format lines of the last report that read_report read (0.7.4 slice 1)


def read_report(path, clubs=None):
    """(season lines, comp lines); club lines go into clubs when a list is given (slice 15)."""
    seasons, comps = [], []
    UEFA_LINES.clear()
    FORMAT_LINES.clear()
    NOTE_LINES.clear()
    with open(path, encoding="latin-1") as f:
        lines = f.read().split("\n")
    if not lines or not lines[0].startswith("#bosman-rules-report\t2"):
        raise SystemExit(f"{path}: not a rules report of format 2")
    for line in lines[1:]:
        if not line:
            continue
        cells = line.split("\t")
        if cells[0] == "season":
            seasons.append({"season": int(cells[1]), "phase": cells[2], "date": cells[3], "start": int(cells[4]),
                            "rules": cells[5]})
        elif cells[0] == "club":
            if clubs is not None and len(cells) == 6:
                clubs.append({"season": int(cells[1]), "phase": cells[2], "division": int(cells[3]),
                              "club": int(cells[4]), "name": cells[5]})
        elif cells[0] == "uefa":                         # slice 22: the stages of the Champions League
            UEFA_LINES.append({"season": int(cells[1]), "phase": cells[2], "file": cells[3], "stages": int(cells[4]),
                               "current": int(cells[5]), "groups": int(cells[6]), "groups2": int(cells[7]),
                               "ko_clubs": int(cells[8]), "ko_rounds": int(cells[9]),
                               "winner": cells[10] if len(cells) > 10 else "-"})
        elif cells[0] == "formatlost":                  # 0.7.4 slice 1: shape notes or keys that the game lost
            FORMAT_LINES.append({"lost": line})
        elif cells[0] == "formatnote" and len(cells) == 7:   # F379: the key of a noted season of a cup or comp
            NOTE_LINES.append({"season": int(cells[1]), "phase": cells[2], "slot": cells[3], "file": cells[4],
                               "noted": int(cells[5]), "key": cells[6]})
        elif cells[0] == "format" and len(cells) == 7:   # 0.7.4 slice 1: the shape key that the game built
            FORMAT_LINES.append({"season": int(cells[1]), "phase": cells[2], "slot": cells[3], "file": cells[4],
                                 "year": int(cells[5]), "key": cells[6]})
        elif cells[0] == "comp":
            if len(cells) != len(COLS) + 1:
                raise SystemExit(f"{path}: a comp line with {len(cells)} cells")
            c = dict(zip(COLS, cells[1:]))
            for k in INTS:
                c[k] = int(c[k])
            for k in LEAGUE_INTS:
                c[k] = int(c[k]) if c[k] != "-" else None
            comps.append(c)
    return seasons, comps


def record_names(game):
    """{(file, id): name} of club_comp.dat and nation_comp.dat (0x6b bytes a record: id, long name at +4)."""
    out = {}
    for name in ("club_comp.dat", "nation_comp.dat"):
        path = os.path.join(game, "Data", name)
        if not os.path.exists(path):
            continue
        data = open(path, "rb").read()
        for i in range(len(data) // RECORD):
            r = data[i * RECORD:(i + 1) * RECORD]
            out[(name, struct.unpack_from("<i", r, 0)[0])] = r[4:56].split(b"\0")[0].decode("latin-1")[:51]
    return out


def division_counts(game):
    """{division id: club count} of club.dat (581 bytes a record). Inference from the data: the int at +0x57
    is the club's division (the club_comp id): 20 clubs hold 7 (English Premier Division) and 24 each hold
    8, 9 and 10 in the 3.9.68 data, as the English divisions of 2001/02."""
    path = os.path.join(game, "Data", "club.dat")
    out = collections.Counter()
    if os.path.exists(path):
        data = open(path, "rb").read()
        for i in range(len(data) // 581):
            out[struct.unpack_from("<i", data, i * 581 + 0x57)[0]] += 1
    return out


def real_starts(r, year):
    """1 when the real season of a row begins with the year ("2011", "2010/11"): season_league_real_starts in
    src/recomp_rt/win/season_league.c."""
    real = str(r.get("real_season", ""))
    return real[:4] == str(year) and not real[4:5].isdigit()


def edition_season(file, year, by_season_file):
    """The season of the row that edition `year` of a league plays (season_league_edition, season_league.c): row Y
    when its real season begins with Y, else a row of Y - 1 whose real season begins with Y (a calendar-year league:
    edition 2002 of the Série A plays row 2001/02, the real 2002), else Y. The Argentine leagues play row Y
    (edition_is_year)."""
    if file in CALENDAR_START_FILES:
        return year
    for s in (year, year - 1):
        if any(real_starts(r, year) for r in by_season_file.get((s, file), [])):
            return s
    return year


# The Brazilian divisions take the clubs of their edition's row at a start (season_clubs_list_season in
# src/recomp_rt/win/season_clubs.c, 0.7.4 slice 21b). Ireland (item 260) and Argentina (slice 22b) do the same in the
# game; their expected lines were made with the season's row and list, and stay so here.
EDITION_ROW_FILES = {"bra_nat_first", "bra_nat_second", "bra_nat_third"}
BRA_LIST_DIVISIONS = ("Brazilian National First Division", "Brazilian National Second Division",
                      "Brazilian National Third Division")


def list_season(division, season, by_season_file, listed):
    """The season of the club list that a division takes at the start of `season` (season_clubs_list_season):
    Brazil's three divisions take the list of the Série C's edition row when the research has that Série C list
    (listed: the (season, division) pairs of the lists); a division of CALENDAR_LIST_FILES the row of its edition;
    the other divisions the season's."""
    if division in BRA_LIST_DIVISIONS:
        row = edition_season("bra_nat_third", season, by_season_file)
        if (row, BRA_LIST_DIVISIONS[2]) in listed:
            return row
        return season
    if division in CALENDAR_LIST_FILES:
        return edition_season(CALENDAR_LIST_FILES[division], season, by_season_file)
    return season


# F134 (was F126): the other calendar-year leagues take the list of their edition's row too (season_clubs_list_season:
# the file of the division's class, the Norwegian First Division with the Premier Division). A division with no list
# of that row has no list in that start.
CALENDAR_LIST_FILES = {
    "Swedish Premier Division": "swe_prm", "Swedish First Division": "swe_first",
    "Norwegian Premier Division": "nor_prm", "Norwegian First Division": "nor_prm",
    "Finnish Premier Division": "fin_prm", "Finnish First Division North": "fin_first",
    "Finnish First Division South": "fin_first", "Japanese J-League 1": "jap_j1", "Japanese J-League 2": "jap_j2",
    "Korean League": "kor_league", "American Major League": "usa_mls", "Russian Premier Division": "rus_prm",
    "Russian First Division": "rus_first",
}


def pick_row(found, file, k):
    """The row of the k-th object of a file in a season (module docstring)."""
    alone = [r for r in found if file in row_files(r)] or found
    main = [r for r in alone if "qualifying" not in r["comp"].lower()] or alone
    return main[min(k, len(main) - 1)]


# Slice 21c: the new cups of season_new_cups.c report the file of their def; their rows have comp_file "new" and are
# found by nation and comp (the same pairs as new_keys in src/recomp_rt/win/season_cups_more.c).
NEW_FILES = {("Turkey", "super cup"): "new_tur_super", ("Russia", "super cup"): "new_rus_super",
             ("Norway", "Norwegian Super Cup"): "new_nor_super", ("Russia", "league cup"): "new_rus_lge_cup",
             ("England", "Conference League Cup"): "new_conf_cup",
             ("Northern Ireland and Republic of Ireland", "All-Ireland cup"): "new_all_ireland",
             # 0.7.4 slice 25: the super cups
             ("Germany", "Supercup"): "new_ger_super", ("Brazil", "Supercopa do Brasil"): "new_bra_super",
             ("Sweden", "super cup"): "new_swe_super", ("Croatia", "super cup"): "new_cro_super",
             ("Denmark", "super cup"): "new_den_super",
             ("Italy", "Supercoppa di Lega di Seconda Divisione"): "new_ita_c2_super",
             ("Argentina", "Supercopa Argentina"): "new_arg_super", ("Argentina", "Trofeo de Campeones"): "new_arg_trofeo",
             ("Argentina", "Supercopa Internacional"): "new_arg_intl",
             # 0.7.4 slice 26: the league and regional cups that the original does not hold (new_keys of
             # season_cups_more.c). Without them their rows gave a not_in_game line and their objects a no_row line.
             ("Argentina", "cup"): "new_arg_cup", ("Argentina", "league cup"): "new_arg_lge_cup",
             ("Australia", "Australia Cup"): "new_aus_cup", ("Brazil", "Copa do Nordeste"): "new_bra_nordeste",
             ("Brazil", "Copa Verde"): "new_bra_verde", ("Brazil", "Copa Norte"): "new_bra_norte",
             ("Brazil", "Copa Centro-Oeste"): "new_bra_centro", ("Brazil", "Copa Sul-Sudeste"): "new_bra_sul",
             ("Brazil", "Primeira Liga"): "new_bra_liga", ("Portugal", "Ta\u00e7a da Liga"): "new_por_lge_cup",
             ("Finland", "Finnish League Cup"): "new_fin_lge_cup"}

# 0.7.4 slice 27 (C26): the qualifying of the Copa Libertadores has no rows of its own (season_club_cups.c,
# season_cup_liber_qual: its seasons come from liber_qual_held); it belongs to the Libertadores rows. The same for the
# qualifying of the Gold Cup, the OFC Nations Cup, the Africa Cup of Nations and the Asian Cup (0.7.4 slice 29c,
# season_nat_qual.c: their seasons come from `held`, the editions of the finals).
NO_ROW_FILES = {"new_liber_qual", "new_goldcup_qual", "new_ofc_qual", "new_acn_qual", "new_asian_qual"}


def new_matches(name, row):
    """A new competition of the shared module (season_comps.h, slice 28) and a row of comp_file "new": the module
    gives the object the name of each season's row, and keeps the name of the season before until its next
    change ("2018-19 UEFA Nations League" in 2019/20 holds the comp "UEFA Nations League")."""
    return name in (row["name"], row["comp"]) or (row["comp"] and row["comp"] in name)


def row_files(r):
    """The files of a row. A row of a new competition (comp_file "new") has the file of its def in
    src/recomp_rt/win/season_comps.c: "new_" and its comp in lower case with "_" for spaces ("Conference League"
    gives new_conference_league). The new cups of slice 21c have files of their own (NEW_FILES)."""
    if r["comp_file"] == "new" and (r["nation"], r["comp"]) in NEW_FILES:
        return [NEW_FILES[(r["nation"], r["comp"])]]
    return ["new_" + r["comp"].lower().replace(" ", "_") if f == "new" else f for f in r["comp_file"].split(";")]


_LEAGUE_PLAYOFFS = {}

# Files whose table holds both halves of a row of halves (0.7.2 league sizes, slice 14): it plays twice the meetings of
# the row's halves. Also tests/seasons/league_size_run.py HALVES_IN_TABLE.
# The Argentine second division plays rows 2002 to 2006 as one table of both halves (season_sizes_arg_second.c form_of).
HALVES_IN_TABLE = {"jap_j1", "kor_league", "arg_second"}


def league_playoffs():
    """{row id: encoded league row} of tools/seasons/encode_leagues.py (slice 19)."""
    if not _LEAGUE_PLAYOFFS:
        rows, _, problems = encode_leagues.encode()
        if problems:
            raise SystemExit("encode_leagues.py: " + problems[0])
        _LEAGUE_PLAYOFFS.update((e["id"], e) for e in rows)
    return _LEAGUE_PLAYOFFS



# Open item 259: the pairs whose play-off is played between the two divisions (the lower class's stage, season_sizes.c
# PLAYOFF_PAIRS) and whose places set_places sets. Their rows count only the direct places. Northern Ireland is a
# fixed exchange. The places of Ireland are an open item of their own, so neither is here.
CROSS_PLAYOFF = {"nor_prm", "nor_first", "swe_prm", "swe_first"}


def two_winners_first(r):
    """0.6.2 open item 63: 1 for a row whose 4 play-off places, just below its direct places, are two ties whose
    winners both go up (Série B from 2025: up 2, places 3 to 6), else 0. Gap row 56 (0.7.2): the game plays the two
    ties (src/recomp_rt/win/season_sizes_bra.c): +0xbe the row's up and +0xbf 4. A game loaded in a season of two
    meetings has no stage array, so its next season sends both winners' places up directly (Q247,
    season_playoffs_winners_up in src/recomp_rt/win/season_playoff_winners.c): +0xbe the row's up and 2, +0xbf 0."""
    e = league_playoffs().get(r["id"])
    if (e is None or "the two winners go up" not in (r["playoffs_text"] or "") or not isinstance(r["up"], int) or
            encode_leagues.count(e["po_up"]) != 4):
        return 0
    first = e["po_up"].split("-")[0]
    return 1 if first.isdigit() and int(first) == r["up"] + 1 else 0


def finalists_up(r):
    """Gap row 57 and open item 249 (0.7.2): 1 for a row whose play-off of its top 8 sends its two finalists up and
    has no direct place (Série B 2002 to 2005: up 2, play-off places 1 to 8; 2003 to 2005 the first two of a final
    group, 0.7.4 slice 21), else 0. The game plays it with +0xbe 0 and +0xbf 8, and both go up (season_playoffs_finalists_up, src/recomp_rt/win/season_sizes_bra.c)."""
    e = league_playoffs().get(r["id"])
    if e is None or r["up"] != 2 or encode_leagues.count(e["po_up"]) != 8:
        return 0
    return 1 if e["po_up"].split("-")[0] == "1" else 0


NOT_PLAYED = "not played in the game"


def not_played(r):
    """A row of a competition that the game does not play by a decision, marked in its notes column (the National
    League Cup from 2024/25, Q336: the game holds no under-21 sides). The one source for the not_in_game check and
    league_stalls: such a row counts as not held."""
    return NOT_PLAYED in (r.get("notes") or "")


# 0.7.4 slice 22: the leagues of a short calendar move play two seasons of one edition (season_calendar_move.h): the
# season of 2026 (row 2025/26) and the season 2026/27 of Japan are both edition 2026.
# F443: three more editions that two seasons of the report both show, each played once (checked in the
# 0.8.3 turbo chain, run-logs/083-fmt-new):
# - Argentina 2016: the 2016 transition tournament (16 clubs, in the game's season 2015) and the 2016/17 season (season
#   2016) both hold edition 2016 (rows arg-usa-16 and arg-usa-43; a continuous 2001 game of 0.8.2 has the same lines);
# - Russia 2011: the long 2011/12 season of two rows (rus-tur-10 and rus-tur-11, March 2011 to May 2012) is one edition
#   across the seasons 2010 and 2011; the next edition is set up in 2012;
# - Finland 2019: the 2020 season began on 1 July 2020 (the pandemic), after the end line of 1 June 2020, so that line
#   still holds edition 2019. The edition 2019 played once (27 matches a club).
REPEATED_EDITIONS = {("jap_j1", 2026), ("jap_j2", 2026), ("arg_prm", 2016), ("arg_second", 2016), ("rus_prm", 2011),
                     ("rus_first", 2011), ("fin_prm", 2019), ("fin_first", 2019)}

# The calendar-year leagues whose start report (1 August) is not read by league_stalls: they hold the year before at
# 1 August and move on by the end of the season (run 8b, 2019 start: arg_prm 2020 at the 2021/22 start, 2021 at its end).
CALENDAR_START_FILES = {"arg_prm", "arg_second"}


# F387: a draw that the game could not make. The club chains and the cup forms print
# "recomp: <module>: <file> <year>: FAILED (<why>), the cup ends" (season_club_chain_game.c and
# season_cup_forms_game.c, failed). The game runs on, so no box, exit code or stall shows it. Every verdict of a run
# reads these lines.
FAILED_LINE = re.compile(r"^recomp: ([^:]+): (.*\bFAILED \(.*)$")


def failed_lines(log):
    """The FAILED lines of a log file, in file order. A log that is not there gives none."""
    try:
        with open(log, encoding="latin-1") as f:
            return [line.rstrip("\n") for line in f if "FAILED (" in line and FAILED_LINE.match(line.rstrip("\n"))]
    except OSError:
        return []


def league_advance(reports):
    """--league-advance: the league stalls of the reports, and the FAILED lines of the stderr.txt beside each one."""
    comps = [c for path in reports for c in read_report(path)[1]]
    logs = dict.fromkeys(os.path.join(os.path.dirname(os.path.abspath(p)), "stderr.txt") for p in reports)
    return league_stalls(comps) + [f"{log}: {line}" for log in logs for line in failed_lines(log)]


def league_stalls(comps, rows=None):
    """Gate check (O278, O282): the divisions whose edition does not move on from one season to the next. comps: the
    comp lines of one or more reports, the legs of a soak in leg order. A division is a file of a table row with a
    numbered tier. Each object (its slot) holds a year at the end of each season (1 June). It must be later than at
    the end of the season before, unless the object waits for a later edition (its year is after the season). The
    first value of a season is kept (a report from before F389 has a loaded leg's state under the season before).
    A season with a start report (1 August) and no end report (the last season of a run that ends before June) is
    checked at its start, but only for an object that holds the season's own year at two or more other season starts
    of the run, and at all of them. Argentina's leagues move on around 1 August (some starts hold the year before),
    so their start report is not read. A league
    that stops (Serie A at its 2015 edition from 2016/17 on) keeps its year. Objects with no year (1900 to 2200)
    give no line, as in differences().
    F135: a season in which every row of a division file says not held (or not played) gives no line for that file.
    O324: the domestic cups too, the files of the rows with tier "cup" (each object of the file, league or cup kind).
    A cup is checked in a season only when the table holds it in that season and the season before: a season where
    its row says not held or not played in the game (not_played), or where it has no row (before its first or after
    its last edition), gives no line.
    Returns lines "<season>: <file> (<name>) ..."."""
    if rows is None:
        rows = make_rules.read_rows()
    divisions = {f for r in rows if isinstance(r["tier"], int) for f in row_files(r)}
    cup_held = collections.defaultdict(set)         # cup file: the seasons the table holds it
    # F135: a division file whose rows of a season all say not held (the OFC Champions League of 2020/21, continental
    # rows have a numbered tier) has no edition that season: the object keeps its last edition until the next one
    # starts on its own day (the third case of the shared rule, season_comps.h; season_club_cups.c cups_before).
    division_held, division_gap = collections.defaultdict(set), collections.defaultdict(set)
    for r in rows:
        is_held = "not_held" not in (r["clubs"], r["format"]) and not not_played(r)
        if r["tier"] == "cup" and is_held:
            for f in row_files(r):
                cup_held[f].add(r["season"])
        if isinstance(r["tier"], int):
            for f in row_files(r):
                (division_held if is_held else division_gap)[f].add(r["season"])
    years = {"start": collections.defaultdict(dict), "end": collections.defaultdict(dict)}
    names = {}
    for c in comps:
        file = c["file"]
        if c["phase"] not in years or not 1900 <= c["year"] <= 2200:
            continue
        if (c["kind"] == "league" and file in divisions) or (file in cup_held and file not in divisions):
            years[c["phase"]][(c["slot"], file)].setdefault(c["season"], c["year"])
            names[(c["slot"], file)] = c["name"]

    def held(file, season):
        if file in divisions and season in division_gap[file] and season not in division_held[file]:
            return False
        return file not in cup_held or (season in cup_held[file] and season - 1 in cup_held[file])

    out = []
    for key in sorted(names):
        ends, starts = years["end"].get(key, {}), years["start"].get(key, {})
        for season in sorted(ends):
            before, now = ends.get(season - 1), ends[season]
            if before is not None and before <= season - 1 and now <= before and held(key[1], season):
                out.append(f"{season}: {key[1]} ({names[key]}) holds edition {now} at the end of "
                           f"{season}/{(season + 1) % 100:02d}, as at the end of the season before: it did not move on")
        for season in sorted(starts):
            before = ends.get(season - 1)
            if season in ends or before is None or before > season - 1 or not held(key[1], season):
                continue
            if key[1] in CALENDAR_START_FILES:
                continue
            # The object moved on by 1 August in this run: at two or more other season starts it holds the
            # season's own year, and at no other start an earlier one.
            others = [starts[x] - x for x in starts if x != season]
            if len(others) < 2 or any(d < 0 for d in others) or not all(d == 0 for d in others):
                continue
            if starts[season] <= before:
                out.append(f"{season}: {key[1]} ({names[key]}) holds edition {starts[season]} at the start of "
                           f"{season}/{(season + 1) % 100:02d}, as at the end of the season before, though it moved "
                           f"on by 1 August in the other seasons of the run: it did not move on")
    return out


def differences(seasons, comps, rows):
    """A sorted list of (season, kind, text)."""
    by_season_file = collections.defaultdict(list)
    for r in rows:
        for f in row_files(r):
            by_season_file[(r["season"], f)].append(r)
    # One entry per object and season: the start and end lines together.
    objects = collections.OrderedDict()
    for c in comps:
        objects.setdefault((c["season"], c["slot"]), {})[c["phase"]] = c
    out = set()
    files_in_report = {c["file"] for c in comps}
    nations = set()
    held = collections.defaultdict(set)
    held_new = collections.defaultdict(set)         # the names of the new competitions of each season (slice 28)
    nth = collections.Counter()
    for (season, _), phases in objects.items():
        c = phases.get("start") or phases["end"]
        both = [x for x in (phases.get("start"), phases.get("end")) if x]
        held[season].add(c["file"])
        if c["file"].startswith("new_"):
            held_new[season].add(c["name"])
        found = by_season_file.get((season, c["file"]), [])
        if not found and c["file"].startswith("new_"):
            # A new competition of the shared module (season_comps.h, slice 28): the rows of comp_file "new"
            # with the object's name (the module gives it the name of each season's row).
            found = [r for r in by_season_file.get((season, "new"), []) if new_matches(c["name"], r)]
        k = nth[(season, c["file"])]
        nth[(season, c["file"])] += 1
        if not found:
            # The game makes the friendly competitions by chance at each start,
            # and the rules table has no rows for them. So they give no line.
            if c["file"] not in FRIENDLY_FILES and c["file"] not in NO_ROW_FILES:
                out.add((season, "no_row", f"{c['file']} ({c['name']}): no table row"))
            continue
        # Slice 20: a second object of a file that waits for a later season (the second Greek group between its
        # editions) and has no row of its own this season gives no line.
        own = [x for x in found if c["file"] in row_files(x)]
        if k >= len(own) and own and not any(season - 1 <= x["year"] <= season + 1 for x in both):
            continue
        r = pick_row(found, c["file"], k)
        # A start report alone (--start-only): a Brazilian division (EDITION_ROW_FILES) holds the edition of its
        # year, which plays the row of that edition (season_league_edition_row): at the start of 2002/03 the Série A
        # plays its 2002 edition, row 2001/02 (the real 2002), not row 2002/03. A full run keeps the row of the
        # season, as its end line holds the next edition.
        if c["file"] in EDITION_ROW_FILES and "end" not in phases and isinstance(r["tier"], int):
            ed = edition_season(c["file"], c["year"], by_season_file)
            if ed != season and by_season_file.get((ed, c["file"])):
                r = pick_row(by_season_file[(ed, c["file"])], c["file"], k)
        nations |= {x["nation"] for x in found if isinstance(x["tier"], int)}
        label = f"{c['file']} ({c['name']}), row {r['id']}"
        table_held = "not_held" not in (r["clubs"], r["format"]) and not not_played(r)
        # Some objects of a record hold no year at +0x40 (French CFA and French Lower Division of fra_first): the
        # value is whatever the memory holds and changes from build to build, so such an object gives no line.
        if not any(1900 <= x["year"] <= 2200 for x in both):
            continue
        # The year of an object is the season (club competitions), the year of the final (the World Cup holds
        # 2002 in 2001/02) or the first year of a qualifying campaign (2000 for the 2002 World Cup). An object
        # with a later year waits for a later edition (the World Cup holds 2006 in 2002/03).
        if not any(season - 1 <= x["year"] <= season + 1 for x in both):
            if table_held:
                out.add((season, "idle", f"{label}: the game waits for {c['year']}, the table holds it"))
            continue
        if not table_held:
            out.add((season, "not_held", f"{label}: the game holds {c['year']}, the table says not held"))
        for key in ("clubs", "subs_used", "bench"):
            values = sorted({x[key] for x in both})
            if isinstance(r[key], int) and r[key] not in values:
                game = "/".join(str(v) for v in values)
                out.add((season, key, f"{label}: game {game}, table {r[key]} ({r[key + '_text'][:80]})"))
        if c["kind"] == "league" and isinstance(r["tier"], int):     # a division, not a group tournament
            # The places of the row's edition. A calendar-year row (real season "2007" for 2006/07) is the edition of
            # the end line: at the start of 2006/07 the Allsvenskan object still plays 2006 (year 2006), at its end
            # 2007 (season_sizes_edition, season_sizes.c, reads the rows in the same way).
            real = str(r.get("real_season", ""))
            c = next((x for x in both if real.isdigit() and x["year"] == int(real)), c)
            # Item 286: edition Y of the Argentine second division plays row Y (season_league.c edition_is_year), the
            # real season that ends in it ("2016" for row 2015). Its object moves on after the start line (14 July),
            # so that line of season Y still holds edition Y - 1 and the end line holds edition Y, with row Y's places.
            # The Primera moves on in the same way (season_league.c edition_is_year): a running game's start line of 2021
            # holds edition 2020, so its places and rounds are those of row 2020.
            if c["file"] in CALENDAR_START_FILES:
                # 0.7.4 slice 22b: the edition of row Y is Y + 1 for the calendar years 2015, 2016 (the short season)
                # and from 2021, else Y (season_arg_cal.c season_arg_cal_row, read backwards).
                ed = r["season"] + 1 if r["season"] in (2014, 2015) or r["season"] >= 2020 else r["season"]
                c = next((x for x in both if x["year"] == ed), c)
                both = [x for x in both if x["year"] == ed] or both
            for key, extra in (("up", "playoff_up"), ("down", "playoff_down")):
                want = r[key]
                # A top division (no division above, -1) sends nobody up: the class's up places of the Série A (4 in
                # 2001/02) or the MLS (1) only mark rows.
                if want == "na" and (c[key] == 0 or (key == "up" and c.get("above") == -1)):
                    continue
                # Open item 281: a row of any league with no number from the research (the Druga HNL of 2008/09, 2009/10
                # and 2012/13 among them) gives the game's places nothing to differ from.
                if want == "unknown":
                    continue
                accept = {c[key], c[key] + (1 if c[extra] else 0), c[key] + c[extra]}
                # Open item 259: the play-off of these pairs is between the two divisions, so no club surely moves
                # through it and the row counts the direct places only (nor_prm 2005 "13th-14th (2)" and the 12th
                # in the play-off). season_sizes.c set_places reads them in the same way.
                if c["file"] in CROSS_PLAYOFF:
                    accept = {c[key]}
                # 0.6.2 open item 63: two ties whose winners both go up, 4 places just below the direct places (Série B
                # from 2025). The game plays them (gap row 56), or with no stage array sends both winners' places up
                # directly (Q247, season_playoffs_winners_up): the row's places and 2. Gap row 57: the two finalists
                # of the top 8 go up, no direct place.
                if key == "up" and two_winners_first(r):
                    accept = {c[key]} if c[extra] == 4 else {c[key] - 2}
                if key == "up" and finalists_up(r) and c[extra] == 8:
                    accept = {c[key] + 2}
                if not isinstance(want, int) or want not in accept:
                    out.add((season, key, f"{label}: game {c[key]} (+{c[extra]} play-off places), "
                                          f"table {want} ({r[key + '_text'][:80]})"))
            # Slice 19: the places of the encoded play-off text.
            e = league_playoffs().get(r["id"])
            if e is not None and r["playoffs"] != "unknown":
                want = (encode_leagues.count(e["po_up"]), encode_leagues.count(e["po_down"]))
                game = (c["playoff_up"], c["playoff_down"])
                same = game == want if e["po_status"] == "ok" else bool(sum(game)) == bool(sum(want))
                # Item 291: rows 2002 and 2003 of the second division name the promoción in their text, and the encoded
                # row holds no places for it: the game plays it with the two clubs after the direct places.
                if c["file"] == "arg_second" and game == (2, 0) and "promoci" in r["playoffs_text"].lower():
                    same = True
                if two_winners_first(r) and game[0] != 4:   # open item 63: no stage, the places go up directly
                    same = game == (0, want[1])
                if not same:
                    out.add((season, "playoffs", f"{label}: game {game[0]} up and {game[1]} down play-off places, "
                                                 f"table {want[0]} and {want[1]} ({r['playoffs_text'][:80]!r})"))
            # 0.7.2 league sizes, slice 1: the meetings of each pair (+0x3c, the report's rounds column of a league)
            # and the rounds of the table, meetings x (n' - 1) with n' the game's count rounded up to even, against
            # the encoded row (meetings; rounds = meetings x (n' - 1) + extra of the row's count).
            # A row of halves gives the meetings of each half; the table of J1 and of the K League holds both halves
            # (0.7.2 slice 14, src/recomp_rt/win/season_sizes_asia.c), so it plays twice them.
            if e is not None and isinstance(e["meetings"], int):
                meet = sorted({x["rounds"] for x in both if x["rounds"] > 0})
                # The second division's row of 25 clubs (2001/02) keeps the class: an Apertura of one meeting.
                table_meet = e["meetings"] * (2 if e["halves"] == 1 and c["file"] in HALVES_IN_TABLE and
                                              not (c["file"] == "arg_second" and r["clubs"] == 25) else 1)
                if meet and meet != [table_meet]:
                    out.add((season, "meetings", f"{label}: game {'/'.join(map(str, meet))}, table "
                                                 f"{table_meet}"))
            # Rounds only for one table with no derby round: the game's object of a season of halves or zones
            # holds other counts.
            if e is not None and isinstance(e["rounds"], int) and e["zones"] == "-" and not e["extra"] \
                    and not e["halves"]:
                made = sorted({x["rounds"] * (x["clubs"] + x["clubs"] % 2 - 1) for x in both
                               if x["rounds"] > 0 and x["clubs"] > 1})
                if made and made != [e["rounds"]]:
                    out.add((season, "rounds", f"{label}: game {'/'.join(map(str, made))}, table {e['rounds']} "
                                               f"({e['meetings']} meetings, zones {e['zones']}, extra {e['extra']})"))
        shown = make_names.shown_name(r["name"])
        if shown and c["name"] not in (r["name"], shown):
            out.add((season, "name", f"{label}: game {c['name']!r}, table {r['name']!r}"))
    out |= uefa_format_differences(rows)
    for s in sorted({x["season"] for x in seasons}):
        for r in rows:
            if r["season"] != s or r["comp_file"] == "na" or "not_held" in (r["clubs"], r["format"]) or not_played(r):
                continue
            files = row_files(r)
            if any(f in held[s] for f in files):
                continue
            if r["comp_file"] == "new" and any(new_matches(n, r) for n in held_new[s]):
                continue
            if r["nation"] in nations or any(f in files_in_report for f in files):
                out.add((s, "not_in_game", f"{r['id']} {r['comp_file']} {r['name']!r} ({r['nation']})"))
    return sorted(out)


def club_records(folder):
    """{id: long name} of club.dat in a data folder (581 bytes a record: id +0, long name +4)."""
    path = os.path.join(folder, "club.dat")
    out = {}
    if os.path.exists(path):
        data = open(path, "rb").read()
        for i in range(len(data) // 581):
            r = data[i * 581:(i + 1) * 581]
            out[struct.unpack_from("<i", r, 0)[0]] = r[4:56].split(b"\0")[0].decode("latin-1")
    return out


def division_records(folder):
    """{long name: id} of club_comp.dat in a data folder."""
    path = os.path.join(folder, "club_comp.dat")
    out = {}
    if os.path.exists(path):
        data = open(path, "rb").read()
        for i in range(len(data) // RECORD):
            r = data[i * RECORD:(i + 1) * RECORD]
            out.setdefault(r[4:56].split(b"\0")[0].decode("latin-1"), struct.unpack_from("<i", r, 0)[0])
    return out


DATA_COUNTING = {"IrePrm", "IreFirst", "PolFirst", "NorFirst"}     # the classes that count the clubs of the data


def new_division_alias(division, season, rows):
    """Slice 20: the record whose clubs a list names. A new division that lives in the object of a group division
    holds its clubs in the object's record: the club moves put them in a group, the first-season merge of the class
    makes the parent record their division and the group their tag (GerFirst::create_table 0x5db23e,
    SpaSecondB::load_group_clubs 0x856cdc, PorSecondB::create_table 0x7d240c). So the lists of the groups of one
    season are one list of the parent: the 3. Liga (one ger_regional row), Primera Federación (spa_second_b of 40)
    and Liga 3 (por_second_b of 24 or fewer)."""
    def row(file):
        found = [r for r in rows if r["season"] == season and r["comp_file"] == file]
        return found
    if division == "German Regional Division North" and len(row("ger_regional")) == 1:
        return "German Regional"
    if division in ("Spanish Second Division B1", "Spanish Second Division B2"):
        r = row("spa_second_b")
        if r and isinstance(r[0]["clubs"], int) and r[0]["clubs"] <= 48:
            return "Spanish Second Division B"
    if division.startswith("Spanish Second Division B") and season == 2020:      # 0.7.4 S14: the five groups
        return "Spanish Second Division B"
    if division in ("Portuguese Second Division B North", "Portuguese Second Division B Central"):
        r = row("por_second_b")
        if r and isinstance(r[0]["clubs"], int) and (r[0]["clubs"] <= 30 or
                                                     2005 <= season <= 2008 or 2013 <= season <= 2020):
            return "Portuguese Second Division B"       # 0.7.4 slice 12c: the real series, one list in North
    return division


def club_record_names(season):
    """Slice 15b: {(division, real name of the club moves table): the name of the new club record} of a season
    (tools/seasons/make_club_records.py). RECOMP_CLUB_RECORDS=off: none."""
    if os.environ.get("RECOMP_CLUB_RECORDS") == "off":
        return {}
    import make_club_records
    out, _errors = make_club_records.build()
    return {(r[1], r[2]): r[3] for r in out if r[0] == season}


def club_differences(seasons, comps, clubs, data_dir, rows=()):
    """The club moves of the start season (slice 15): for each division with a club list of the table
    (tools/seasons/make_clubs.py) whose league is in the report, the listed clubs that the database holds
    must be the clubs of that division at the start. One difference line per division that differs."""
    start = seasons[0]
    if start["start"] == 2001 and start["rules"] == "off":
        return set()                                   # the base game moves no club
    season = start["season"]
    records = division_records(data_dir)
    names = club_records(data_dir)
    # A league with no club count (+0x3e is 0) is a table entry that the game does not play: the French Lower
    # Division (FraFirst class, record 15) in every start, the base game too. The game keeps no club in such a
    # division: the clubs of the divisions it does not play go to "A Lower Division" before the start (a base
    # game run of 2001/02 with France shows French CFA and Lower Division with 0 clubs and 558 in A Lower
    # Division), so its list is not compared.
    in_report = {c["record"] for c in comps if c["season"] == season and c["kind"] == "league" and c["clubs"] > 0}
    # A class that counts the clubs of the data (season_clubs.c) has no club count when the moves leave its
    # division empty. That must fail, so such a league with no clubs is a difference.
    emptied = {c["record"]: c["class"] for c in comps if c["season"] == season and c["kind"] == "league"
               and c["clubs"] == 0 and c["class"] in DATA_COUNTING}
    # By name: the trim of the club table (database_trim_club_table 0x5267c0) gives the clubs new ids, so the
    # ids of the report are not those of club.dat. The club table holds each name once per nation; a name in
    # two nations counts once here, which the check accepts.
    game = collections.defaultdict(set)
    for c in clubs:
        if c["season"] == season and c["phase"] == "start":
            game[c["division"]].add(c["name"])
    held = set(names.values())
    plain_to = collections.defaultdict(set)
    for n in held:
        plain_to[make_clubs.plain_name(n)].add(n)
    lists = collections.OrderedDict()
    # Slice 15b: the new club records of the start season. Its own name: cf6e4633 gave it the name of the
    # division records above, so no division had a record and no club_list line came (0.6.2 open item 142).
    new_records = club_record_names(season)
    built = make_clubs.build()[0]
    by_season_file = collections.defaultdict(list)
    for r in rows:
        for f in row_files(r):
            by_season_file[(r["season"], f)].append(r)
    listed_pairs = {(x[0], x[1]) for x in built}
    for s, division, club_id, club, _ in built:
        if s != list_season(division, season, by_season_file, listed_pairs):
            continue
        if names.get(club_id) == club or club in held:
            name = club
        elif club_id == -1 and (division, club) in new_records:
            name = new_records[(division, club)]
        else:                               # the plain form, when one club of the database has it (season_clubs.c)
            name = make_clubs.plain_match(club, plain_to.get(make_clubs.plain_name(club), set()))
        lists.setdefault(new_division_alias(division, season, rows), []).append(name)
    out = set()
    for division, listed in lists.items():
        rec = records.get(division)
        if rec in emptied:
            out.add((season, "club_list", f"{division}: no clubs at the start ({emptied[rec]} counts the clubs of "
                                          f"the data)"))
        if rec is None or rec not in in_report:
            continue
        found = [n for n in listed if n]
        have = game[rec]
        absent = sorted(n for n in found if n not in have)
        others = sorted(have - set(found))
        if absent or others:
            out.add((season, "club_list", f"{division}: {len(found) - len(absent)} of {len(found)} listed clubs that "
                                          f"the database holds ({len(listed)} listed), {len(others)} other clubs, "
                                          f"{len(have)} in all; not in it: {', '.join(absent) or '-'}; others: "
                                          f"{', '.join(others) or '-'}"))
    return out


def division_differences(comps, clubs):
    """Slice 18: at each season start, a league of the size table (tools/recomp/league_sizes.py) holds as many clubs
    in its division (the club lines, club +0x57) as its table has rows (+0x3e). More clubs than rows play no match;
    fewer leave the table short."""
    sys.path.insert(0, os.path.join(ROOT, "tools", "recomp"))
    import league_sizes
    files = {f for _c, f, _r, stores in league_sizes.CLASSES if stores}
    held = collections.Counter((c["season"], c["division"]) for c in clubs if c["phase"] == "start")
    out = set()
    for c in comps:
        if c["phase"] != "start" or c["kind"] != "league" or c["file"] not in files or c["clubs"] <= 0:
            continue
        if c["year"] > c["season"] + 1:                 # slice 20: a league that waits for a later season
            continue
        n = held.get((c["season"], c["record"]), 0)
        if n != c["clubs"]:
            out.add((c["season"], "division_clubs", f"{c['file']} ({c['name']}): {n} clubs in the division, "
                                                    f"{c['clubs']} in its table"))
    return out


def uefa_format_differences(rows):
    """Slice 22: the stages that the Champions League and the UEFA Cup played in a season (their end lines)
    against the "Rounds (clubs):" list of the row. Champions League: the clubs of a second group stage and of the
    first knockout round. UEFA Cup: the clubs of the group stage and of the knockout round after it (0 and 0 for
    a row with no groups)."""
    import re
    out = set()
    for u in UEFA_LINES:
        if u["phase"] != "end":
            continue
        found = [r for r in rows if r["season"] == u["season"] and r["comp_file"] == u["file"]
                 and "qualifying" not in r["comp"].lower()]
        if not found:
            continue
        r = found[0]
        text = r["format_text"] or ""
        groups = re.search(r"Groups (\d+)", text)
        groups2 = re.search(r"Groups 2 (\d+)", text)
        ko = re.search(r"\b(?:KO|R3) (\d+)\.", text) or re.search(r"\bKO (\d+)", text)
        # Slice 25 (2024/25 on): the league phase of 36 is the group stage, and its knockout stage is the
        # play-offs and the round of 16 ("League phase 36, KO play-offs 16, R16 16"): 16 + 16 - 8 = 24 clubs.
        league = re.search(r"League phase (\d+)", text)
        r16 = re.search(r"\bR16 (\d+)", text)
        league_po = re.search(r"\bKO play-offs (\d+)", text)
        if league and r16 and league_po:
            want = (0 if u["file"] == "european_cup" else int(league.group(1)),
                    int(league_po.group(1)) + int(r16.group(1)) - int(league_po.group(1)) // 2)
            game = (u["groups2"] if u["file"] == "european_cup" else u["groups"], u["ko_clubs"])
            if game != want:
                out.add((u["season"], "format", f"{u['file']}, row {r['id']}: game {game[0]} and {game[1]} clubs "
                                                f"in the league phase and its knockout stage, table {want[0]} and "
                                                f"{want[1]}"))
            continue
        if u["file"] == "european_cup":
            if not ko:
                continue
            want = (int(groups2.group(1)) if groups2 else 0, int(ko.group(1)))
            game = (u["groups2"], u["ko_clubs"])
            words = ("in a second group stage", "in the first knockout round")
        else:
            want = (int(groups.group(1)), int(ko.group(1)) if ko else 0) if groups else (0, 0)
            # Slice 24: knockout round play-offs (2021/22 on) are one knockout stage with the round of 16: its
            # 16 clubs and the 8 group winners who enter the round of 16.
            ko_po = re.search(r"\bKO play-offs (\d+)", text)
            if groups and ko and ko_po:
                want = (want[0], int(ko_po.group(1)) + int(ko.group(1)) - int(ko_po.group(1)) // 2)
            game = (u["groups"], u["ko_clubs"])
            words = ("in the group stage", "in the knockout round after it")
        if game != want:
            out.add((u["season"], "format", f"{u['file']}, row {r['id']}: game {game[0]} clubs {words[0]} and "
                                            f"{game[1]} {words[1]}, table {want[0]} and {want[1]}"))
    return out


def expected_path(name):
    return os.path.join(EXPECTED_DIR, name + ".tsv")


def read_expected(name):
    path = expected_path(name)
    if not os.path.exists(path):
        return None
    out = set()
    with open(path, encoding="utf-8") as f:
        for line in f:
            if line.startswith("#") or not line.strip():
                continue
            s, kind, text = line.rstrip("\n").split("\t", 2)
            out.add((int(s), kind, text))
    return out


def write_expected(name, diffs, seasons):
    os.makedirs(EXPECTED_DIR, exist_ok=True)
    old = read_expected(name) or set()
    keep = {d for d in old if d[0] not in seasons}           # seasons that this report does not hold
    with open(expected_path(name), "w", encoding="utf-8") as f:
        f.write("# Differences between the rules report and the rules table that the check accepts. Made by\n"
                "# tests/seasons/rules_report_check.py --update-expected. Columns: season, kind, text.\n")
        for s, kind, text in sorted(keep | set(diffs)):
            f.write(f"{s}\t{kind}\t{text}\n")
    print(f"expected differences written: {expected_path(name)}")


def first_and_again(log):
    """0.6.2 item 135: the competitions with both news sentences in one season, the first edition of the new
    competitions module (season_comps.c) and the return after a gap (season_new_cups.c), as the Conference Cup of
    2004/05 had. A list of failure texts."""
    said = collections.defaultdict(set)
    for m in re.finditer(r"season change: news (\d{4}/\d\d): The (.+?) is played (for the first time|again)", log):
        said[(m.group(1), m.group(2))].add(m.group(3))
    fails = [f"{s}: the {name} is played for the first time and again" for (s, name), kinds in sorted(said.items())
             if len(kinds) > 1]
    # The lead's ruling on Max's rule of real life (5 November 2026): a cup with real editions before says
    # "played again", one held for the first time ever says "for the first time". Checked when the run logs the
    # cup's sentence: a run without the nation or the season has none. A run that must have it checks that itself
    # (uefa_formats_run "change": the Conference Cup).
    for (s, name), want in NEWS_KIND.items():
        got = said.get((s, name))
        if got and got != {want}:
            fails.append(f"{s}: the {name} is played {'/'.join(sorted(got))}, not {want}")
    return fails


# 0.6.2 item 135: the sentence of a new competition's first season in the game. The Conference League Cup ran
# from 1979/80 to 2000/01 and came back in 2004/05; the Superfinalen of 2009 was the first official edition.
# Item 145: the All-Ireland cup starts with its first real edition, the Setanta Cup of 2005 (row 2004/05), and
# comes back in 2009/10 after the season with no edition.
NEWS_KIND = {("2004/05", "Conference Cup"): "again", ("2009/10", "Superfinalen"): "for the first time",
             ("2004/05", "Setanta Cup"): "for the first time", ("2009/10", "Setanta Sports Cup"): "again"}


# ---- The format-row check (0.7.4 slice 1; spec Testing, L4 to L6; docs/research/2026-12-01-format-shapes.md) ----

FORMAT_SKIP = {"not_held", "not_played", "new"}     # presence is the rules report's check (no_row, not_held, idle)
OPTIONAL_PIECES = {"tiebreak"}                      # a match only when clubs are level: the game may not need it


def nation_in(nation, nations):
    """A row's nation is one of the run's nations ("Northern Ireland and Republic of Ireland" for both). No list:
    every nation and the continental and international rows."""
    return not nations or nation in nations or any(n in nations for n in nation.split(" and "))


def known_not_in_game():
    """{file}: the files whose rows the expected differences of the rules report list as not_in_game (a division
    that the game does not hold, such as the French CFA, in any run). Such a league has no end line and does not fail."""
    out = set()
    for name in sorted(os.listdir(EXPECTED_DIR)):
        with open(os.path.join(EXPECTED_DIR, name), encoding="utf-8") as f:
            for line in f:
                cells = line.rstrip("\n").split("\t", 2)
                if len(cells) == 3 and cells[1] == "not_in_game" and cells[0].isdigit():
                    words = cells[2].split()
                    if len(words) > 1 and words[1] != "new" and not words[1].endswith("_rules"):
                        out.add(words[1])
    return out


def stuck_leagues(table, by_season_file, held_seasons, nations):
    """The leagues that the game keeps in an old edition or leaves out (0.7.4 slice 1b: the K League stayed in 2005
    for a whole start and the row-by-row compare passed it, because it skips an object whose edition is outside
    the season's window). From the end format lines, for each league (a file of a format row of kind league) in a
    season where the table holds it (a row that is not not_held and not not_played; an accepted row counts, because
    it accepts only the play-off against a division outside the game):
    - an end line with an edition before season - 1: "<file>: no format line for season Y";
    - an end line that repeats the edition of the season before: "<file>: the format line of season Y repeats
      edition E of season Y-1";
    - a slot that held a real edition (1900 to 2200) in an earlier season and shows another value now (0, 2998):
      the same "no format line" text. A slot that never held a real edition is dormant and gives no line;
    - a slot that shows 0 or 2998 while another slot of the file holds a real edition is not a line;
    - no end line of the file in a season that has end lines: the same text, unless the expected differences of
      the rules report list the row as not_in_game (known_not_in_game). Only for a nation that has an end
      line of some file in the report (a run of other nations does not hold this one).
    A league that is not held in a season gives no line."""
    ends = collections.defaultdict(dict)                      # (slot, file): {season: edition of the end line}
    end_seasons = set()
    for f in FORMAT_LINES:
        if "lost" not in f and f["phase"] == "end":
            ends[(f["slot"], f["file"])][f["season"]] = f["year"]
            end_seasons.add(f["season"])
    held = collections.defaultdict(dict)                      # file: {season: row}
    nation_of = {}
    for (season, file), found in by_season_file.items():
        for r in found:
            nation_of.setdefault(file, r["nation"])
            t = table.get(r["id"])
            if (t and t["kind"] == "league" and t["shape"] not in FORMAT_SKIP
                    and nation_in(r["nation"], nations) and "not_held" not in (r["clubs"], r["format"])
                    and not not_played(r) and season in held_seasons and file in row_files(r)):
                held[file][season] = r
    present = {nation_of[file] for (_, file) in ends if file in nation_of}
    out = []
    outside = known_not_in_game()
    for (slot, file), editions in sorted(ends.items(), key=lambda x: (x[0][1], x[0][0])):
        rows = held.get(file, {})
        real = [y for y in sorted(editions) if 1900 <= editions[y] <= 2200]
        same = [e for (_, f), e in ends.items() if f == file]               # the slots of the file
        for season in sorted(editions):
            year = editions[season]
            if season not in rows:
                continue
            if 1900 <= year <= 2200:
                if year < season - 1:
                    out.append(f"{file}: no format line for season {season} (slot {slot} holds edition {year}, the "
                               f"league did not move on; row {rows[season]['id']})")
                elif editions.get(season - 1) == year and (file, year) not in REPEATED_EDITIONS:
                    out.append(f"{file}: the format line of season {season} repeats edition {year} of season "
                               f"{season - 1} (slot {slot}, row {rows[season]['id']})")
            elif real and real[0] < season and not any(1900 <= e.get(season, 0) <= 2200 for e in same):
                out.append(f"{file}: no format line for season {season} (slot {slot} held edition "
                           f"{editions[real[0]]} in {real[0]} and shows {year} now; row {rows[season]['id']})")
    for file, rows in sorted(held.items()):
        if nation_of.get(file) not in present and not any(n in present for n in nation_of.get(file, "").split(" and ")):
            continue
        slots = [e for (_, f), e in ends.items() if f == file]
        for season in sorted(rows):
            if season in end_seasons and not any(season in e for e in slots) and file not in outside:
                out.append(f"{file}: no format line for season {season} (no end line of the file; row "
                           f"{rows[season]['id']})")
    return out


BELOW_ACCEPTED = {}      # row id: True when no_division_below accepted it (the last format_check)
NOTE_LINES = []         # F379: the formatnote lines of the last report read (the keys of noted seasons)
LATE_NOT_COMPARED = []  # F378: rows of a cup of the cup forms whose edition draws its last step after the run ends


def cup_form_last_day(file, edition):
    """'YYYY-MM-DD' of the last match day of the form of a cup of the cup forms (new_cup_forms.tsv) for an edition,
    "" when the table has no form: the last date of the last step ("@d.m", "+" for the next year)."""
    form = None
    for f, first, _, text, _ in make_format_table.make_new_cup_forms.rows():
        if f == file and first <= edition:
            form = text
    if not form:
        return ""
    at = [w for w in form.split("|")[-1].split() if w.startswith("@")]
    if not at:
        return ""
    day = at[-1][1:].split(",")[-1]
    year = edition + 1 if day.endswith("+") else edition
    d, m = (int(x) for x in day.rstrip("+").split(".")[:2])
    return f"{year:04d}-{m:02d}-{d:02d}"


def form_shift(file, edition):
    """The shift of the cup-forms row of an edition (new_cup_forms.tsv): edition E plays the rules row E - shift."""
    shift = 0
    for f, first, sh, _, _ in make_format_table.make_new_cup_forms.rows():
        if f == file and first <= edition:
            shift = sh
    return shift


def last_unfinished(dates, line, file, edition):
    """F378: 1 when line is the run's last report, its key has no form, and the form of the edition (a cup of the cup
    forms) has its last match day after that report: the run ends before the draw that notes the key."""
    last = max(dates, key=lambda k: (k[0], k[1] == "end"), default=None)
    if not last or (line["season"], line["phase"]) != last or "form:" in line["key"]:
        return False
    end = cup_form_last_day(file, edition)
    return bool(end and dates.get(last) and end > dates[last])


def noted_line(slot, file, row_season):
    """F379: the formatnote line of the last report that holds the notes of a row's season for this object, or None.
    A cup or other competition notes its key under the season of the rules row that its edition plays (season_shape.h),
    and the key is complete only once the edition has drawn the steps that note it; the last report that holds that
    season's notes has the most of it (a later edition drops or replaces only its own)."""
    found = None
    for n in NOTE_LINES:
        if n["slot"] == slot and n["file"] == file and n["noted"] == row_season:
            found = n
    return found


def earlier_edition(keys, note, slot, edition):
    """True when the object held an edition before `edition` at the report of a formatnote line. The set-up of an
    edition drops the form notes of both its seasons (season_cup_forms_game.c), and for a cup with shift 1 one of
    them is the season of the edition before."""
    line = keys.get((note["season"], note["phase"], slot))
    return line is not None and 1900 <= line["year"] < edition


def cup_form_line(keys, dates, season, slot, file, line):
    """The format line of an edition of a cup of the cup forms (season_cup_forms_game.c), F378. Its key is complete only
    after the draw of its last step: note_form notes it then, under the seasons E - shift and E of its form row, and the
    set-up of the edition drops the form notes of both. A last step after 1 June (the 2026 Copa Verde, Copa do Nordeste
    and Copa Sul-Sudeste, finals in June) is drawn after the end line of season E - 1. So the line is the latest of the
    start and end lines of the season and the start line of the next one that holds edition E in a season of E - shift
    or E. None when that is the run's last line and the form's last match day comes after it (the run ends first)."""
    edition = line["year"]
    shift = 0
    for f, first, sh, _, _ in make_format_table.make_new_cup_forms.rows():
        if f == file and first <= edition:
            shift = sh
    best = line
    for at in ((season, "start"), (season, "end"), (season + 1, "start")):
        x = keys.get((at[0], at[1], slot))
        if x and x["file"] == file and x["year"] == edition and at[0] in (edition - shift, edition):
            best = x
    last = max(dates, key=lambda k: (k[0], k[1] == "end"), default=None)
    if last and (best["season"], best["phase"]) == last and "form:" not in best["key"]:
        end = cup_form_last_day(file, edition)
        if end and dates.get(last) and end > dates[last]:
            return None
    return best


# F380: the reserve sides of the Segunda Liga in the real season of a Taça da Liga row, which cannot enter the cup
# (Liga Portugal 2: Benfica B and Porto B in 2019/20, 2021/22 and 2023/24; en.wikipedia.org 2019-20 LigaPro,
# 2021-22 Liga Portugal 2, 2023-24 Liga Portugal 2; 2007/08: the 16 first-round clubs of en.wikipedia.org 2007-08 Taca da
# Liga were all first teams, and the base data keeps Porto B in the division). A game that keeps more of them in the division has a shorter step.
REAL_RESERVES = {("new_por_lge_cup", "por_second", 2007): 0,      # F482: the 16 first-round clubs of 2007/08 were all first teams
                 ("new_por_lge_cup", "por_second", 2019): 2, ("new_por_lge_cup", "por_second", 2021): 2,
                 ("new_por_lge_cup", "por_second", 2023): 2}
RESERVES_WHY = "a step short by exactly the reserve sides of the Segunda Liga above the real count (F380)"


REGION_KEPT = {"bra_reg_central": 15}      # the clubs of the original region object (F475)
STATE_SHORT_WHY = "the database holds fewer clubs of the state than the row: the form of 0.7.3 (F415)"


def state_short(rid, file, season, game, comps):
    """F415: 1 for a Brazilian state championship row of a real form (make_bra_formats.keys) that the game played in the
    form of 0.7.3 because the data holds fewer clubs of the state than the row (season_bra_champ.c form_rules): the
    game's key has no form and the edition holds fewer clubs than the row."""
    row = make_format_table.BRA_KEYS.get(rid)
    if not row or "form:" in game:
        return False
    # F475 to F478: a new object (the Acriano of 2001/02) has no start line in its first season: its end line counts too.
    held = [c["clubs"] for c in comps if c["season"] == season and c["file"] == file]
    if not held:
        return False
    # F475 to F477: the Mato-Grossense is the original's region object (BraRegCentral, 15 clubs of several states) while the
    # database holds fewer than 4 clubs of Mato Grosso (season_bra_states.c: "too few clubs of MT for its format"). The
    # object then keeps the region's clubs, so its count is the region's, not the state's. A state with 4 or more clubs
    # has its own count (season_bra_states.c plan), so only the count of the region itself shows the kept region.
    return max(held) < row[2] or (file in REGION_KEPT and all(h == REGION_KEPT[file] for h in held) and row[2] < REGION_KEPT[file])


def reserves_short(file, season, want, game, comps, clubs):
    """F380: 1 when the game's key of a Taça da Liga row differs from the table's only by a short first step ("n/K12",
    the step that takes its clubs from the source division; F390), and the clubs missing from it are exactly the reserve sides (names ending " B", which the cup leaves out) of the
    source division at the season's start above the real count (REAL_RESERVES). Read from the report's club lines."""
    keyed = [k for k in REAL_RESERVES if k[0] == file and k[2] == season]
    if not keyed or not clubs:
        return False
    division = keyed[0][1]
    gp = dict(p.partition(":")[::2] for p in game.split()[1:])
    steps = gp.get("form", "").split(",")
    n, _, key = steps[0].partition("/")
    m = re.match(r"^[KGC](\d+)", key)
    if not m or not n.isdigit() or any("/" in step for step in steps[1:]):
        return False
    short = int(m.group(1)) - int(n)
    if short <= 0:
        return False
    plain = " ".join(w if not w.startswith("form:") else "form:" + ",".join(x.split("/", 1)[-1] for x in steps)
                     for w in game.split())
    if not make_format_table.same(want, plain):
        return False
    rec = next((c["record"] for c in comps if c["season"] == season and c["phase"] == "start" and c["file"] == division),
               None)
    names = [c["name"] for c in clubs if c["season"] == season and c["phase"] == "start" and c["division"] == rec]
    reserves = sum(1 for x in names if x.endswith(" B"))
    return short == reserves - REAL_RESERVES[keyed[0]]


# F441: a cup played before the season in which its league is cut. The Finnish League Cup of 2011 (row nor-fin-100) had
# 14 clubs, the Veikkausliiga of 2010. Two of them lost their licences after the cup, so the league of 2011 has 12
# clubs (row nor-fin-97). The game sets the cup up after the season change and takes the clubs that are in the league
# then. (cup file, source league file, season): the real size of the first step.
LICENCE_CUT = {("new_fin_lge_cup", "fin_prm", 2010): 14}
LICENCE_CUT_WHY = "a first step short by exactly the clubs that the league lost to its cut before its season (F441)"


def licence_cut_short(file, season, want, game, comps):
    """F441: 1 when the game's key of a cup of LICENCE_CUT differs from the table's only by a short first step ("n/G..."),
    and the clubs missing are exactly the real size of the step less the clubs of the source league at the start of
    the next season, from the report's comp lines. Another step, another count or another piece fails as in any row."""
    keyed = [k for k in LICENCE_CUT if k[0] == file and k[2] == season]
    if not keyed:
        return False
    gp = dict(p.partition(":")[::2] for p in game.split()[1:])
    steps = gp.get("form", "").split(",")
    n, _, key = steps[0].partition("/")
    if not key or not n.isdigit() or any("/" in step for step in steps[1:]):
        return False
    plain = " ".join(w if not w.startswith("form:") else "form:" + ",".join(x.split("/", 1)[-1] for x in steps)
                     for w in game.split())
    if not make_format_table.same(want, plain):
        return False
    league = next((c["clubs"] for c in comps if c["season"] == season + 1 and c["phase"] == "start"
                   and c["file"] == keyed[0][1]), None)
    return league is not None and LICENCE_CUT[keyed[0]] - int(n) > 0 and int(n) == league


# Leagues whose relegation play-off is against the division below, which the game holds only as an extra division that
# the player switches on (RECOMP_TEST_EXTRA): Division 1 under Superettan (P39) and the third tier under the Portuguese
# Segunda Liga (P22, P23). A run with no such division (the all-nations fan-out) has no club to play it (F440).
PLAYOUT_VS_EXTRA = {"swe_first", "por_second"}


def no_division_below(c, want, game):
    """1 when the game's key differs from the row only by a relegation play-off of one club (playout:1) and the run
    holds no division below this league (the comp line's below is -1). One club of the division can only play a club
    of the division below, so with no such division in the game the play-off is one against a division outside the
    game, which the game does not play (L5). Example: the 2. Bundesliga's 16th against the 3. Liga's 3rd (P04), when
    the run has no German regional divisions (the 3. Liga comes only with them, season_divisions.c
    season_divisions_rules). The leagues of PLAYOUT_VS_EXTRA excuse a play-off of any count, since their play-off is
    against the extra division below (F440). Every other piece is compared as in any row."""
    if c.get("kind") != "league" or c.get("below") != -1:
        return False
    if "playout:1" not in want.split() and not (c.get("file") in PLAYOUT_VS_EXTRA and
                                                any(w.split(":")[0] == "playout" for w in want.split())):
        return False
    if any(w.split(":")[0] == "playout" for w in game.split()):
        return False
    return make_format_table.same(make_format_table.without(want, "playout"), game)


def form_failed(key):
    """True when a shape key says that the game could not make the edition's draw ("form:failed",
    season_club_chain_game.c failed)."""
    return any(w.startswith("form:") and "failed" in w[len("form:"):].split(",") for w in key.split())


EDITION_NOT_HELD = []   # F442: rows of late ties whose edition the object of the run never held


def edition_not_held(t, r, comps, file, slot, season):
    """F442: 1 when the row is one of late ties (shape "form:late:...", the play-out of a Nations League in March after
    the finals) whose real edition is earlier than every edition that the object of its slot holds in the run up to
    that season. A game that starts in 2022 makes the Nations League at its first edition after the start (2024,
    season_nl.c first_edition), so the play-out of 2022-23 (row int-continental-245) is not in it. Not a game fault."""
    m = re.match(r"^(\d{4})", str(r.get("real_season", "")))
    if t["kind"] != "comp" or "form:late:" not in t["shape"] or not m:
        return False
    years = [c["year"] for c in comps if c["file"] == file and c["slot"] == slot and c["season"] <= season]
    return bool(years) and min(years) > int(m.group(1))


def format_check(seasons, comps, rows=None, nations=None, edits=None, release=False, items=None, clubs=None):
    """The format-row check of a report: (failure texts, result lines). Each object of the report gets its row as
    differences() picks it (the row of its file and season, the k-th object the k-th row), and the format line of the
    phase whose edition plays that row (a calendar row: the line whose year is the real season). The game's key and
    the row's shape (tools/seasons/make_format_table.py) must be the same (make_format_table.same). A file with two
    or more objects that hold the season's edition plays "groups" (one object per group): their "table" counts as
    groups. A row that differs fails, unless its status is open (listed) or accepted under L5
    (make_format_table.accepts: only the missing division's play-off may differ). A failed form (form_failed) fails
    whatever the row's status: an open row excuses a form that differs, never a draw that failed (F388). nations: the rows of
    these nations only (the nation filter of a slice). edits: {row id: shape} for the test of a wrong row. release:
    an open row of the run fails too (L6: the release fails while any row is open). items: the items in place of the
    items file (the self-test)."""
    rows = make_rules.read_rows() if rows is None else rows
    every = make_format_table.format_rows(rows, items)
    table = {t["row"]: t for t in every if t["kind"] != "new"}   # an item with no row (kind new) is only listed
    for rid, shape in (edits or {}).items():
        table[rid] = dict(table[rid], shape=shape, status="check")
    held_seasons = {s["season"] for s in seasons}
    start = min(held_seasons, default=0)
    keys = {(f["season"], f["phase"], f["slot"]): f for f in FORMAT_LINES if "lost" not in f}
    dates = {(s["season"], s["phase"]): s.get("date", "") for s in seasons}
    LATE_NOT_COMPARED.clear()
    EDITION_NOT_HELD.clear()
    by_season_file = collections.defaultdict(list)
    for r in rows:
        for f in row_files(r):
            by_season_file[(r["season"], f)].append(r)
    objects = collections.OrderedDict()
    for c in comps:
        objects.setdefault((c["season"], c["slot"]), {})[c["phase"]] = c
    live = collections.Counter()
    for (season, _), phases in objects.items():
        both = [x for x in (phases.get("start"), phases.get("end")) if x]
        if any(season - 1 <= x["year"] <= season + 1 for x in both):
            live[(season, both[0]["file"])] += 1
    seen = {}                                          # row id: (status, game key, table shape)
    BELOW_ACCEPTED.clear()
    nth = collections.Counter()
    for (season, slot), phases in objects.items():
        c = phases.get("start") or phases["end"]
        both = [x for x in (phases.get("start"), phases.get("end")) if x]
        file = c["file"]
        found = by_season_file.get((season, file), [])
        if not found and file.startswith("new_"):
            found = [r for r in by_season_file.get((season, "new"), []) if new_matches(c["name"], r)]
        k = nth[(season, file)]
        nth[(season, file)] += 1
        if not found:
            continue
        own = [x for x in found if file in row_files(x)]
        if k >= len(own) and own and not any(season - 1 <= x["year"] <= season + 1 for x in both):
            continue
        r = pick_row(found, file, k)
        t = table.get(r["id"])
        if not t or t["shape"] in FORMAT_SKIP or not nation_in(r["nation"], nations):
            continue
        if not any(season - 1 <= x["year"] <= season + 1 for x in both):
            continue                                   # waits for a later edition: the rules report's idle
        real = str(r.get("real_season", ""))
        pick = next((x for x in both if real.isdigit() and x["year"] == int(real)), None)
        if file in CALENDAR_START_FILES and pick is None:
            # F378: only a winter row (real "2016–17") plays edition Y. A calendar-year row Y (real Y + 1) is edition
            # Y + 1 (season_arg_cal_row, season_arg_cal.c: SEASON_ARG_YEAR plays row E - 1), which the real pick finds.
            pick = next((x for x in both if x["year"] == r["season"]), pick)
        if pick is None and real.isdigit() and t["kind"] == "league" and file not in CALENDAR_START_FILES:
            continue                                   # the edition of a calendar league row is not in the report (yet)
        if pick is None and "end" not in phases:
            continue                                   # the season has no end line in the report (yet)
        pick = pick or phases["end"]
        if edition_not_held(t, r, comps, file, slot, season):
            EDITION_NOT_HELD.append(r["id"])
            continue                                   # F442: the object never held the edition of this late row
        line = keys.get((season, pick["phase"], slot))
        forms = file in make_format_table.make_new_cup_forms.KEYS
        # F484: a cup of the cup table notes its key under the year of its edition (season_shape_cup, +0x40), and a
        # calendar-year row Y is the real edition Y + 1: the note of the row is the one of its edition.
        noted = int(real) if real.isdigit() and not forms and t["shape"].startswith("cup") else r["season"]
        note = noted_line(slot, file, noted) if t["kind"] != "league" else None
        edition = r["season"] + form_shift(file, r["season"] + 1) if forms else None
        if note is not None and forms and earlier_edition(keys, note, slot, edition):
            # F379 review: the note was written before the row's edition was set up, so it holds the form of the
            # edition before. A later line of the row's edition (set up, never noted) is compared in its place.
            set_up = [x for x in keys.values() if x["slot"] == slot and x["file"] == file and x["year"] == edition]
            if not set_up:
                LATE_NOT_COMPARED.append(r["id"])
                continue
            note = max(set_up, key=lambda x: (x["season"], x["phase"] == "end"))
        if note is not None:
            line = note                                # F379: the key of the row's season at its last report
            if forms and last_unfinished(dates, note, file, edition):
                LATE_NOT_COMPARED.append(r["id"])
                continue                               # the run ends before the edition's last step (F378)
        elif forms and line is not None:
            line = cup_form_line(keys, dates, season, slot, file, line)
            if line is None:
                LATE_NOT_COMPARED.append(r["id"])
                continue                               # the run ends before the edition's last step (F378)
        game = line["key"] if line else "(no format line)"
        words = game.split()
        # F379: a division whose groups each have their own row (Super League 2 North and South, 2021/22 and
        # 2022/23: rows gre-pol-cro-75 and 129) plays one table per object; only a row for more objects is groups.
        if words and words[0] == "table" and live[(season, file)] >= 2 and len(own) < live[(season, file)]:
            game = " ".join(["groups"] + words[1:])
        want = t["shape"].split()
        want = " ".join(w for w in want if w.split(":")[0] not in OPTIONAL_PIECES or w.split(":")[0] in game)
        ok = line is not None and (make_format_table.same(want, game) or make_format_table.make_new_cup_forms.short_ok(
            r["nation"], r["comp"], season, game, start))
        if form_failed(game):
            status = "FAIL"                            # F388
        elif t["status"] == "open":
            status = "open"
        elif ok:
            status = "ok"
        elif t["status"].startswith("accepted") and make_format_table.accepts(t["status"], want, game, start):
            status = "accepted"
        elif line is not None and no_division_below(pick, want, game):
            status, BELOW_ACCEPTED[r["id"]] = "accepted", True
        elif line is not None and reserves_short(file, season, want, game, comps, clubs):
            status, BELOW_ACCEPTED[r["id"]] = "accepted", RESERVES_WHY
        elif line is not None and licence_cut_short(file, season, want, game, comps):
            status, BELOW_ACCEPTED[r["id"]] = "accepted", LICENCE_CUT_WHY
        elif line is not None and state_short(r["id"], file, season, game, comps):
            status, BELOW_ACCEPTED[r["id"]] = "accepted", STATE_SHORT_WHY
        else:
            status = "FAIL"
        before = seen.get(r["id"])
        if not before or (before[0] in ("ok", "open") and not ok) or (status == "FAIL" and form_failed(game)):
            seen[r["id"]] = (status, game, t["shape"], ok, season, file)
    failed, lines = [], []
    failed += stuck_leagues(table, by_season_file, held_seasons, nations)
    for rid, (status, game, shape, ok, season, file) in sorted(seen.items(), key=lambda x: (x[1][4], x[1][5], x[0])):
        if status == "FAIL":
            failed.append(f"{season}/{(season + 1) % 100:02d} {file} row {rid}: the game built {game!r}, "
                          f"the table gives {shape!r}")
        elif status == "accepted":
            why = BELOW_ACCEPTED.get(rid)
            why = why if isinstance(why, str) else "no division below in the game, L5" if why else table[rid]['status']
            lines.append(f"  ACCEPTED {season}/{(season + 1) % 100:02d} {file} row {rid} ({why}): "
                         f"game {game!r}, table {shape!r}")
    # The open rows of the run's seasons and nations, by item.
    open_rows = [t for t in list(table.values()) + [x for x in every if x["kind"] == "new"]
                 if t["status"] == "open" and t["season"] in held_seasons
                 and nation_in(t["nation"], nations)]
    by_item = collections.defaultdict(list)
    for t in open_rows:
        by_item[(t["item"], t["slice"])].append(t)
    for (item, slices), ts in sorted(by_item.items()):
        compared = [seen[t["row"]] for t in ts if t["row"] in seen]
        differ = sum(1 for x in compared if not x[3])
        lines.append(f"  OPEN {item:11} slice {slices:6} {len(ts):4} rows, {len(compared):4} compared, "
                     f"{differ:4} differ")
    if release and open_rows:
        failed.append(f"{len(open_rows)} open rows in {len(by_item)} items (L6: the release has no open row)")
    # A row of the run's seasons and nations with no object that holds its edition is not compared: whether the game
    # holds a competition is the rules report's check (no_row, not_held, idle, not_in_game). Nor is a row whose
    # season or edition has no end line in the report yet (a run that has not ended).
    absent = [t for t in table.values() if t["status"] == "check" and t["season"] in held_seasons
              and t["shape"] not in FORMAT_SKIP and nation_in(t["nation"], nations) and t["row"] not in seen]
    lines.append(f"  not compared: {len(absent)} rows with no competition of their edition in the game, or no end "
                 f"line yet (the rules report checks the competitions)")
    if EDITION_NOT_HELD:
        lines.append(f"  not compared: {', '.join(sorted(set(EDITION_NOT_HELD)))}: late ties of an edition that the "
                     f"object of the run never held (a start after it, F442)")
    if LATE_NOT_COMPARED:
        lines.append(f"  not compared: {', '.join(sorted(set(LATE_NOT_COMPARED)))}: the run ends before the last step "
                     f"of the edition (its form is noted at that draw)")
    counts = collections.Counter(x[0] for x in seen.values())
    lines.insert(0, f"format rows compared: {len(seen)} (ok {counts['ok']}, open {counts['open']}, accepted "
                    f"{counts['accepted']}, failed {counts['FAIL']}); open rows of the run: {len(open_rows)} in "
                    f"{len(by_item)} items")
    return failed, lines


def format_main(report, last=None, nations=None, edits=None, release=False):
    """The format-row check of one report: the report holds every season to last, every class is known, and
    format_check passes. Prints the result lines; returns the failure texts."""
    clubs = []
    seasons, comps = read_report(report, clubs)
    failed = []
    if not seasons:
        return ["the report holds no season"]
    got = [(s["season"], s["phase"]) for s in seasons]
    if last is not None:
        want = [(y, p) for y in range(seasons[0]["season"], last + 1) for p in ("start", "end")]
        if got != want:
            failed.append(f"the report holds {got[:2]}...{got[-2:]} ({len(got)} parts), not the start and end of "
                          f"{seasons[0]['season']} to {last}")
    unknown = sorted({c["vtable"] for c in comps if c["file"] == "?"})
    if unknown:
        failed.append(f"competitions with an unknown class: {', '.join(unknown)}")
    if not FORMAT_LINES:
        failed.append("the report holds no format line (a build before 0.7.4 slice 1)")
    lost = [f["lost"] for f in FORMAT_LINES if "lost" in f]
    if lost:
        failed.append(f"the game lost shape notes or cut keys short (season_shape.h): {lost[-1]}")
    fails, lines = format_check(seasons, comps, nations=nations, edits=edits, release=release, clubs=clubs)
    for line in lines:
        print(line)
    return failed + fails


def format_self_test():
    """The check on a report made here (ctest season_format_check): a row played as the table gives it passes, the
    same row edited to a wrong shape fails, an open row that differs is listed and does not fail, and with release
    (L6) it fails."""
    rows = make_rules.read_rows()

    def fc(*args, **kw):
        """format_check without the lines of a file with no end line: the small reports of this test hold one
        league, and the rows of the other files of its nation are not what these cases test."""
        failed, lines = format_check(*args, **kw)
        return [x for x in failed if "(no end line of the file" not in x], lines

    def row(file, season):
        return next(r for r in rows if r["comp_file"] == file and r["season"] == season)

    def report(file, season, key):
        FORMAT_LINES.clear()
        FORMAT_LINES.append({"season": season, "phase": "end", "slot": "t1", "file": file, "year": season,
                             "key": key})
        comps = [{"season": season, "phase": p, "slot": "t1", "file": file, "year": season, "name": "x"}
                 for p in ("start", "end")]
        return [{"season": season, "phase": p} for p in ("start", "end")], comps

    bad = []
    prm = row("eng_prm", 2010)
    s, c = report("eng_prm", 2010, "table")
    if fc(s, c, rows)[0]:
        bad.append("eng_prm 2010 played as one table fails")
    if not fc(s, c, rows, edits={prm["id"]: "table ladder:4"})[0]:
        bad.append("eng_prm 2010 edited to 'table ladder:4' passes")
    # The open row: P01 as it stood before slice 2 brought it (the items with P01 open).
    opened = [dict(it, status="open") if it["item"] == "P01" else it for it in make_format_table.read_items()]
    s, c = report("eng_first", 2026, "table ladder:4")
    failed, lines = fc(s, c, rows, items=opened)
    if failed or not any("OPEN P01" in x for x in lines):
        bad.append(f"the open row P01 (eng_first 2026) fails or is not listed: {failed} {lines}")
    if not fc(s, c, rows, release=True, items=opened)[0]:
        bad.append("with --release the open row P01 does not fail (L6)")
    # F388: an open row excuses a form that differs, never a failed one.
    for key in ("table form:failed", "table form:K2l1P,failed"):
        s, c = report("eng_first", 2026, key)
        failed = fc(s, c, rows, items=opened)[0]
        if not any("eng_first row" in x and "failed" in x for x in failed):
            bad.append(f"the open row P01 played as {key!r} does not fail: {failed}")
    s, c = report("eng_first", 2026, "table ladder:4")
    # P01 done (0.7.4 slice 2): the play-off of four fails, the ladder of six passes.
    if not fc(s, c, rows)[0]:
        bad.append("eng_first 2026 played as 'table ladder:4' passes with P01 done")
    s, c = report("eng_first", 2026, "table ladder:6")
    if fc(s, c, rows)[0]:
        bad.append("eng_first 2026 played as 'table ladder:6' fails with P01 done")
    # 0.7.4 slice 1b: a league stuck in one edition (the K League held 2005 for a whole start) fails; a league
    # that moves on passes; a season where the table does not hold the league gives no line.
    def run_of(file, first, editions):
        FORMAT_LINES.clear()
        comps, seasons = [], []
        for i, year in enumerate(editions):
            for p in ("start", "end"):
                seasons.append({"season": first + i, "phase": p})
                comps.append({"season": first + i, "phase": p, "slot": "t1", "file": file, "year": year, "name": "x"})
            FORMAT_LINES.append({"season": first + i, "phase": "end", "slot": "t1", "file": file, "year": year,
                                 "key": "table"})
        return seasons, comps

    s, c = run_of("eng_prm", 2010, [2010, 2011, 2012, 2013])
    if fc(s, c, rows)[0]:
        bad.append("eng_prm 2010 to 2013 moving on fails")
    for file, first, editions in (("arg_prm", 2015, [2016, 2016]), ("rus_prm", 2010, [2011, 2011]),
                                  ("fin_prm", 2018, [2019, 2019])):         # F443: editions that span two seasons
        s, c = run_of(file, first, editions)
        if any("repeats edition" in x for x in fc(s, c, rows)[0]):
            bad.append(f"{file} {first}: the known repeated edition {editions[0]} fails: {fc(s, c, rows)[0]}")
    s, c = run_of("arg_prm", 2016, [2017, 2017])
    if not any("arg_prm: the format line of season 2017 repeats edition 2017" in x for x in fc(s, c, rows)[0]):
        bad.append("arg_prm 2017 repeated is not a failure")
    s, c = run_of("eng_prm", 2010, [2010, 2010, 2010, 2010])
    got = fc(s, c, rows)[0]
    if not any("eng_prm: the format line of season 2011 repeats edition 2010" in x for x in got):
        bad.append(f"eng_prm held at edition 2010 for four seasons: no 'repeats' failure: {got}")
    s, c = run_of("eng_prm", 2010, [2010, 2011, 2011, 2011])
    got = fc(s, c, rows)[0]
    if not any("eng_prm: the format line of season 2012 repeats" in x for x in got):
        bad.append(f"eng_prm stuck from 2011 on: no 'repeats' failure: {got}")
    s, c = run_of("eng_prm", 2010, [2008, 2008, 2008, 2008])
    got = fc(s, c, rows)[0]
    if not any("eng_prm: no format line for season 2012" in x for x in got):
        bad.append(f"eng_prm at edition 2008 in 2012: no 'no format line' failure: {got}")
    s, c = run_of("eng_prm", 2010, [2010, 2011, 2013, 2014])         # a gap in the lines: season 2012 has none
    FORMAT_LINES[:] = [f for f in FORMAT_LINES if f["season"] != 2012]
    FORMAT_LINES.append({"season": 2012, "phase": "end", "slot": "t5", "file": "eng_second", "year": 2012,
                         "key": "table"})                          # the season has end lines of other files
    got = format_check(s, c, rows)[0]
    if not any("eng_prm: no format line for season 2012" in x for x in got):
        bad.append(f"eng_prm with no line in 2012: no 'no format line' failure: {got}")
    # A file with no end line at all (eng_first, in a run that holds England), a slot that held an edition and shows
    # 0 or 2998 later, and the rows that must not fail: not held, not played, a dormant slot, a division
    # that the rules report lists as not_in_game (fra_cfa).
    def second_slot(file, editions):
        for i, year in enumerate(editions):
            FORMAT_LINES.append({"season": 2010 + i, "phase": "end", "slot": "t2", "file": file, "year": year,
                                 "key": "table"})

    s, c = run_of("eng_prm", 2010, [2010, 2011, 2012, 2013])
    first = [r for r in rows if r["comp_file"] == "eng_first" and 2010 <= r["season"] <= 2013]
    got = format_check(s, c, rows)[0]
    if not all(any(x.startswith(f"eng_first: no format line for season {r['season']} (no end line") for x in got)
               for r in first):
        bad.append(f"eng_first with no end line at all does not fail in each season: {got}")
    s, c = run_of("eng_prm", 2010, [2010, 2011, 2012, 2013])
    FORMAT_LINES.append({"season": 2010, "phase": "end", "slot": "t3", "file": "fra_first", "year": 2010,
                         "key": "table"})
    got = format_check(s, c, rows)[0]
    if any(x.startswith("fra_cfa:") for x in got):
        bad.append("fra_cfa (not_in_game in the rules report) with no end line fails")
    if not any(x.startswith("fra_second:") for x in got):
        bad.append(f"fra_second (not exempt, no end line, France in the run) does not fail: {got}")
    s, c = run_of("eng_prm", 2010, [2010, 2011, 0, 2998])
    got = fc(s, c, rows)[0]
    if not any("eng_prm: no format line for season 2012 (slot t1 held edition 2010" in x for x in got):
        bad.append(f"eng_prm that held 2010 and then shows 0: no stuck failure: {got}")
    s, c = run_of("eng_prm", 2010, [2010, 2011, 2012, 2013])
    second_slot("eng_prm", [0, 0, 0, 0])                              # a slot dormant from the start
    if any(x.startswith("eng_prm:") for x in fc(s, c, rows)[0]):
        bad.append("a dormant slot (always 0) of eng_prm fails")
    s, c = run_of("eng_prm", 2010, [2010, 2011, 2012, 2013])
    second_slot("eng_prm", [2010, 2998, 2998, 2998])                  # the object moved to another slot: t1 holds it
    if any(x.startswith("eng_prm:") for x in fc(s, c, rows)[0]):
        bad.append("a slot that goes to 2998 while another slot of eng_prm holds the edition fails")
    stuck = [2010, 2010, 2010, 2010]
    s, c = run_of("eng_prm", 2010, stuck)
    notplayed = [dict(r, notes=NOT_PLAYED) if r["comp_file"] == "eng_prm" else r for r in rows]
    if fc(s, c, notplayed)[0] and any(x.startswith("eng_prm:") for x in fc(s, c, notplayed)[0]):
        bad.append("a stuck eng_prm whose rows are not_played fails")
    accepted = [dict(it, status="accepted: outside the game: x") if it["item"] == "P01" else it
                for it in make_format_table.read_items()]
    s, c = run_of("eng_first", 2026, [2026, 2026])
    if not any(x.startswith("eng_first:") for x in fc(s, c, rows)[0]):
        bad.append("a stuck eng_first (P01 done) does not fail")
    if not any(x.startswith("eng_first:") for x in fc(s, c, rows, items=accepted)[0]):
        bad.append("a stuck eng_first whose rows are accepted does not fail")
    held = next(r for r in rows if r["comp_file"] == "aus_nsl" and r["season"] == 2004)   # a row that says not_held
    s, c = run_of("aus_nsl", 2003, [2001, 2001, 2001, 2001])
    if any(x.startswith("aus_nsl:") and ("for season 2004" in x or "line of season 2004" in x)
           for x in fc(s, c, rows)[0]):
        bad.append(f"aus_nsl 2004 ({held['id']}, not held) gives a stuck line")
    # The 2. Bundesliga's play-off against the 3. Liga (P04) in a run without the German regional divisions (no
    # division below): accepted only for playout:1, only with no playout in the game and below -1 (2017 to 2020 sweep).
    lg = {"kind": "league", "below": -1}
    sw = dict(lg, file="swe_first")
    for c_, want, game, ok in ((sw, "table ladder:1 playout:2", "table ladder:1", True),
                               (dict(sw, below=40), "table ladder:1 playout:2", "table ladder:1", False),
                               (dict(sw, file="swe_prm"), "table ladder:1 playout:2", "table ladder:1", False),
                               (dict(sw, file="por_second"), "table ladder playout", "table ladder:1", True),
                               (sw, "table ladder:1 playout:2", "table ladder:2", False),
                               (sw, "table ladder:1", "table ladder:1", False)):
        if bool(no_division_below(c_, want, game)) != ok:
            bad.append(f"no_division_below({c_}, {want!r}, {game!r}) is not {ok}")
    for c_, want, game, ok in ((lg, "table ladder:1 playout:1", "table ladder:1", True),
                               (dict(lg, below=31), "table ladder:1 playout:1", "table ladder:1", False),
                               (lg, "table ladder:1 playout:2", "table ladder:1", False),
                               (lg, "table ladder:1 playout:1", "table ladder:2", False),
                               (lg, "table ladder:1 playout:1", "table ladder:1 playout:2", False),
                               (dict(lg, kind="cup"), "table ladder:1 playout:1", "table ladder:1", False)):
        if bool(no_division_below(c_, want, game)) != ok:
            bad.append(f"no_division_below({c_}, {want!r}, {game!r}) is not {ok}")
    for want, game, ok in (("table ladder:4", "table ladder:4", True), ("table ladder", "table ladder:6", True),
                           ("table ladder:4", "table ladder:6", False), ("gap ladder", "split:6+6 ladder:2", True),
                           ("table", "table title:8", False), ("split:6+6", "table", False)):
        if make_format_table.same(want, game) != ok:
            bad.append(f"same({want!r}, {game!r}) is not {ok}")
    for want, game, ok in (("table form:a|b title", "table form:b|a title:8", True),
                           ("table form:a|b title", "table form:b title:8", False),
                           ("table form:a title", "table form:b title:8", False),
                           ("table form:a title", "table title:8", False)):
        if make_format_table.same(want, game) != ok:
            bad.append(f"same({want!r}, {game!r}) is not {ok}")
    x20 = "accepted: outside the game: clubs (2001 start: 11 clubs, 2005 start: 13 clubs)"
    p54 = "accepted: outside the game: K League 2"
    p48 = "accepted: outside the game: 3. HNL and 2. NL"
    for st, want, game, start, ok in (
            (x20, "split:8+8", "split:7+6", 2005, True), (x20, "split:8+8", "split:7+6", 2010, False),
            (x20, "split:8+8", "split:5+5", 2001, False), (x20, "split:8+8", "split:6+5", 2001, True),
            (x20, "split:8+8", "table", 2005, False), (x20, "split:8+8", "split:6+7", 2005, False),
            (x20, "split:8+8 title", "split:7+6", 2005, False), (p54, "split:6+6 playout", "table", 2016, False),
            (p54, "split:6+6 playout", "split:6+6", 2016, True),
            (p54 + "; " + x20, "split:7+7 playout", "split:7+6", 2005, True),
            (p54 + "; " + x20, "split:7+7 playout", "split:7+6 title:6", 2005, False),
            (p54 + "; " + x20, "split:7+7 playout", "table", 2005, False),
            (p54 + "; " + x20, "split:7+7 playout:1", "split:7+6 playout:2", 2005, False),
            (x20, "split:7+7 playout:1", "split:7+6", 2005, False),
            # Audit H of 0.7.4: an accepted row hides no other piece (the old key of ire_first 2010 in the first run).
            (p54, "table form:2v3.1a,1vW1.2a ladder:2 playout:1", "table ladder:2", 2010, False),
            (p54, "table form:2v3.1a,1vW1.2a ladder:2 playout:1", "table form:2v3.1a,1vW1.2a ladder:2", 2010, True),
            (p54, "table form:2v3.1a,1vW1.2a ladder:2 playout:1", "table form:2v3.2a,1vW1.2a ladder:2", 2010, False),
            (p54, "split:6+6 ladder:1 playout:1", "split:6+6 ladder:2", 2021, False),
            (p54, "split:6+6 ladder:1 playout:1", "split:6+6", 2021, False),
            (p54, "split:6+6 ladder:1 playout:1", "split:6+6 ladder:1 playout:2", 2021, False),
            (p54, "split:6+6 ladder:1 playout:1", "table ladder:1", 2021, False),
            (p54, "table form:17v4.2b,18v3.2b ladder:2", "table ladder:2", 2010, False),
            (p54, "table form:17v4.2b,18v3.2b ladder:2", "table form:17v3.2b,18v4.2b ladder:2", 2010, False),
            (p54, "split:6+4+6 europe form:1of:1v2.1a|2v5.1a playout:1", "split:6+4+6 europe:4 form:2v5.1a", 2025, True),
            (p54, "split:6+4+6 europe form:1of:1v2.1a|2v5.1a playout:1", "split:6+4+6 europe:4 form:1v2.2a", 2025, False),
            (p54, "cup rounds:7", "cup rounds:6", 2010, False), (p54, "cup rounds:7", "cup", 2010, False),
            (p54, "gap ladder:3 playout:1", "split:5+5 ladder:3", 2016, True),
            (p54, "table", "table playout:1", 2016, False),
            # Audit I of 0.7.4: a row of P48 does not hide the ties of P47 (cro_a2a 2001/02 and 2002/03).
            (p48, "table form:N1vA11.2f,S1vA12.2f ladder:1 playout:1", "table form:N1vA11.2f,S1vA12.2f ladder:1", 2001, True),
            (p48, "table form:N1vA11.2f,S1vA12.2f ladder:1 playout:1", "table form:S1vA11.2f,N1vA12.2f ladder:1", 2001, False),
            (p48, "table form:N1vA11.2f,S1vA12.2f ladder:1 playout:1", "table ladder:1", 2001, False),
            (p48, "split:6+6 form:N1vS1.2a,LvA11.2a ladder playout", "split:6+6 form:N1vS1.2f,LvA11.2a ladder:1", 2002, False),
            (p48, "split:6+6 form:N1vS1.2a,LvA11.2a ladder playout", "split:6+6 form:N1vS1.2a,LvA11.2a", 2002, False),
            (p48, "split:6+6 form:N1vS1.2a,LvA11.2a ladder playout", "split:6+6 form:N1vS1.2a,LvA11.2a ladder:1", 2002, True),
            (p54, "table ladder:3 playout:1", "split:5+5 ladder:3", 2016, False)):
        if make_format_table.accepts(st, want, game, start) != ok:
            bad.append(f"accepts({st!r}, {want!r}, {game!r}, {start}) is not {ok}")
    # Audit K of 0.7.4: a short field of a new cup. 2012: 173 clubs in the database, 49 of them in the round of 100.
    short = ("cup rounds:12 form:49/K100l1P,K26l1P,K46l1P,49/K50l1P,K50l1P,K48l1P,K16l1P,K48l1P,K32l1P,K16l1P,K8l1P,"
             "K4l1P,K2l1P")
    for key, start, ok in ((short, 2012, True), (short, 2016, False),       # another database
                           (short.replace("rounds:12", "rounds:13"), 2012, False),      # a round more than the counts play
                           (short.replace("49/K100l1P", "30/K100l1P"), 2012, False),    # clubs of the database left out
                           (short.replace("49/K100l1P", "K100l1P"), 2012, False),       # more clubs than the database
                           (short.replace("49/K100l1P,K26l1P,K46l1P", "53/K100l1P,22/K26l1P,K46l1P"), 2012, False),
                           (short.replace("K8l1P", "K8l2P"), 2012, False),
                           (short.replace(",K2l1P", ""), 2012, False), (short + " title:8", 2012, False)):
        if make_format_table.make_new_cup_forms.short_ok("Argentina", "cup", 2012, key, start) != ok:
            bad.append(f"short_ok({key!r}, {start}) is not {ok}")
    # F475 to F478: a state row that the database cannot play. The Mato-Grossense keeps the region's 15 clubs; the
    # Acriano has an end line only in its first season; a form in the key, or a club count of the row, is no exception.
    def comp(file, clubs, phase="start"):
        return {"season": 2001, "file": file, "phase": phase, "clubs": clubs}
    for rid, file, game, comps, ok in (
            ("bra-514", "bra_reg_central", "table", [comp("bra_reg_central", 15)], True),
            ("bra-514", "bra_reg_central", "table", [comp("bra_reg_central", 12)], False),
            ("bra-514", "bra_reg_central", "table", [comp("bra_reg_central", 15), comp("bra_reg_central", 13, "end")], False),
            ("bra-514", "bra_reg_central", "table form:g12m60", [comp("bra_reg_central", 15)], False),
            ("bra-946", "new_acriano_state_championship", "table", [comp("new_acriano_state_championship", 5, "end")], True),
            ("bra-946", "new_acriano_state_championship", "table", [comp("new_acriano_state_championship", 6, "end")], False),
            ("bra-946", "new_acriano_state_championship", "table", [], False)):
        if bool(state_short(rid, file, 2001, game, comps)) != ok:
            bad.append(f"state_short({rid}, {game!r}, {[c['clubs'] for c in comps]}) is not {ok}")
    # F484: a calendar-year row Y reads the cup table at its real year Y + 1; a winter row reads it at its season.
    cups = {"x": [(2019, 8, [1], 0), (2022, 7, [1], 0)]}
    for real, want in (("2022", "cup rounds:7"), ("2021–22", "cup rounds:8"), ("2021", "cup rounds:8")):
        got = make_format_table.cup_shape({"comp_file": "x", "season": "2021", "real_season": real}, cups)
        if got != want:
            bad.append(f"cup_shape(season 2021, real {real}) is {got!r}, not {want!r}")
    # F378: the lines of a 2025 start. A calendar-year Argentine row 2025 (real 2026) is edition 2026, the end line;
    # the start line holds edition 2025 (row 2024) with no note of its own.
    def lines_of(file, slot, lines, dates=None):
        FORMAT_LINES.clear()
        seasons, comps = [], []
        for season, phase, year, key in lines:
            if (season, phase) not in [(s["season"], s["phase"]) for s in seasons]:
                seasons.append({"season": season, "phase": phase, "date": (dates or {}).get((season, phase), "")})
            comps.append({"season": season, "phase": phase, "slot": slot, "file": file, "year": year, "name": "x"})
            FORMAT_LINES.append({"season": season, "phase": phase, "slot": slot, "file": file, "year": year,
                                 "key": key})
        return seasons, comps

    stages = "stages form:leveltab.1en tiebreak title:16"
    s, c = lines_of("arg_prm", "t63", [(2025, "start", 2025, "table"), (2025, "end", 2026, stages)])
    if any("arg-usa-25" in x for x in fc(s, c, rows)[0]):
        bad.append(f"arg_prm 2025/26 with stages at the end line (edition 2026) fails: {fc(s, c, rows)[0]}")
    s, c = lines_of("arg_prm", "t63", [(2025, "start", 2025, stages), (2025, "end", 2026, "table")])
    if not any("arg-usa-25" in x for x in fc(s, c, rows)[0]):
        bad.append("arg_prm 2025/26 with a table at the end line (edition 2026) passes")
    # A cup of the cup forms whose last step comes after 1 June (the Copa Verde of 2026, final 4 and 7 June): the
    # start line of the next season holds the edition's key; the end line still has the old edition's rounds.
    dates = {(2025, "start"): "2025-07-12", (2025, "end"): "2026-06-01", (2026, "start"): "2026-08-01",
             (2026, "end"): "2027-06-01"}
    verde = [(2025, "start", 2025, "cup rounds:9"), (2025, "end", 2026, "cup rounds:9"),
             (2026, "start", 2026, "cup form:K2l2Po rounds:1"), (2026, "end", 2027, "cup form:K2l2Po rounds:1")]
    s, c = lines_of("new_bra_verde", "t486", verde, dates)
    if any("bra-268" in x for x in fc(s, c, rows)[0]):
        bad.append(f"Copa Verde 2026 complete at the 2026 start line fails: {fc(s, c, rows)[0]}")
    s, c = lines_of("new_bra_verde", "t486", verde[:2] + [(2026, "start", 2026, "cup rounds:9")] + verde[3:], dates)
    if not any("bra-268" in x for x in fc(s, c, rows)[0]):
        bad.append("Copa Verde 2026 with no form at the 2026 start line passes")
    # The run's last line: the Copa do Nordeste of 2028 (final in June) is not compared, and is listed; an edition
    # whose last step lies before the line is compared.
    s, c = lines_of("new_bra_nordeste", "t272", [(2027, "start", 2027, "cup"), (2027, "end", 2028, "cup rounds:3")],
                    {(2027, "start"): "2027-08-01", (2027, "end"): "2028-06-01"})
    failed, got = fc(s, c, rows)
    if any("bra-243" in x for x in failed) or not any("bra-243" in x and "last step" in x for x in got):
        bad.append(f"Copa do Nordeste 2028 (final after the run) fails or is not listed: {failed} {got}")
    s, c = lines_of("new_fin_lge_cup", "t489", [(2027, "start", 2027, "cup"), (2027, "end", 2028, "cup")],
                    {(2027, "start"): "2027-08-01", (2027, "end"): "2028-06-01"})
    if not any("new_fin_lge_cup" in x for x in fc(s, c, rows)[0]):
        bad.append("Liigacup 2028 (final in March) with no form at the run's last line passes")
    # F379: the Copa Verde of 2019 (row bra-261 of 2018/19) is played from July to November 2019, after both lines of
    # 2018/19, which show the form of 2018. The formatnote line of the end of 2019/20 holds the key of its noted season.
    old = "cup form:K4l2A,K16l2A,K8l2A,K4l2A,K2l2A rounds:5"
    s, c = lines_of("new_bra_verde", "t488", [(2018, "start", 2018, old), (2018, "end", 2018, old)])
    if not any("bra-261" in x for x in fc(s, c, rows)[0]):
        bad.append("Copa Verde 2019 read from the lines of 2018/19 (the form of 2018) passes")
    s, c = lines_of("new_bra_verde", "t488", [(2018, "start", 2018, old), (2018, "end", 2018, old)])
    NOTE_LINES[:] = [{"season": 2019, "phase": "end", "slot": "t488", "file": "new_bra_verde", "noted": 2018,
                      "key": "cup form:K16l2P,K16l2Ps,K8l2P,K4l2P,K2l2P rounds:5"}]
    got = fc(s, c, rows)[0]
    NOTE_LINES.clear()
    if any("bra-261" in x for x in got):
        bad.append(f"Copa Verde 2019 with its formatnote line fails: {got}")
    # F381: Super League 2 of 2021/22 has two objects and a row for each (gre-pol-cro-75 and 129): each is a table.
    greek = "table form:1x2.title.2N,loser.v13.2l ladder:1 title:2"
    s, c = lines_of("gre_second", "t144", [(2021, "start", 2021, greek), (2021, "end", 2021, greek)])
    s2, c2 = lines_of("gre_second", "t464", [(2021, "start", 2021, greek), (2021, "end", 2021, greek)])
    FORMAT_LINES[:] = [dict(f, slot=sl) for sl in ("t144", "t464") for f in
                       ({"season": 2021, "phase": p_, "slot": "", "file": "gre_second", "year": 2021, "key": greek}
                        for p_ in ("start", "end"))]
    got = fc(s, c + c2, rows)[0]
    if any("gre-pol-cro-75" in x or "gre-pol-cro-129" in x for x in got):
        bad.append(f"Super League 2 of 2021/22 with a row per group fails: {got}")
    # F386 (Q248): the Gold Cup of 2027 and the OFC Nations Cup of 2028, formats not known yet, take the form of the
    # latest earlier row; the Copa América of 2028 (no such rule in the game) keeps "comp".
    shapes = {t["row"]: t["shape"] for t in make_format_table.format_rows(rows)}
    for rid, want in (("int-continental-280", shapes.get("int-continental-258")),
                      ("int-continental-296", shapes.get("int-continental-252")), ("int-continental-297", "comp")):
        if shapes.get(rid) != want:
            bad.append(f"Q248 form of {rid}: {shapes.get(rid)!r}, want {want!r}")
    # F380: the Taça da Liga of 2019/20 one club short, with three reserve sides in the Segunda Liga (the real two).
    taca = "cup cupgroups:4 form:11/K12l1P,K24l1P,G4x4m1,K4l1Po,K2l1P rounds:4"
    for reserves, ok in ((3, True), (2, False), (4, False)):
        s, c = lines_of("new_por_lge_cup", "t500", [(2019, "start", 2019, taca), (2019, "end", 2019, taca)])
        c.append({"season": 2019, "phase": "start", "slot": "t47", "file": "por_second", "year": 2019, "name": "x",
                  "record": 47})
        names = [f"Club {i} B" if i < reserves else f"Club {i}" for i in range(18)]
        cl = [{"season": 2019, "phase": "start", "division": 47, "club": i, "name": n} for i, n in enumerate(names)]
        failed, got = format_check(s, c, rows, clubs=cl)
        passed = not any("por-170" in x for x in failed) and any("por-170" in x and "reserve sides" in x for x in got)
        if passed != ok:
            bad.append(f"Taça da Liga 2019/20 with {reserves} reserve sides: accepted {passed}, want {ok}: {failed}")
    # F390: only the step that takes its clubs from the Segunda Liga (the first) may be short, and only by the
    # reserve sides above the real count.
    for key, reserves in (("cup cupgroups:4 form:K12l1P,23/K24l1P,G4x4m1,K4l1Po,K2l1P rounds:4", 3),
                          ("cup cupgroups:4 form:K12l1P,K24l1P,G4x4m1,K4l1Po,1/K2l1P rounds:4", 3),
                          ("cup cupgroups:4 form:11/K12l1P,23/K24l1P,G4x4m1,K4l1Po,K2l1P rounds:4", 4),
                          ("cup cupgroups:4 form:11/K12l1P,K24l1P,G4x4m1,K4l1Po,K2l1P rounds:4", 4)):
        s, c = lines_of("new_por_lge_cup", "t500", [(2019, "start", 2019, key), (2019, "end", 2019, key)])
        c.append({"season": 2019, "phase": "start", "slot": "t47", "file": "por_second", "year": 2019, "name": "x",
                  "record": 47})
        names = [f"Club {i} B" if i < reserves else f"Club {i}" for i in range(18)]
        cl = [{"season": 2019, "phase": "start", "division": 47, "club": i, "name": n} for i, n in enumerate(names)]
        if not any("por-170" in x for x in format_check(s, c, rows, clubs=cl)[0]):
            bad.append(f"Taça da Liga 2019/20 as {key!r} with {reserves} reserve sides is accepted")
    # F442: the late ties of the Nations League in March 2024 (row int-continental-245, edition 2022-23) are compared only
    # when the object of the run held an edition up to 2022 (a start in 2022 makes its first edition 2024).
    for year, ok in ((2024, True), (2022, False)):
        s, c = lines_of("new_uefa_nations_league", "t445", [(2023, "start", year, "table ladder:1"),
                                                            (2023, "end", year, "table ladder:1")])
        failed = format_check(s, c, rows)[0]
        if any("int-continental-245" in x for x in failed) == ok:
            bad.append(f"late ties of 2023/24 with an object of edition {year}: failed {failed}")
    # F441: the Finnish League Cup of 2010/11 with 12 of its 14 clubs, in a run whose Veikkausliiga has 12 clubs in 2011.
    fin = "cup cupgroups:2 form:%sG2x7m1,K8l1Po,K4l1P,K2l1P rounds:3"
    for key, league, ok in ((fin % "12/", 12, True), (fin % "12/", 14, False), (fin % "13/", 12, False),
                            (fin % "11/", 12, False), (fin % "", 12, True)):
        s, c = lines_of("new_fin_lge_cup", "t495", [(2010, "start", 2010, key), (2010, "end", 2010, key)])
        c.append({"season": 2011, "phase": "start", "slot": "t114", "file": "fin_prm", "year": 2011, "name": "x",
                  "clubs": league})
        failed, got = format_check(s, c, rows)
        passed = not any("nor-fin-100" in x for x in failed)
        if passed != ok:
            bad.append(f"Liigacup 2010/11 as {key!r} with {league} league clubs: accepted {passed}, want {ok}: {failed}")
    # F379 review: a run that ends before edition 2019 of the Copa Verde (row bra-261 of 2018/19) is set up: the
    # formatnote line of season 2018 holds the form of edition 2018. The row is not compared, whatever that form is.
    want = "cup form:K16l2P,K16l2Ps,K8l2P,K4l2P,K2l2P rounds:5"
    for key in (old, want):
        s, c = lines_of("new_bra_verde", "t488", [(2018, "start", 2018, key), (2018, "end", 2018, key)])
        NOTE_LINES[:] = [{"season": 2018, "phase": "end", "slot": "t488", "file": "new_bra_verde", "noted": 2018,
                          "key": key}]
        failed, got = fc(s, c, rows)
        NOTE_LINES.clear()
        if any("bra-261" in x for x in failed) or not any("bra-261" in x and "last step" in x for x in got):
            bad.append(f"Copa Verde 2019 not set up when the run ends ({key!r}) is compared: {failed} {got}")
    # The same note in a run that goes on: the edition was set up later and its lines hold no form of it.
    s, c = lines_of("new_bra_verde", "t488", [(2018, "start", 2018, old), (2018, "end", 2018, old),
                                              (2019, "start", 2019, "cup rounds:5"), (2019, "end", 2019, "cup")])
    NOTE_LINES[:] = [{"season": 2018, "phase": "end", "slot": "t488", "file": "new_bra_verde", "noted": 2018,
                      "key": want}]
    failed = fc(s, c, rows)[0]
    NOTE_LINES.clear()
    if not any("bra-261" in x for x in failed):
        bad.append("Copa Verde 2019 set up and never noted passes on the note of edition 2018")
    for text in bad:
        print("FAIL  " + text)
    print("PASS" if not bad else f"FAILED: {len(bad)}")
    return 1 if bad else 0


FORMAT_STARTS = "2001,2010,2016,2025"
FORMAT_EXTRA = "conference,regional,c2,spain,portugal,sweden"


def format_starts(argv):
    """--run <program> <game> --starts Y,Y,... [the other options]: one run of this check per start year, at most 4
    at once, each with --year Y and --keep <keep>/<Y> (default keep: a new folder in the temp folder), its output in
    <keep>/<Y>.log. Exit code 1 when any run fails."""
    value = arg(argv, "--starts")
    starts = [int(x) for x in (FORMAT_STARTS if value == "all" else value).split(",") if x]
    keep = os.path.abspath(arg(argv, "--keep") or tempfile.mkdtemp(prefix="cm0102-formats-"))
    for y in starts:
        if os.path.exists(os.path.join(keep, str(y))):
            print(f"rules_report_check.py: {os.path.join(keep, str(y))} exists: give a new --keep folder")
            return 2
    base, skip = [], False
    for i, a in enumerate(argv[1:], start=1):
        if skip:
            skip = False
            continue
        if a in ("--starts", "--keep", "--year"):
            skip = True
            continue
        base.append(a)
    codes = {}
    for batch in range(0, len(starts), 4):
        procs = []
        for y in starts[batch:batch + 4]:
            out = os.path.join(keep, str(y))
            os.makedirs(out, exist_ok=True)
            log = open(os.path.join(keep, f"{y}.log"), "w")
            cmd = [sys.executable, "-I", os.path.abspath(__file__)] + base + ["--year", str(y), "--keep", out]
            procs.append((y, subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT), log))
        for y, p, log in procs:
            codes[y] = p.wait()
            log.close()
    for y in starts:
        path = os.path.join(keep, f"{y}.log")
        with open(path, encoding="utf-8", errors="replace") as f:
            text = f.read().splitlines()
        summary = next((x for x in text if x.startswith("format rows compared")), "no format summary")
        print(f"start {y}: {'PASS' if codes[y] == 0 else 'FAILED'}: {summary} ({path})")
        for x in text:
            if x.startswith("FAIL"):
                print(f"  {y} {x}")
    return 1 if any(codes.values()) else 0


def check(report, game=None, last=None, expected=None, update=False, data_dir=None, start_only=False,
          names=True):
    """Prints the checks and the differences. Returns the failure texts."""
    clubs = []
    seasons, comps = read_report(report, clubs)
    rows = make_rules.read_rows()
    failed = []
    if not seasons:
        return ["the report holds no season"]
    start = seasons[0]["season"]
    got = [(s["season"], s["phase"]) for s in seasons]
    if last is not None:
        want = [(start, "start")] if start_only else [(y, p) for y in range(start, last + 1) for p in ("start", "end")]
        if got != want:
            failed.append(f"the report holds {got[:2]}...{got[-2:]} ({len(got)} parts), not the start and end of "
                          f"{start} to {last}")
    unknown = sorted({c["vtable"] for c in comps if c["file"] == "?"})
    if unknown:
        failed.append(f"competitions with an unknown class: {', '.join(unknown)}")
    if game and start == 2001 and names:
        # Changing rules on gives the real names from the first season (season_names.c), so only a run with
        # changing rules off checks the names of the data (0.7.2 league sizes slice 18).
        names = record_names(game)
        for c in comps:
            if c["season"] != 2001:
                continue
            want = names.get(("club_comp.dat", c["record"])), names.get(("nation_comp.dat", c["record"]))
            if c["name"] not in want:
                failed.append(f"base game: {c['slot']} {c['file']} record {c['record']} is {c['name']!r}, "
                              f"the data has {want[0]!r} or {want[1]!r}")
        divisions = division_counts(game)
        for c in comps:
            # Only the English divisions: the inference about +0x57 comes from them. Other nations hold
            # several objects of one class (stages) and groups, so a division count does not fit them.
            if (c["season"] == 2001 and c["phase"] == "start" and c["kind"] == "league" and c["file"].startswith("eng_")
                    and divisions.get(c["record"])):
                if c["clubs"] != divisions[c["record"]]:
                    failed.append(f"base game: {c['file']} holds {c['clubs']} clubs, club.dat has "
                                  f"{divisions[c['record']]} in division {c['record']}")
    per = collections.Counter((c["season"], c["phase"]) for c in comps)
    print(f"report: {len(got)} parts, {got[0][0]}/{(got[0][0] + 1) % 100:02d} to {got[-1][0]}/"
          f"{(got[-1][0] + 1) % 100:02d}")
    for s in seasons:
        print(f"  season {s['season']}/{(s['season'] + 1) % 100:02d} {s['phase']:5} on {s['date']}: "
              f"{per[(s['season'], s['phase'])]} competitions")
    diffs = differences(seasons, comps, rows)
    if data_dir and clubs:
        diffs = sorted(set(diffs) | club_differences(seasons, comps, clubs, data_dir, rows))
    if clubs:
        diffs = sorted(set(diffs) | division_differences(comps, clubs))
    kinds = collections.Counter(k for _, k, _ in diffs)
    print(f"differences with the rules table: {len(diffs)} ({', '.join(f'{k} {n}' for k, n in sorted(kinds.items()))})")
    if expected:
        held_seasons = {s["season"] for s in seasons}
        if update:
            write_expected(expected, diffs, held_seasons)
        known = read_expected(expected)
        if known is None:
            failed.append(f"no expected file {expected_path(expected)}: run with --update-expected")
        else:
            new = [d for d in diffs if d not in known]
            gone = sorted(d for d in known if d[0] in held_seasons and d not in set(diffs))
            for s, k, text in new:
                print(f"  NEW   {s}/{(s + 1) % 100:02d}  {k:12} {text}")
            for s, k, text in gone:
                print(f"  GONE  {s}/{(s + 1) % 100:02d}  {k:12} {text}")
            print(f"against {expected_path(expected)}: {len(new)} new, {len(gone)} gone")
            if new:
                failed.append(f"{len(new)} differences that the expected file does not list")
    else:
        for s, k, text in diffs:
            print(f"  {s}/{(s + 1) % 100:02d}  {k:12} {text}")
    return failed


def league_steps(nations, extra):
    """The new game steps of tests/smoke/smoke_run.py with other leagues selected."""
    import smoke_run
    steps = smoke_run.without_intro_click([s for s in smoke_run.STEPS if "dump" not in s and "quit" not in s])
    if nations == ["England"] and not [e for e in extra if e in EXTRA]:
        return steps
    points, below = [], []                                          # a step's time counts from the last wait
    clicks = nations[1:] if nations[0] == "all" else [n for n in nations if n != "England"]
    if nations[0] == "all":
        points.append("592 155")                                    # Select All, then a click takes a nation out
    for n in clicks:
        if n in NATION_ROWS_BELOW:
            below.append(f"390 {below_y(n)}")
        else:
            points.append(f"390 {188 + 22 * NATION_ROWS.index(n)}")
    for e in extra:
        if e in EXTRA:
            points.append(f"675 {EXTRA[e]}")                        # the extra rows lie in the first view
    if below:
        points += [DOWN_ARROW] * SCROLL + below
    picks = [f"{2000 + 1500 * i} click {p}" for i, p in enumerate(points)]
    many = nations != ["England"]
    out = []
    for s in steps:
        if s == "2500 click 705 572" and not picks[0] in out:      # Select League(s): Next
            out += picks + [f"{2000 + 1500 * len(picks) + 1000} click 705 572"]
            if many:
                out += ["wait screen:0x81e8d0", "2500 click 705 572"]   # Select Start Season: Next (England)
            continue
        if many and s in ("wait typing", "wait first-news"):
            # The game is made after the run to the start date. A 2025 start with all nations took 1226 to 1676 s on
            # the gates and passed 1800 s under the load of gate (a) and gate (b) together (ec579543, a b6a4c3ad
            # build the same to 0.1 s), so the wait is an hour. A hang still fails.
            s += " 3600000"
        if many and s == "1000 click 155 163":
            s = "2000 click 155 188"                                # Select Team: Arsenal, below the Nation box
        out.append(s)
    return out


def rules_table(program, game):
    """The rules table for RECOMP_RULES_TABLE (the names and club tables lie next to it): the build's
    seasons/rules.tsv next to the program, else the game folder's Seasons/rules.tsv. A download, the AppImage
    and a wrapper script (the Windows build under wine) have no seasons folder next to the program; without
    the fall-back their runs had no table at all.

    With neither table the run stops here. A game with no table plays the original's formats, so a save of a
    season game loaded without one plays the season code's stages with the original's slots: the July 2018
    saves of 5 December stopped at "call to 0 (from 0x51f968)" when AsiaClubChamp::advance_stage 0x40c070
    moved +0x30 to a stage it never builds (0x40c0eb). A program copied without its seasons folder did that."""
    table = os.path.join(os.path.dirname(os.path.abspath(program)), "seasons", "rules.tsv")
    if not os.path.exists(table):
        table = os.path.join(os.path.abspath(game), "Seasons", "rules.tsv")
    if not os.path.exists(table):
        raise SystemExit(f"no rules table: neither {os.path.dirname(os.path.abspath(program))}/seasons/rules.tsv "
                         f"nor {table} exists (copy the build's seasons folder next to the program)")
    return table


def run(program, game, last, year, database, nations, extra, keep, timeout, options_more=None, env_more=None,
        start_only=False, stop_on_box=False):
    """Plays the season jump. options_more: lines of settings.txt over the defaults (for example
    changing_rules = on, tests/seasons/season_change_run.py); env_more: more environment variables; start_only:
    the run ends after the first start report (slice 15)."""
    import smoke_run
    import custom_database_run as cdr
    work = keep or tempfile.mkdtemp(prefix="cm0102-rules-report-")
    os.makedirs(work, exist_ok=True)
    user, home, shots = (os.path.join(work, d) for d in ("user", "home", "shots"))
    for d in (user, home, shots):
        os.makedirs(d)
    options = {"display": "classic", "changing_rules": "off", "faster_days": "on", "database": "3.9.68"}
    options.update(options_more or {})
    env_extra = dict(env_more or {})
    # Slice 20: Spain and Portugal sit below the 16 rows of the Select League(s) screen, so their extra division
    # comes from the test switch RECOMP_TEST_EXTRA (season_divisions.h).
    test_extra = [e for e in extra if e in ENV_EXTRA]
    if test_extra:
        env_extra["RECOMP_TEST_EXTRA"] = ",".join(test_extra)
    if year:
        env_extra["RECOMP_START_SEASON"] = str(year)
    if database:                               # a run with a database never falls back to the base data
        database = database_folder(database)
        cdr.copy_data(database, os.path.join(user, "Databases", os.path.basename(database)))
        options["database"] = "folder:" + os.path.basename(database)
    with open(os.path.join(user, "settings.txt"), "w") as f:
        for k, v in options.items():
            f.write(f"{k} = {v}\n")
    steps = league_steps(nations, extra)
    report = os.path.join(work, "report.tsv")
    table = rules_table(program, game)
    env = dict(os.environ, HOME=home, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", RECOMP_NO_BOX="1",
               RECOMP_USER_DIR=user, RECOMP_FIXED_CLOCK="1", RECOMP_SEASON_JUMP=str(last), RECOMP_SCREEN_LOG="1",
               RECOMP_RULES_REPORT=report, RECOMP_RULES_TABLE=table,
               **({"RECOMP_RULES_REPORT_STOP": "start"} if start_only else {}),
               RECOMP_SCRIPT="; ".join(smoke_run.scaled_steps("classic", shots, steps)), **env_extra)
    start = time.time()
    log_path = os.path.join(work, "stderr.txt")
    with open(log_path, "w") as log:
        if stop_on_box:                         # slice 30a: a box makes the game wait; stop it by its PID at once
            p = subprocess.Popen([program, "--game", game, "-seed", "1"], env=env, stdout=subprocess.DEVNULL,
                                 stderr=log)
            code = None
            while code is None:
                time.sleep(5)
                code = p.poll()
                with open(log_path, encoding="latin-1") as f:
                    boxed = "recomp: message box from" in f.read()
                if code is None and (boxed or time.time() - start > timeout):
                    p.kill()
                    p.wait()
                    code = "box" if boxed else "timeout"
        else:
            try:
                r = subprocess.run([program, "--game", game, "-seed", "1"], env=env, stdout=subprocess.DEVNULL,
                                   stderr=log, timeout=timeout)
                code = r.returncode
            except subprocess.TimeoutExpired:
                code = "timeout"
    print(f"run: code {code} after {time.time() - start:.0f} s, log {os.path.join(work, 'stderr.txt')}")
    if database:
        no_fallback(log_path, database)
    drawn = failed_lines(log_path)
    for line in drawn:
        print(line)
    if code == 0 and drawn:
        code = "failed draw"            # F387: every caller of run() fails a code that is not 0
    return code, report


DATABASES = "/Users/max/Projects/cm0102/test-fixtures/databases"
# The start of the name of each start year's season database folder (gate_run.py plays the same folders).
SEASON_DATABASES = {2003: "October 2003", 2005: "September 2005", 2007: "November 2007", 2008: "September 2008",
                    2009: "September 2009", 2010: "September 2010", 2011: "September 2011", 2012: "September 2012",
                    2013: "Autumn 2013", 2014: "October 2014", 2015: "October 2015", 2016: "October 2016",
                    2017: "October 2017", 2018: "October 2018", 2019: "October 2019", 2020: "November 2020",
                    2021: "October 2021", 2022: "October 2022", 2023: "October 2023", 2024: "October 2024",
                    2025: "December 2025", 2026: "October 2026"}
# Our own season databases, zips in OWN_DBS (gate_run.py --own-dbs).
OWN_DBS = "/Users/max/Projects/cm0102/own-dbs"
OWN_DATABASES = {2002: "Summer 2002", 2004: "Summer 2004", 2006: "Summer 2006"}
# The start years whose expected files were written on the base data (3.9.68), not on a season database: 2001, and
# 2002, written before Summer 2002 was made (docs/research/2026-10-21-expected-files-060.md). gate_run.py plays
# Summer 2002 for 2002; it has no expected file.
BASE_DATA_YEARS = (2001, 2002)


def data_folder(path):
    """The folder of index.dat: the folder itself, or its one subfolder that holds it (the October 2026 zip unpacks
    to "October 2026/October 2026 Data Update")."""
    if os.path.isfile(os.path.join(path, "index.dat")):
        return path
    subs = [os.path.join(path, n) for n in sorted(os.listdir(path))
            if os.path.isfile(os.path.join(path, n, "index.dat"))]
    return subs[0] if len(subs) == 1 else path


def database_folder(path):
    """The folder of index.dat in the database folder path (data_folder). Stops when path is no folder or neither
    it nor one subfolder holds index.dat, so a run never plays the base data in place of a database."""
    if not os.path.isdir(path):
        raise SystemExit(f"no database folder {path}")
    folder = data_folder(path)
    if not os.path.isfile(os.path.join(folder, "index.dat")):
        raise SystemExit(f"no index.dat in {path} or in one subfolder of it")
    return folder


def no_fallback(log_path, database):
    """Stops when the game's log says it read its own Data in place of the database folder (files.c: "no usable
    folder")."""
    if os.path.isfile(log_path):
        with open(log_path, encoding="latin-1") as f:
            if "no usable folder" in f.read():
                raise SystemExit(f"the game did not read {database} and fell back to its own Data (log {log_path})")


def season_database(year, databases=DATABASES):
    """The season database folder of a year of SEASON_DATABASES in databases; stops when there is none."""
    names = sorted(n for n in os.listdir(databases) if n.startswith(SEASON_DATABASES[year])) \
        if os.path.isdir(databases) else []
    if not names:
        raise SystemExit(f"rules_report_check.py: no database folder for {SEASON_DATABASES[year]} in {databases}")
    return data_folder(os.path.join(databases, names[0]))


def own_database(year, own, unpack_to):
    """Our own database of a year of OWN_DATABASES, unpacked from its zip in own into unpack_to (as gate_run.py
    database() does); stops when there is no zip."""
    path = os.path.join(own, OWN_DATABASES[year] + ".zip")
    if not os.path.isfile(path):
        raise SystemExit(f"rules_report_check.py: no {OWN_DATABASES[year]}.zip in {own}")
    with zipfile.ZipFile(path) as z:
        z.extractall(unpack_to)
    return data_folder(os.path.join(unpack_to, OWN_DATABASES[year]))


def run_database(argv, year, unpack_to):
    """The database folder of a --run (None: the base data). An explicit --database stays. Without it a start year
    plays the database of its expected files: with the base data a 2007 start compared the 2001 clubs with the
    November 2007 file (Brazilian state championships of 12, 5 and 5 clubs, batch P rr2007-a, open item 129). An own
    database is unpacked into unpack_to, which the caller deletes after the run."""
    if "--database" in argv:
        return os.path.abspath(arg(argv, "--database"))
    if not year or year in BASE_DATA_YEARS:
        return None
    if year in OWN_DATABASES:
        return own_database(year, os.path.abspath(arg(argv, "--own-dbs", OWN_DBS)), unpack_to)
    if year not in SEASON_DATABASES:
        raise SystemExit(f"rules_report_check.py: no database for {year}; give --database")
    return season_database(year, os.path.abspath(arg(argv, "--databases", DATABASES)))


def arg(argv, name, default=None):
    return argv[argv.index(name) + 1] if name in argv else default


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    update = "--update-expected" in argv
    if argv[1] == "--league-advance":
        stalls = league_advance(argv[2:])
        for line in stalls:
            print(f"FAIL  {line}")
        print("PASS" if not stalls else f"FAILED: {len(stalls)}")
        return 1 if stalls else 0
    formats = "--formats" in argv                                   # 0.7.4 slice 1: the format-row check
    edits = dict([arg(argv, "--edit-shape").split("=", 1)]) if "--edit-shape" in argv else None
    release = "--release" in argv                                   # L6: an open row fails too
    format_nations = [x.strip() for x in arg(argv, "--format-nations").split(",")] if "--format-nations" in argv \
        else None
    if argv[1] == "--formats-self-test":
        return format_self_test()
    if argv[1] == "--run" and "--starts" in argv:
        return format_starts(argv)
    if argv[1] != "--run" and formats:
        last = int(arg(argv, "--last")) if "--last" in argv else None
        failed = format_main(argv[1], last, format_nations, edits, release)
    elif argv[1] != "--run":
        failed = check(argv[1], expected=arg(argv, "--expected"), update=update, data_dir=arg(argv, "--data"),
                       start_only="--start-only" in argv)
    else:
        program, game = os.path.abspath(argv[2]), os.path.abspath(argv[3])
        year = int(arg(argv, "--year", 0)) or None
        last = int(arg(argv, "--last", 2027))
        nations = arg(argv, "--nations", "england")
        words = [x.strip().lower().replace("_", " ") for x in nations.split(",")]
        # A nation below the first view (Turkey) is a word too: the clicks take NATION_ROWS_BELOW.
        names = [next(n for n in NATION_ROWS + NATION_ROWS_BELOW if n.lower() == w.lstrip("-"))
                 for w in words if w != "all"]
        if format_nations is None and words[0] != "all":
            format_nations = names                                  # the nation filter: the nations given
        nations = (["all"] + names) if words[0] == "all" else names
        if nations[0] != "all" and "England" not in nations:
            nations = ["England"] + nations                      # Arsenal: England stays selected
        # The format-row check of every nation takes every extra division unless --extra says otherwise.
        extra = [x for x in arg(argv, "--extra", FORMAT_EXTRA if formats and words[0] == "all" else "").split(",") if x]
        keep = os.path.abspath(arg(argv, "--keep")) if "--keep" in argv else None
        timeout = int(arg(argv, "--timeout", 200000 if formats else 7200))   # a 2001 start to 2027 took over 8 hours
        start_only = "--start-only" in argv
        if start_only:
            last = year or 2001
        rules = arg(argv, "--changing-rules", "on" if formats else "off")   # slices 18 and 22; on for --formats
        if rules not in ("on", "off"):
            print("--changing-rules takes on or off")
            return 2
        name = ("changing-" if rules == "on" else "") + f"{year or 2001}-{nations[0].lower()}" + "".join(
            f"{'-no' if nations[0] == 'all' else '-'}{n.lower().replace(' ', '_')}" for n in nations[1:]) + \
            "".join(f"-{e}" for e in extra) + ("-start" if start_only else "")
        unpacked = tempfile.mkdtemp(prefix="cm0102-rules-report-db-")     # an own database, deleted after the run
        try:
            database = run_database(argv, year, unpacked)
            print(f"database: {database or 'the base data (3.9.68)'}")
            code, report = run(program, game, last, year, database, nations, extra, keep, timeout,
                               options_more={"changing_rules": rules}, start_only=start_only,
                               env_more={"RECOMP_SEASON_CHANGE_LOG": "1"} if rules == "on" else None)
            failed = [] if code in (0, "failed draw") else [f"the run ended with code {code}"]
            log = os.path.join(os.path.dirname(report), "stderr.txt")
            failed += [f"failed draw: {line}" for line in failed_lines(log)]
            if os.path.exists(log):
                with open(log, encoding="latin-1") as f:
                    failed += first_and_again(f.read())
            if os.path.exists(report) and formats:
                failed += format_main(report, last, format_nations, edits, release)
            elif os.path.exists(report):
                failed += check(report, game if not database else None, last, name, update,
                                data_dir=database or os.path.join(game, "Data"), start_only=start_only,
                                names=rules == "off")
            else:
                failed.append("the run wrote no report")
        finally:
            shutil.rmtree(unpacked, ignore_errors=True)
    if argv[1] != "--run":          # F387: a report with the log of its run beside it (a leg folder)
        log = os.path.join(os.path.dirname(os.path.abspath(argv[1])), "stderr.txt")
        failed = [f"failed draw: {line}" for line in failed_lines(log)] + failed
    for text in failed:
        print("FAIL  " + text)
    print("PASS" if not failed else f"FAILED: {len(failed)}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
