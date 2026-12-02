#!/usr/bin/env python3
"""Checks the real players list (issue 208, 0.8.0 slice 31). Needs no private data.

Usage: python3 -I tools/real_players/check_list.py [<list folder>] [--index <index folder>]

Plain: the shape of the files, the order, the doubles (strict, and loose on one birth date), the famous-name set, the birth dates, nations, clubs, CA, PA
and bytes. With --index (made by index.py, private): no player of the list is in the 3.9.68 data by name and birth
date, each birth date is a date of some database, and each club name is in the database.
Exit 1 with one line per fault.
"""
import argparse
import datetime
import difflib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(ROOT, "docs", "research", "real-players-0.8.0")
sys.path[:0] = [HERE, os.path.join(HERE, "..", "seasons", "own_db")]
from cmdb import norm  # noqa: E402
from people import PARTICLES, names_agree  # noqa: E402

# The famous-name set of the research: 18 newcomers. (a name of the list, birth date, nation, club, entry from, to)
FAMOUS = [
    ("Erling Haaland", "2000-07-21", "Norway", "Molde FK", 2016, 2017),
    ("Kylian Mbappé", "1998-12-20", "France", "AS Monaco", 2014, 2015),
    ("Harry Kane", "1993-07-28", "England", "Tottenham Hotspur", 2009, 2011),
    ("Lionel Messi", "1987-06-24", "Argentina", "F.C. Barcelona", 2003, 2005),
    ("Robert Lewandowski", "1988-08-21", "Poland", "KP Legia Warszawa", 2005, 2007),
    ("Mohamed Salah", "1992-06-15", "Egypt", "Arab Contractors SC", 2009, 2011),
    ("Kevin de Bruyne", "1991-06-28", "Belgium", "KRC Genk", 2008, 2009),
    ("Karim Benzema", "1987-12-19", "France", "Olympique Lyonnais", 2003, 2005),
    ("Neymar", "1992-02-05", "Brazil", "Santos Futebol Clube", 2008, 2009),
    ("Virgil van Dijk", "1991-07-08", "Holland", "FC Groningen", 2010, 2011),
    ("Son Heung-Min", "1992-07-08", "South Korea", "Hamburger SV", 2009, 2010),
    ("N'Golo Kanté", "1991-03-29", "France", "US Boulogne Côte d'Opale", 2011, 2012),
    ("Jude Bellingham", "2003-06-29", "England", "Birmingham City", 2019, 2019),
    ("Pedri", "2002-11-25", "Spain", "U.D. Las Palmas", 2019, 2019),
    ("Lamine Yamal", "2007-07-13", "Spain", "F.C. Barcelona", 2022, 2023),
    ("Jamal Musiala", "2003-02-26", "Germany", "FC Bayern München", 2019, 2020),
    ("Bukayo Saka", "2001-09-05", "England", "Arsenal", 2018, 2018),
    ("Vinicius Junior", "2000-07-12", "Brazil", "Clube de Regatas do Flamengo", 2016, 2017),
]
IN_2001 = ["Cristiano Ronaldo", "Luka Modrić", "Wayne Rooney", "Andrés Iniesta", "Dirk Kuyt", "Falcao", "Emmanuel Adebayor",
           "Maxi Pereira", "Marcos Angeleri", "Markus Rosenberg", "Mathieu Debuchy", "Nabil El Zhar", "Geoffrey Jourdren",
           "Benoît Costil", "Thomas Mangani", "Serge Gakpé", "Billy Jones"]
# Two persons with one birth date and a like name: twins first, then chance.
NOT_ONE = [("Fábio", "Rafael", "1990-07-09"), ("Lars Bender", "Sven Bender", "1989-04-27"),
           ("Aleksey Miranchuk", "Anton Miranchuk", "1995-10-17"), ("Jurrien Timber", "Quinten Timber", "2001-06-17"),
           ("Rafael", "Lucas Lima", "1990-07-09"), ("Gladstone", "Wagner", "1985-01-29"),
           ("Fernando Gago", "Augusto Fernández", "1986-04-10"), ("Santiago Ascacíbar", "Santiago Cáseres", "1997-02-25")]
COMMON_WORDS = {"junior", "silva", "santos"}
COLUMNS = ("id entry first second common born nation nation2 club club_nation entry_ca pa attr_ca max_ca "
           "positions attributes mental").split()


def read(folder, name, columns, faults):
    with open(os.path.join(folder, name), encoding="latin-1", newline="") as f:
        lines = f.read().split("\n")
    if lines[-1] != "":
        faults.append(f"{name}: no line end at the end")
    head = lines[0].split("\t")
    if head[1:2] != ["1"] or lines[1].split("\t") != columns or int(head[2]) != len(lines) - 3:
        faults.append(f"{name}: bad head lines or row count")
    rows = []
    for n, line in enumerate(lines[2:-1], 3):
        c = line.split("\t")
        if len(c) != len(columns):
            faults.append(f"{name} line {n}: {len(c)} columns")
        else:
            rows.append(dict(zip(columns, c)))
    return rows


def double(a, b):
    """Two rows of one person: names that agree, and birth dates up to 2 days apart."""
    days = abs((datetime.date.fromisoformat(a["born"]) - datetime.date.fromisoformat(b["born"])).days)
    same_first = norm(a["first"]).split()[:1] == norm(b["first"]).split()[:1]
    if days <= 2:
        kind = names_agree(a["first"], a["second"], a["common"], b["first"], b["second"], b["common"])
        return bool(kind) and (kind == "full" or a["nation"] == b["nation"])
    full = norm(a["first"] + " " + a["second"]) == norm(b["first"] + " " + b["second"])
    return full and same_first and a["nation"] == b["nation"] and days <= 400


def name_words(r):
    return {w for w in norm(" ".join((r["first"], r["second"], r["common"]))).split() if len(w) > 2} - PARTICLES - COMMON_WORDS


def like(a, b):
    """The loose rule: a nation in common and a name word that is the same or nearly so."""
    if not {a["nation"], a["nation2"]} & {b["nation"], b["nation2"]} - {""}:
        return False
    return any(x == y or len(x) > 3 and len(y) > 3 and difflib.SequenceMatcher(None, x, y).ratio() >= 0.75
               for x in name_words(a) for y in name_words(b))


def shown_as(r):
    return norm(r["common"]) or norm(r["first"] + " " + r["second"])


def check(rows, clubs, nations, faults):
    known = {}
    for c in clubs:
        k = (c["club"], c["club_nation"])
        if k in known:
            faults.append(f"club twice: {k}")
        known[k] = [x for x in c["other_names"].split("|") if x]
        for n in [c["club"]] + known[k]:
            if not 0 < len(n) <= 50:
                faults.append(f"club name length: {n!r}")
    last = None
    for i, r in enumerate(rows):
        who = f"{r['id']} {r['first']} {r['second']}"
        if r["id"] != str(i):
            faults.append(f"{who}: id is not the row")
        try:
            born = datetime.date.fromisoformat(r["born"])
            entry, ca, pa, attr_ca, best = (int(r[k]) for k in ("entry", "entry_ca", "pa", "attr_ca", "max_ca"))
            blobs = bytes.fromhex(r["positions"]), bytes.fromhex(r["attributes"]), bytes.fromhex(r["mental"])
        except ValueError as e:
            faults.append(f"{who}: {e}")
            continue
        if last and (entry, r["born"]) < last:
            faults.append(f"{who}: not in order")
        last = (entry, r["born"])
        if not 2002 <= entry <= 2026 or not 16 <= entry - born.year <= 30 or born.year < 1980:
            faults.append(f"{who}: entry {entry} at born {born}")
        if not 30 <= ca <= pa <= 200 or not 1 <= attr_ca <= 200 or not 1 <= best <= 200:
            faults.append(f"{who}: CA {ca}, PA {pa}, attribute CA {attr_ca}, max {best}")
        if best < 140 and entry < 2017:      # the PA rule is for players first seen from 2022 on
            faults.append(f"{who}: not in the rule")
        if [len(b) for b in blobs] != [12, 42, 8] or any(x > 20 for b in blobs for x in b):
            faults.append(f"{who}: bytes")
        elif max(blobs[0][:8]) < 10:
            faults.append(f"{who}: no position")
        if not r["second"] and not r["common"] or any(len(r[k]) > 50 for k in ("first", "second", "common")):
            faults.append(f"{who}: names")
        if not r["nation"] or r["nation"] == r["nation2"]:
            faults.append(f"{who}: nations {r['nation']!r} {r['nation2']!r}")
        if not r["club_nation"] or (r["club"], r["club_nation"]) not in known:
            faults.append(f"{who}: club {r['club']!r}")
    for k in sorted(set(known) - {(r["club"], r["club_nation"]) for r in rows}):
        faults.append(f"club of no player: {k}")
    for n in nations:
        if not n["nation"] or not n["other_name"]:
            faults.append(f"nations: {n}")
    by_day, by_name, seen = {}, {}, set()
    allowed = {(frozenset((norm(a), norm(b))), born) for a, b, born in NOT_ONE}
    for r in rows:
        by_day.setdefault(datetime.date.fromisoformat(r["born"]).toordinal(), []).append(r)
        by_name.setdefault(norm(r["first"] + " " + r["second"]), []).append(r)
    for r in rows:
        day = datetime.date.fromisoformat(r["born"]).toordinal()
        near = [x for d in range(day, day + 3) for x in by_day.get(d, ())] + by_name[norm(r["first"] + " " + r["second"])]
        for x in by_day[day]:
            pair = (frozenset((shown_as(r), shown_as(x))), r["born"])
            if int(x["id"]) > int(r["id"]) and like(r, x):
                if pair in allowed:
                    seen.add(pair)
                else:
                    faults.append(f"same birth date, like names: {r['id']} {r['first']} {r['second']} and {x['id']} {x['first']} {x['second']}")
        for x in near:
            if int(x["id"]) > int(r["id"]) and double(r, x):
                faults.append(f"double: {r['id']} {r['first']} {r['second']} {r['born']} and {x['id']} {x['first']} {x['second']} {x['born']}")
    for names, born in sorted(allowed - seen, key=str):
        faults.append(f"NOT_ONE has a pair that the list lacks: {sorted(names)} {born}")
    shown = {}
    for r in rows:
        for n in {norm(r["common"]), norm(r["first"] + " " + r["second"])} - {""}:
            shown.setdefault(n, []).append(r)
    for name, born, nation, club, lo, hi in FAMOUS:
        hit = [r for r in shown.get(norm(name), []) if r["born"] == born]
        if len(hit) != 1:
            faults.append(f"famous: {name} {born}: {len(hit)} times; {[(r['born'], r['common']) for r in shown.get(norm(name), [])]}")
        elif (hit[0]["nation"], hit[0]["club"]) != (nation, club) or not lo <= int(hit[0]["entry"]) <= hi:
            faults.append(f"famous: {name}: {hit[0]['nation']}, {hit[0]['club']}, {hit[0]['entry']}")
    for name in IN_2001:
        if norm(name) in shown:
            faults.append(f"in the 3.9.68 data already: {name}")


def check_index(rows, folder, faults):
    import pickle
    from people_index import day_of, to_date
    with open(os.path.join(folder, "rows.pkl"), "rb") as f:
        data = pickle.load(f)
    dates, base, longs = {}, set(), set()
    for d in data["dbs"]:
        for r in data["rows"][d["name"]]:
            if r[5] > 1900 and 0 <= r[4] <= 366:
                k = norm(r[1] + " " + r[2])
                for x in {to_date(day_of(d, r[4], r[5]), r[5]), to_date(r[4], r[5])}:
                    dates.setdefault(k, set()).add(x)
                    if d["name"] == "3.9.68":
                        base.add((k, x))
        longs.update((c[0], c[2]) for c in data["clubs"][d["name"]].values())
    for r in rows:
        k, born = norm(r["first"] + " " + r["second"]), datetime.date.fromisoformat(r["born"])
        if (k, born) in base:
            faults.append(f"index: {r['id']} {k} {born} is in 3.9.68")
        if not any(abs((x - born).days) <= 5 for x in dates.get(k, ())):
            faults.append(f"index: {r['id']} {k} {born} is in no database")
        if (r["club"], r["club_nation"]) not in longs:
            faults.append(f"index: {r['id']} {k}: no club {r['club']}")


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("folder", nargs="?", default=OUT)
    ap.add_argument("--index")
    a = ap.parse_args(argv)
    faults = []
    rows = read(a.folder, "real_players.tsv", COLUMNS, faults)
    clubs = read(a.folder, "real_player_clubs.tsv", ["club", "club_nation", "other_names"], faults)
    nations = read(a.folder, "real_player_nations.tsv", ["nation", "other_name"], faults)
    check(rows, clubs, nations, faults)
    if a.index:
        check_index(rows, a.index, faults)
    for f in faults:
        print(f)
    print(f"{len(rows)} players, {len(clubs)} clubs, {len(faults)} faults")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
