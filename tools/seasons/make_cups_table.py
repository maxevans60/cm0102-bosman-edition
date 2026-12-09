#!/usr/bin/env python3
"""Makes src/recomp_rt/win/season_cups_table.c from tools/seasons/cup_formats/<nation>.tsv (0.6.0 slice 21).

Usage:
    python3 -I tools/seasons/make_cups_table.py            write season_cups_table.c
    python3 -I tools/seasons/make_cups_table.py --check    exit 1 when season_cups_table.c is not the file that
                                                           the files of cup_formats/ would give

The cup table (one file per nation since 0.7.4, L18: cup_formats/eng.tsv) has one row for each cup and season
in which the format of its rounds changes. The facts come
from the "format" column of the cup rows of the rules table (docs/research/rules-0.6.0/<part>.tsv). Columns:
    file      the source file of the cup class of the original (eng_fa_cup, as comp_file in the rules table)
    season    the start year of the first season of the format (2016 for 2016/17), from 2002 on: the base game
              (2001/02) keeps the original's rounds
    rounds    a type row: how many rounds the class makes (cup+0x3c). The game applies the row only when the cup
              holds this many rounds, so a wrong class stops at run time with a log line and does nothing. For
              ita_cup and hol_cup (League classes) it is the round count of the knockout stage that
              create_schedule writes (5 at 0x63ed91, 6 at 0x5f381d; slice 21b).
              An engine row: the rounds of the season, 2 to 16 (0.7.4 slice 5, the cup engine).
    types     one word for each round, first round first: the way the round is played
                  .   keep the round as the original makes it (an engine row: the class's round at the same
                      distance from the final, or its first round for a round before them)
                  E   single match, extra time then penalties on the day, no replay
                  P   single match, penalties after 90 minutes, no replay
                  R   single match, a level match is replayed once (the replay has extra time and penalties)
                  RP  as R, a level replay goes straight to penalties
                  L   two legs, away goals count (extra time and penalties after the second leg)
                  LN  two legs, no away goals rule (extra time and penalties after the second leg)
                  LP  two legs, no away goals rule, penalties after the second leg, no extra time
                  LH  two legs, away goals count only after extra time (the League Cup rule)
                  G   (an engine row, 0.7.4 slice 23) a group stage: see groups
    entry     (0.7.4 slice 5; a file may leave the column out, then every row is a type row)
              "-": a type row, the class's round table with the types above.
              Numbers, one for each round: an engine row. The cup engine (src/recomp_rt/win/season_cup_engine.c)
              builds the round table of the season: round r takes entry[r] new clubs, the weakest first, besides
              the winners of round r - 1. Every round must hold an even number of clubs and the last round 2.
              A club of the list with a bye in a round is a new club of the next round. -N: no new club, and N winners
              of the round before have a bye to the round after it (0.7.4 slice 23, season_cups.h).
              The sum of the new clubs is the entrant count. A Cup class keeps its own entrant count, so the sum must be the
              class's (BelFaCup 112); the Coppa Italia and the KNVB Cup take any count, from their own list and
              the nation's other clubs. 0.7.4 slice 23: every class takes the row's count (the entrant list follows
              the row), and a G takes the new clubs of the entrant list that enter at its groups; the first round
              after a G holds entry clubs alone: the G's qualifiers, the winners that skipped it (pass=1) and the
              byes of the entrant list (the strongest), the best of them in the latest round.
    groups    (0.7.4 slice 23; a file may leave the column out) "-", or one spec for each G of types, separated by
              ";". A spec is named words: g=N the groups, m=1 or 2 the meetings (single round robin, home and away),
              p=N the clubs of each group that go through, x=N the best clubs of the next place that go through
              (default 0), pass=1 the winners of the knockout before the groups skip them and join the knockout
              after them (default 0), league=6 a league phase of one table in which each club plays 6 (0.7.4 slice
              24), early=1 the byes enter before the group winners (0.7.4 slice 24), title=1, up, uc, lp, low=1, pair=1
              north and pots (0.7.4 slice 24, SeasonCupGroupSpec in season_cups.h). The engine's phases: docs/research/2026-12-01-format-shapes.md.
    who       (0.7.4 slice 23; a file may leave the column out) "-", or the entrant rule of the season: words "N@L" and,
              last, "N@L+" (season_cups.h, season_cup_engine_who), the strongest first, for example "2@1 1@2 1@3 48@3+"
              (the Emperor's Cup of 2020). Their sum is the row's clubs. Cup classes only.
    dates     (0.7.4 slice 24; a file may leave the column out) "-": the class's dates, or the dates of each round and
              group match day (season_cups.h, season_cup_row_dates), "D/M", "D/M:S" for two legs, a last "."; a "+"
              before the first word: the cup begins in the next year.
    regions   (0.7.4 slice 24; a file may leave the column out) "-", or the first rounds of a knockout that are drawn
              within two regions, north and south.
    sentence  the news sentence of the change, plain words (no "<" and no "%"), or "-": no news (a row that changes the dates
              alone)
A row holds the whole format of its cup from that season on: the game takes the latest row of a cup that is not
later than the season. The round fields that the types set are in src/recomp_rt/win/season_cups.c and in
docs/research/2026-10-17-cup-round-record.md. The engine and its rows: docs/research/2026-12-01-format-shapes.md
(section "The cup engine"). A bad row stops the tool with exit code 1.
"""
import csv
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
SRC = os.path.join(HERE, "cup_formats")     # one file per nation (0.7.4 slice 1, L18)
OUT = os.path.join(ROOT, "src", "recomp_rt", "win", "season_cups_table.c")
WORDS = {".": ".", "E": "E", "P": "P", "R": "R", "RP": "S", "L": "L", "LN": "N", "LP": "Q", "LH": "H", "G": "G"}
# The cup classes whose create_round_table the game wraps (src/recomp_rt/win/season_kind_cups.c; spa_super in
# season_super_cups.c, 0.7.4 slice 24).
CLASSES = {"eng_fa_cup", "eng_cc_cup", "eng_fa_trophy", "sco_fa_cup", "bel_fa_cup", "fra_cup", "fra_lge_cup", "nor_cup",
           "spa_cup", "spa_super", "tur_cup", "rus_cup", "ita_cup", "hol_cup",
           "den_cup", "jap_emp_cup", "jap_j_cup",   # 0.7.4 slice 23
           "nir_cup", "pol_lge_cup", "fin_cup", "sco_chal_cup", "wel_lge_cup", "kor_league_cup",   # 0.7.4 slice 24
           "ita_c_cup", "gre_cup",  # 0.7.4 slice 23: League classes, engine rows only (season_cup_engine.c)
           # 0.8.3 G7 (issue 142): the wraps of season_kind_cups.c and, for the FAI Cup, season_calendar_game.c
           "ire_chal_cup", "por_cup", "wel_cup", "kor_fa_cup", "usa_open_cup", "pol_cup", "bra_cup", "cro_cup"}
FIRST, LAST = 2002, 2099
HEADER = ["file", "season", "rounds", "types", "sentence"]
HEADER_ENTRY = ["file", "season", "rounds", "types", "entry", "sentence"]
HEADER_GROUPS = ["file", "season", "rounds", "types", "entry", "groups", "sentence"]
HEADER_WHO = ["file", "season", "rounds", "types", "entry", "groups", "who", "sentence"]
HEADER_DATES = ["file", "season", "rounds", "types", "entry", "groups", "dates", "sentence"]
HEADER_REGIONS = ["file", "season", "rounds", "types", "entry", "groups", "dates", "regions", "sentence"]
GROUP_MAX = 3               # SEASON_CUP_GROUP_MAX in season_cups.h
GROUP_DAYS = 10             # the match days of a group stage
TITLE_DAYS = 14             # SEASON_CUP_GROUP_DAYS, a title table
GROUPS_MAX = 32             # SEASON_CUP_GROUPS_MAX
STAGE_MAX = 40              # SEASON_CUP_STAGE_MAX
GROUP_WORDS = ("g", "m", "p", "x", "pass", "league", "early", "title", "up", "uc", "lp", "low", "pair", "north", "pots",
               "pens", "de")      # 0.8.3: pens, de (issue 184, X29)
LEAGUE_CLUBS, LEAGUE_MATCHES = 40, 6    # SEASON_CUP_LEAGUE_CLUBS, SEASON_CUP_LEAGUE_MATCHES
ENGINE_MAX = 24             # SEASON_CUP_ENGINE_MAX in season_cups.h (0.8.3: 24)
PHASE_MAX = 12              # SEASON_CUP_PHASE_MAX (0.8.3: 12)
# The rounds of the double elimination of form de (season_cup_bracket in season_cups.c): the sources a and b of each round,
# ("g", place), ("p", 0) the passed winners, ("w", round) or ("l", round) the winners or losers of an earlier round.
BRACKET_BASE = [(("g", 1), ("g", 0)), (("p", 0), ("g", 2)), (("w", 1), ("l", 0)), (("w", 0), None), (("w", 2), None),
                (("w", 4), ("l", 3)), (("w", 3), None), (("w", 5), None)]


def bracket(de):
    """The rounds of double elimination form de (1 to 3), or None."""
    if de not in (1, 2, 3):
        return None
    out = list(BRACKET_BASE)
    if de == 1:
        out.append((("w", 7), ("l", 6)))
    out.append((("w", 6), ("w", len(out) - 1)))
    return out


def bracket_clubs(rounds, b, groups):
    n = 0
    for side in rounds[b]:
        if side is None:
            continue
        kind, src = side
        n += groups if kind in ("g", "p") else bracket_clubs(rounds, src, groups) // 2
    return n
# The classes whose season the engine can build (season_cup_engine.c), with the entrant count that the class picks (the
# sum of +0x1c, new clubs, of its create_round_table) for reference, or None for a League class. Since 0.7.4 slice 23
# the entrant list follows the row (season_cup_engine_order): a row may hold more or fewer clubs.
ENGINE_COUNT = {"bel_fa_cup": 112, "ita_cup": None, "hol_cup": None,
                # 0.7.4 slice 23: the sum of +0x1c (new clubs) of each class's create_round_table
                "den_cup": 92,          # DenCup 0x550c70: 64, 8, 8, 6, 6 (0x550d7f..0x550f54)
                "rus_cup": 48,          # RusCup 0x7e9530: 32, 16 (select_entrants 0x7e99a0 fills 48)
                "tur_cup": 64,          # TurCup 0x8fc670: 36, 10, 18 (collect_entrants 0x8fcb90 fills 64)
                "jap_emp_cup": 80,      # JapEmpCup 0x661ff0: 64, 0, 16 (collect_entrants 0x6624f0 fills 80)
                "jap_j_cup": 28,        # JapJCup 0x665640: a knockout of 28 clubs in 5 rounds
                "ita_c_cup": None,      # ItaCCup (League class): 16 groups (+0x2c 0x10 at 0x63ccc2)
                "gre_cup": None,        # GreCup (League class): 11 groups (+0x2c 0xb at 0x5e8922)
                # 0.7.4 slice 24
                "spa_cup": 83, "sco_fa_cup": 50,    # the counts of slice 24's read of the classes
                "nir_cup": 32,          # NirCup 0x78a870: 32 (+0x3e at 0x78aca5)
                "pol_lge_cup": 36,      # PolLgeCup 0x7ca7a0: 36 in 2001, else 34 (0x7cad47, 0x7cad4f)
                "fin_cup": 76,          # FinCup 0x592510 (collect_entrants 0x592a20 takes 76, 0x592a34)
                "sco_chal_cup": 30,     # ScoChalCup 0x7ecc40 (0x7ed01b)
                "wel_lge_cup": None, "kor_league_cup": None,    # League classes
                # 0.8.3 G7 (issue 142): the sum of +0x1c of each class's create_round_table (stage 0xff; each returns
                # no table for another stage, the cmp al, 0xff at +0xa), read by the emulator of make_cup_class_dates.py
                "eng_fa_cup": 152,      # EngFaCup 0x56f320: 56, 52, 0, 44 (collect_entrants 0x56fab0 fills 152)
                "eng_cc_cup": 92,       # EngCcCup 0x56c570: 56, 36 (collect_entrants 0x56ccc0 fills 92)
                "eng_fa_trophy": 32,    # EngFaTrophy 0x570ec0: 32
                "fra_cup": 222,         # FraCup 0x5ba3f0: 40, 164, 0, 18 (collect_entrants 0x5baa50 fills 222)
                "fra_lge_cup": 54,      # FraLgeCup 0x5bcc40: 16, 20, 18 (collect_entrants 0x5bd160 fills 54)
                "ire_chal_cup": 42,     # IreChalCup 0x634360: 20, 22 (collect_entrants 0x6347d0 fills 42)
                "por_cup": 164,         # PorCup 0x7cdc40: 128, 18, 17, 1 (collect_entrants 0x7ce220 fills 164)
                "wel_cup": 32,          # WelCup 0x9246e0: 32 (collect_entrants 0x924ab0 fills 32)
                "kor_fa_cup": 32,       # KorFaCup 0x66a720: 32 (collect_entrants 0x66aaf0 fills 32)
                "usa_open_cup": 32,     # UsaOpenCup 0x90b170: 32 (collect_entrants 0x90b530 fills 32)
                "pol_cup": 52,          # PolCup 0x7c8040: 8, 28, 16 (collect_entrants 0x7c8550 fills 52)
                "bra_cup": 71,          # BraCup 0x427700: 54, 7, 5, 5 (select_entrants 0x427f00 fills 71)
                "cro_cup": 48,          # CroCup 0x517740: 32, 16 (collect_entrants 0x517bb0 fills 48)
                }


def group_specs(text, count):
    """[{g, m, p, x, pass}] of the groups column, one for each G; raises ValueError with the reason."""
    specs = []
    if text not in ("-", "", None):
        for part in text.split(";"):
            spec = {k: 0 for k in GROUP_WORDS if k not in ("g", "m", "p")}
            for word in part.split():
                key, _, value = word.partition("=")
                if key not in GROUP_WORDS or not value.isdigit():
                    raise ValueError(f"bad group word {word!r} (the words are {', '.join(GROUP_WORDS)}, each =N)")
                spec[key] = int(value)
            if any(k not in spec for k in ("g", "m", "p")):
                raise ValueError(f"a group spec needs g, m and p: {part.strip()!r}")
            specs.append(spec)
    if len(specs) != count:
        raise ValueError(f"types hold {count} G but groups gives {len(specs)} specs")
    if count > GROUP_MAX:
        raise ValueError(f"at most {GROUP_MAX} group stages")
    return specs


def group_sizes(clubs, groups):
    """season_cup_group_sizes: the larger groups first, or None."""
    if groups < 1 or clubs < 2 * groups or clubs > 10 * groups:
        return None
    return [clubs // groups + (1 if g < clubs % groups else 0) for g in range(groups)]


def spec_sizes(g, clubs):
    """season_cup_spec_sizes: the group sizes of a spec, or None."""
    def league(n):
        return g["league"] == LEAGUE_MATCHES and n % 2 == 0 and 12 <= n <= LEAGUE_CLUBS
    if g["league"]:
        ok = g["g"] == 1 and g["m"] == 1 and not g["x"] and league(clubs)
        if g["north"]:
            ok = ok and all(league(n) and n % (2 * g["pots"] if g["pots"] == 3 else 4) == 0
                            for n in (g["north"], clubs - g["north"]))
        ok = ok and g["pots"] in (3, 4) and clubs % (2 * g["pots"] if g["pots"] == 3 else 4) == 0
        return [clubs] if ok else None
    if g["title"]:
        return [clubs] if g["g"] == 1 and g["m"] == 1 and not g["x"] and not g["up"] and 2 <= clubs <= TITLE_DAYS else None
    if not g["up"]:
        return group_sizes(clubs, g["g"])
    if g["up"] >= g["g"] or g["lp"] < 1 or g["uc"] >= clubs:
        return None
    a, b = group_sizes(g["uc"], g["up"]), group_sizes(clubs - g["uc"], g["g"] - g["up"])
    return a + b if a and b else None


def spec_days(g, sizes):
    def days(n):
        return (n if n % 2 else n - 1) * g["m"]
    return g["league"] or max(days(sizes[0]), days(sizes[g["up"]]) if g["up"] else 0)


def phases(types, entry, specs):
    """The phases of an engine row, as season_cup_phases in C: [(kind, rounds, clubs, out, list_new)], or the reason
    (a string) when the engine cannot play it. types: one letter a word (WORDS values)."""
    words = len(types)
    if len(entry) != words:
        return f"entry must be {words} numbers"
    if not (1 if specs and specs[0]["title"] else 2) <= words <= ENGINE_MAX:
        return f"an engine row has 2 to {ENGINE_MAX} words"
    out, w, carry, passed, spec, after = [], 0, 0, 0, 0, False
    while w < words:
        if types[w] == "G":
            g = specs[spec]
            if w < words - 1 and types[w + 1] == "G" or (w == words - 1) != bool(g["title"]):
                return "a group stage needs a knockout after it, a title table is the last word"
            if (g["low"] or g["pair"]) and w:
                return "low and pair are for a row that starts with the groups"
            clubs = (0 if g["pass"] else carry) + entry[w]
            sizes = spec_sizes(g, clubs)
            if not 1 <= g["g"] <= GROUPS_MAX or g["m"] not in (1, 2) or g["p"] < 1 or g["x"] > g["g"] or sizes is None:
                return f"group stage {spec + 1}: {clubs} clubs cannot make {g['g']} groups of 2 to 10"
            days = spec_days(g, sizes)
            low = g["lp"] if g["up"] else g["p"]
            if low + (1 if g["x"] else 0) > sizes[-1] or days > (TITLE_DAYS if g["title"] else GROUP_DAYS) or (
                    g["up"] and (g["p"] > sizes[g["up"] - 1] or g["x"] > g["g"] - g["up"])):
                return f"group stage {spec + 1}: more clubs go through than a group holds, or over {GROUP_DAYS} days"
            q = (g["up"] * g["p"] if g["up"] else 0) + (g["g"] - g["up"]) * low + g["x"]
            out.append(("G", 1, clubs, q, entry[w]))
            passed = carry if g["pass"] else 0
            carry, after, spec = q, True, spec + 1
            w += 1
            if g["de"]:
                rounds = bracket(g["de"])
                if (not rounds or not g["pass"] or g["g"] != 4 or g["p"] != 3 or g["x"] or g["up"] or g["league"]
                        or g["title"] or passed != g["g"] or words - w != len(rounds)):
                    return (f"group stage {spec}: de={g['de']} needs g=4 p=3 pass=1, the 4 winners of the knockout before "
                            f"and {len(rounds) if rounds else '?'} words after it")
                for b in range(len(rounds)):
                    if types[w + b] == "G" or entry[w + b] != 0:
                        return f"word {w + b + 1}: a round of the double elimination takes no new clubs (0)"
                    n = bracket_clubs(rounds, b, g["g"])
                    out.append(("K", 1, n, n // 2, 0))
                carry, w = 1, words
            continue
        first, pool, listed, clubs = w, 0, 0, 0
        while w < words and types[w] != "G":
            if entry[w] < 0:
                return "byes of winners (a number below 0) in a row with groups"
            teams = entry[w] if (w == first and after) else carry + entry[w]
            if after:
                pool += entry[w]
            else:
                listed += entry[w]
            if w == first:
                clubs = teams
            if teams < 2 or teams % 2:
                return f"word {w + 1} holds {teams} clubs: a round needs an even number, 2 or more"
            carry = teams // 2
            w += 1
        if after:
            listed = pool - out[-1][3] - passed
            if listed < 0:
                return f"the knockout after group stage {spec}: {pool} clubs, fewer than its qualifiers and passed"
        out.append(("K", w - first, clubs, carry, listed))
        passed = 0
    if carry != 1 or (out[-1][0] != "K" and not specs[-1]["title"]):
        return f"the last round holds {2 * carry} clubs, not 2"
    stages = sum(1 for x in out if x[0] == "K") + sum(s["g"] for s in specs)
    if len(out) > PHASE_MAX:
        return f"{len(out)} phases, more than {PHASE_MAX}"
    if stages > STAGE_MAX:
        return f"{stages} stage objects, more than {STAGE_MAX}"
    return out


def entrants(types, entry, specs):
    """The entrant count of an engine row (season_cup_engine_entrants), 0 for a row that phases() refuses."""
    p = phases(types, entry, specs)
    return sum(x[4] for x in p) if isinstance(p, list) else 0


def engine_error(entry, rounds):
    """None when the entry list is a knockout of `rounds` rounds, else the reason (season_cup_engine_check in C)."""
    if len(entry) != rounds:
        return f"entry must be {rounds} numbers"
    if not 2 <= rounds <= ENGINE_MAX:
        return f"an engine row has 2 to {ENGINE_MAX} rounds"
    if entry[0] < 2:
        return "the first round must take 2 clubs or more"
    t = round_teams(entry)
    for r, e in enumerate(entry):
        if t[r] < 2 or t[r] % 2:
            return f"round {r + 1} holds {t[r]} clubs: a round needs an even number, 2 or more"
        if e < 0 and (r == 0 or r > rounds - 2 or entry[r - 1] < 0):
            return f"round {r + 1} cannot give byes"
    if t[-1] != 2:
        return f"the last round holds {t[-1]} clubs, not 2"
    return None


def round_teams(entry):
    """The clubs of each round of a knockout (season_cup_engine_teams in C)."""
    out, carry, byes = [], 0, 0
    for e in entry:
        out.append(carry + byes + e)
        byes, carry = max(0, -e), out[-1] // 2
    return out


def who_error(who, entry):
    """None for a good entrant rule, else the reason (season_cup_engine_who in C)."""
    total, words = 0, who.split(" ")
    for i, w in enumerate(words):
        m = re.fullmatch(r"(\d+)@(\d+)(\+?)", w)
        if not m or not 1 <= int(m[1]) <= 512 or not 1 <= int(m[2]) <= 20 or (m[3] and i < len(words) - 1):
            return f"bad entrant rule word {w!r}"
        total += int(m[1])
    if len(words) > 6:
        return "an entrant rule has at most 6 words"
    clubs = sum(e for e in entry if e > 0)
    return None if total == clubs else f"the entrant rule gives {total} clubs, the entry {clubs}"


def engine_rows():
    """{file: [(season, rounds, [entry], groups)]} of every row of the cup table, sorted by season; entry [] for a type
    row. rounds: the knockout rounds (the words less the group stages, 0.7.4 slice 23); groups: the groups of all its
    group stages. make_format_table.py reads it for the rounds:N and cupgroups:N pieces of a cup row. A bad row stops
    it as it stops text()."""
    text()
    out = {}
    for _, r in read_files():
        entry = [int(w) for w in r["entry"].split()] if r.get("entry", "-") not in ("-", None) else []
        words = r["types"].split()
        specs = group_specs(r.get("groups", "-"), words.count("G"))
        out.setdefault(r["file"], []).append((int(r["season"]), len(words) - words.count("G"), entry,
                                              sum(g["g"] for g in specs)))
    for v in out.values():
        v.sort()
    return out


def tail(g):
    """The values of a spec after pass, less the zeros at the end (the other members of SeasonCupGroupSpec)."""
    v = [g[k] for k in GROUP_WORDS[5:]]
    while v and not v[-1]:
        v.pop()
    return v


def fail(text):
    raise SystemExit("make_cups_table.py: " + text)


def read_files():
    """[(where, row)] of every file of SRC, the files sorted by name. A file holds the cups of its nation only (the
    nation is the first word of the class file: eng_fa_cup is in eng.tsv)."""
    out = []
    for path in sorted(glob.glob(os.path.join(SRC, "*.tsv"))):
        name = os.path.basename(path)
        with open(path, newline="", encoding="utf-8") as f:
            rows = list(csv.DictReader(f, delimiter="\t"))
        if not rows or list(rows[0].keys()) not in (HEADER, HEADER_ENTRY, HEADER_GROUPS, HEADER_WHO, HEADER_DATES, HEADER_REGIONS):
            fail(f"cup_formats/{name}: the first line must name {', '.join(HEADER_GROUPS)} (or the same without groups, "
                 f"or without entry and groups)")
        for n, r in enumerate(rows, 2):
            if r["file"] and r["file"].split("_")[0] != name[:-4]:
                fail(f"cup_formats/{name} line {n}: {r['file']} is a cup of another nation's file")
            out.append((f"cup_formats/{name} line {n}", r))
    if not out:
        fail(f"no rows in {SRC}")
    return out


def text():
    out = []
    seen = set()
    for where, r in read_files():
        if None in r.values() or None in r:
            fail(f"{where}: a row needs the columns of the first line, separated by tabs")
        if r["file"] not in CLASSES:
            fail(f"{where}: {r['file']!r} is not a cup class that the game wraps; the classes are "
                 f"{', '.join(sorted(CLASSES))} (add the wrap in season_kind_cups.c first)")
        if not r["season"].isdigit() or not FIRST <= int(r["season"]) <= LAST:
            fail(f"{where}: the season must be a start year from {FIRST} to {LAST}")
        if not r["rounds"].isdigit() or not 1 <= int(r["rounds"]) <= 32:
            fail(f"{where}: bad rounds {r['rounds']!r}")
        entry = []
        if r.get("entry", "-") != "-":
            if not r["entry"].strip() or not all(re.fullmatch(r"-?\d+", w) for w in r["entry"].split()):
                fail(f"{where}: entry must be - or numbers")
            entry = [int(w) for w in r["entry"].split()]
            if r["file"] not in ENGINE_COUNT:
                fail(f"{where}: the engine cannot build {r['file']}; the classes are {', '.join(sorted(ENGINE_COUNT))}")
        words = r["types"].split()
        if len(words) != int(r["rounds"]) or any(w not in WORDS for w in words):
            fail(f"{where}: types must be {r['rounds']} words of {' '.join(WORDS)}")
        try:
            specs = group_specs(r.get("groups", "-"), words.count("G"))
        except ValueError as e:
            fail(f"{where}: {e}")
        if entry:
            mapped = [WORDS[w] for w in words]
            why = phases(mapped, entry, specs) if "G" in mapped else engine_error(entry, int(r["rounds"]))
            if isinstance(why, str):
                fail(f"{where}: {why}")
            if entry[0] < 1:
                fail(f"{where}: the first word of an engine row must take clubs")
        elif "G" in words:
            fail(f"{where}: a group stage (G) needs an engine row (entry numbers)")
        who = r.get("who") or "-"
        if who != "-":
            why = who_error(who, entry) if entry and "G" not in words else "an entrant rule needs a knockout engine row"
            if why:
                fail(f"{where}: {why}")
        dates = r.get("dates") or "-"
        if dates != "-":
            w = [WORDS[t] for t in words]
            days = sum(1 for t in w if t != "G")
            if "G" in w:
                at = entry[0]
                carry, g = 0, 0
                for i, t in enumerate(w):
                    teams = (entry[i] if i and w[i - 1] == "G" else carry + entry[i])
                    if t == "G":
                        z = specs[g]
                        days += spec_days(z, spec_sizes(z, teams))
                        carry, g = 0, g + 1     # the first round after a G takes its entry alone
                    else:
                        carry = teams // 2
            if not entry or len(dates.split(" ")) != days or any(
                    not re.fullmatch(r"\d+/\d+(:\d+)?|\.", d[1:] if i == 0 and d[0] == "+" else d) for i, d in enumerate(dates.split(" "))):
                fail(f"{where}: dates must be {days} words D/M or D/M:S (the last may be .)")
        regions = r.get("regions") or "-"
        if regions != "-" and (not regions.isdigit() or not entry or "G" in words or not 0 < int(regions) < int(r["rounds"])):
            fail(f"{where}: regions must be - or the regional rounds of a knockout engine row")
        s = r["sentence"]
        if not s or not s.isascii() or any(c in s for c in '"\\<%') or len(s) > 200:
            fail(f"{where}: the sentence must be plain ASCII text of at most 200 characters without a quote, "
                 f"backslash, < or %")
        key = (r["file"], int(r["season"]))
        if key in seen:
            fail(f"{where}: a second row for {r['file']} in {r['season']}")
        seen.add(key)
        out.append((r["file"], int(r["season"]), int(r["rounds"]), "".join(WORDS[w] for w in words), entry, specs, s, who, dates, regions))
    out = [x[:6] + ("" if x[6] == "-" else x[6],) + x[7:] for x in out]     # "-": no news
    out.sort(key=lambda x: x[:2])
    lines = [
        "/* The round formats of the domestic cups by season (season_cups.h). Made by tools/seasons/make_cups_table.py",
        " * from tools/seasons/cup_formats/. Do not edit by hand: change the table and run the tool. */",
        '#include "season_cups.h"',
        "",
        "const SeasonCupRow season_cup_rows[] = {",
    ]
    for file, season, rounds, types, entry, specs, s, who, dates, regions in out:
        numbers = ", ".join(map(str, entry or [0]))
        groups = ", ".join(f"{{{g['g']}, {g['m']}, {g['p']}, {g['x']}, {g['pass']}" + "".join(f", {v}" for v in tail(g)) + "}" for g in specs) or "{0}"
        lines.append(f'    {{"{file}", {season}, {rounds}, "{types}", {{{numbers}}}, {{{groups}}}, "{s}"'
                     + (f', "{who}"' if who != "-" else ", 0")
                     + (f', "{dates}"' if dates != "-" else ", 0" if regions != "-" else "")
                     + (f", {regions}" if regions != "-" else "") + "},")
    lines += ["};", f"const int season_cup_row_count = {len(out)};", ""]
    return "\n".join(lines)


def main(argv):
    want = text()
    if "--check" in argv:
        have = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
        if have != want:
            print("season_cups_table.c is not the file that cup_formats/ gives: run make_cups_table.py")
            return 1
        print("season cups table matches cup_formats/")
        return 0
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(want)
    print("wrote " + OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
