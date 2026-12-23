#!/usr/bin/env python3
"""The game's C format checker against the build-time tool (Bosman Editor slice G4, spec acceptance: "the C checker and
the build-time tool agree on 50 planted bad rows").

Usage:
    python3 -I tests/seasons/format_check_agree.py <season_format_check_test> <rules.tsv> [--out <folder>]
        [--data <the Data folder of the game> [--program <cm0102_recomp>]]

The C side is the report of season_format_check_test --file (the code of the game's command line); the build-time side
is tools/seasons/make_format_table.py check_file. Both read the same format file at the same year.

- 50 planted bad rows, made from league rows of the rules table with a fixed seed, 5 of each kind:
    cap       more clubs than the league's class holds
    size      0 or 1 clubs
    tier      another tier, or the tier "cup"
    places    up and down more than the clubs
    ladder    fewer clubs than the last promotion play-off place
    unread    a play-off text that neither checker reads
    season    the shape texts (play-offs, split, real season, up and down texts) of another row of the same league,
              where the build-time tool gives them another shape key in the row's season
    not_held  a held league row given clubs not_held
    zones     a league of zones with other clubs
    split     a league with a split, with more clubs than its sections
  Each must be refused by both, each with the fault code of its kind (ladder: places, unread: text, season and
  not_held: shape).
- 20 edits that the game plays (a league of 2 to 4 clubs fewer, within its places), each passed by both.
- The control: each row that a plant was made from passes both.
- Each of the above also at a later year (1 to 6 seasons on): the row then counts before the year.
- Up and down texts of 25 control rows that name a play-off or no longer name one (the C checker reads these texts
  itself; they are not in its table's hash).
- 5 files with a bad count, and 5 with an id in two rows: refused by both with "file" (the reader's rules).
- 10 seasons of stages: a file with every league row of a competition and season (passed by both), and the same
  file with 1 club in its second row (refused by both with "size").
- Version 2 (Bosman Editor G5): 5 control rows with na in the four foreign player columns (passed by both); nation
  rows of 7 nations with foreign player values, each also before a later start year (passed by both); 4 match squad
  numbers of a kind that the nation's rule does not hold (refused with "kind"); a nation whose rules the game does not
  hold (refused with "nation"); and 10 forms the reader refuses (refused by both with "file" at the same line, one file with two faults and one with two ids twice among them).

- Version 3 (Bosman Editor G6-2): rows of created competitions (comp_file user_...). 27 planted rows without a database,
  each refused by both with its code (user, size, cap, or file for the reader's record and form rules), and good rows
  that both pass. With --data, tests/seasons/created_database.py writes a database with created records and their clubs
  into the work folder, and 10 more planted rows need it (name and record), each refused by both, with good rows that
  pass. The names that a record may not have are a fixed test list (names.txt); the game's own list is the club comp
  chain of set_key_ids and its built-in new competitions (season_formats_refuse_names), which --program checks: the
  game's command --check-formats --database refuses a needed name and a new competition's record name in lower case.

In every file the two code sets must be equal. The one known difference: for a league of 1 to 5 clubs the tool reads
an "either" play-off text with the row's clubs and also gives "shape" (docs/format-file.md). rows.tsv notes each.

The season and not_held plants and the zones, split and places plants read the facts that also make the C tables, so
they check the C code against the tool, not the tables against the research. The shipped rows passing the C checker
(season_format_file_check) is the check of the tables.

Exit 0 when they agree on every row, 1 when not, 2 on a usage fault. --out writes rows.tsv (each file, the expected
result, the codes of each side) and the files.
"""
import os
import re
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "seasons"))
import make_format_table as mft  # noqa: E402
import make_rules  # noqa: E402

SEED = 4
KIND_CODE = {"cap": "cap", "size": "size", "tier": "tier", "places": "places", "ladder": "places", "unread": "text",
             "season": "shape", "not_held": "shape", "zones": "zones", "split": "split", "file": "file",
             "v2-file": "file", "v2-nation": "nation", "v2-kind": "kind", "v3-user": "user", "v3-size": "size",
             "v3-cap": "cap", "v3-file": "file", "v3-name": "name", "v3-record": "record"}
V3_PLANTED = 27           # planted bad rows of version 3 without a database
V3_PLANTED_DB = 10        # and with one
TEST_NAMES = ["Scottish Premier League", "Conference League", "FIFA World Cup"]
PER_KIND = 5
GOOD = 20
STAGES = 10
TEXTS = 25


def arg(argv, name):
    if name in argv:
        k = argv.index(name)
        v = argv[k + 1]
        del argv[k:k + 2]
        return v
    return None


def raw_rows(path):
    """{id: the fields of its line} of the rules table file."""
    with open(path, encoding="utf-8", newline="") as f:
        lines = f.read().split("\n")
    cols = lines[1].rstrip("\r").split("\t")
    out = {}
    for ln in lines[2:]:
        if ln:
            cells = ln.rstrip("\r").split("\t")
            out[cells[0]] = dict(zip(cols, cells))
    return cols, out


def file_text(cols, *rows, columns35=False):
    """Version 1, or version 2 when a row holds the foreign player columns, or version 3 when a row holds record."""
    if any("record" in cells for cells in rows):
        cols = cols + mft.FOREIGN_COLUMNS + mft.USER_COLUMNS
        rows = [dict(dict(dict.fromkeys(mft.FOREIGN_COLUMNS, "na"), record="", form=""), **cells) for cells in rows]
        if columns35:                          # a row of 35 fields: the reader refuses the file
            rows = [dict(r) for r in rows]
            rows[0].pop("form")
            return (f"#bosman-formats\t3\t{len(rows)}\n" + "\t".join(cols) + "\n"
                    + "".join("\t".join(cells[c] for c in cols if c in cells) + "\n" for cells in rows))
        head = "#bosman-formats\t3"
    elif any(mft.FOREIGN_COLUMNS[0] in cells for cells in rows):
        cols = cols + mft.FOREIGN_COLUMNS
        rows = [dict(dict.fromkeys(mft.FOREIGN_COLUMNS, "na"), **cells) for cells in rows]
        head = "#bosman-formats\t2"
    else:
        head = "#bosman-formats\t1"
    return (f"{head}\t{len(rows)}\n" + "\t".join(cols) + "\n"
            + "".join("\t".join(cells[c] for c in cols) + "\n" for cells in rows))


def codes_agree(cc, pc, rows):
    """The two code sets are equal, or differ only by the one known difference: for a league of 1 to 5 clubs the tool
    reads an "either" play-off text with the row's clubs and also gives "shape" (docs/format-file.md)."""
    if cc is None:
        return False
    if cc == pc:
        return True
    small = any(r["clubs"].isdigit() and 1 <= int(r["clubs"]) <= 5 for r in rows)
    return small and set(cc) <= set(pc) and set(pc) - set(cc) == {"shape"}


def c_codes(tool, rules, path, year, db=None):
    extra = ["--database", db[0], "--names", db[1]] if db else []
    p = subprocess.run([tool, rules, "--file", path, "--year", str(year)] + extra, capture_output=True, text=True)
    lines = p.stdout.splitlines()
    if not lines or lines[0] != "#bosman-format-check\t1" or not lines[-1].startswith("result\t"):
        return None, p.stdout + p.stderr, None, None
    faults = [ln.split("\t", 4) for ln in lines if ln.startswith("fault\t")]
    codes = sorted({f[3] for f in faults})
    return (codes, "; ".join(f[-1] for f in faults), sorted({int(f[1]) for f in faults if f[3] == "file"}),
            sorted((int(f[1]), f[3]) for f in faults))


def py_codes(text, year, table, db=None):
    faults = mft.check_file(text, year, table, db=db)
    return (sorted({f[2] for f in faults}), "; ".join(f[3] for f in faults), sorted({f[0] for f in faults if f[2] == "file"}),
            sorted((f[0], f[2]) for f in faults))


def plants(rows, table, raw, rnd):
    """[(kind, base id, {column: value}, expected)]: expected "bad" or "good"."""
    facts = table.facts
    caps = mft.CAPS_OF()
    by_id = {r["id"]: r for r in rows}
    seasons = {}
    for r in rows:
        seasons.setdefault((r["comp_file"], r["season"]), []).append(r["id"])
    # League rows alone in their season, held, with a count: a one-row file of them is the whole season.
    alone = sorted(i for i, f in facts.items()
                   if len(seasons[(f["comp_file"], f["season"])]) == 1 and isinstance(by_id[i]["clubs"], int)
                   and by_id[i]["clubs"] >= 4 and isinstance(by_id[i]["tier"], int))
    out = []

    def pick(cond, n=PER_KIND):
        cand = [i for i in alone if cond(i)]
        rnd.shuffle(cand)
        return cand[:n]

    for i in pick(lambda i: caps.get(facts[i]["comp_file"], 0) > 0):
        out.append(("cap", i, {"clubs": str(caps[facts[i]["comp_file"]] + rnd.randint(1, 6))}, "bad"))
    for i in pick(lambda i: True):
        out.append(("size", i, {"clubs": str(rnd.randint(0, 1))}, "bad"))
    for k, i in enumerate(pick(lambda i: True)):
        t = by_id[i]["tier"]
        out.append(("tier", i, {"tier": "cup" if k % 2 else str(t + 1)}, "bad"))
    for i in pick(lambda i: not facts[i]["zones"]):
        c = by_id[i]["clubs"]
        out.append(("places", i, {"up": str(c // 2 + 1), "down": str(c // 2 + 1)}, "bad"))
    for i in pick(lambda i: facts[i]["up_last"] >= 3 and not facts[i]["zones"]
                  and (not caps.get(facts[i]["comp_file"]) or True)):
        out.append(("ladder", i, {"clubs": str(facts[i]["up_last"] - 1), "up": "0", "down": "0"}, "bad"))
    for i in pick(lambda i: True):
        out.append(("unread", i, {"playoffs": "text", "playoffs_text": f"the winner of a draw among the {rnd.choice(['odd', 'even'])} places plays the {rnd.randint(2, 9)}th of the tier above"}, "bad"))
    # Another season's shape texts, where the build-time tool gives them another shape in the row's season.
    texts = ("playoffs", "playoffs_text", "split", "split_text", "real_season", "up_text", "down_text")
    other = {}
    for j, f in facts.items():
        other.setdefault(f["comp_file"], []).append(j)

    def unlike(i):
        """The rows of the league whose shape texts give row i another shape key in its season."""
        f, y = facts[i]["comp_file"], facts[i]["season"]
        out = []
        for j in sorted(other[f]):
            moved = dict(by_id[i], **{c: by_id[j][c] for c in texts})
            k = table.row_key(moved, f, y)
            if k is not None and not mft.same(k, facts[i]["key"]):
                out.append(j)
        return out

    for i in pick(lambda i: bool(unlike(i))):
        j = rnd.choice(unlike(i))
        out.append(("season", i, {c: raw[j][c] for c in texts}, "bad"))
    for i in pick(lambda i: by_id[i]["clubs"] != "not_held" and by_id[i]["format"] != "not_held"):
        out.append(("not_held", i, {"clubs": "not_held"}, "bad"))
    for i in pick(lambda i: facts[i]["zones"] > 0):
        out.append(("zones", i, {"clubs": str(facts[i]["zones"] - 2)}, "bad"))
    for i in pick(lambda i: facts[i]["split"] > 0):
        out.append(("split", i, {"clubs": str(facts[i]["split"] + 2)}, "bad"))
    # Edits that play: 2 to 4 clubs fewer, as long as the places fit.
    for i in pick(lambda i: not facts[i]["zones"], len(alone)):
        if sum(1 for x in out if x[3] == "good") >= GOOD:
            break
        r = by_id[i]
        c = r["clubs"] - rnd.randint(2, 4)
        direct = sum(v for v in (r["up"], r["down"]) if isinstance(v, int))
        f = facts[i]
        if c >= 2 and direct <= c and f["up_last"] <= c and (not f["exact"] or direct + f["up_n"] + f["down_n"] <= c):
            out.append(("good", i, {"clubs": str(c)}, "good"))
    return out


def user_row(cols, rid, season, nation, key, tier, clubs, record, up="0", playoffs="none", split="none", form=""):
    """A row of a created competition of version 3 (comp_file user_...)."""
    cells = dict.fromkeys(cols, "")
    cells.update(id=rid, season=str(season), nation=nation, comp_file=key, comp="My Comp", tier=tier, name="My Comp",
                 clubs=clubs, up=up, down="0", subs_used="na", bench="na", playoffs=playoffs, split=split, format="na",
                 real_season=str(season), record=record, form=form)
    cells.update(dict.fromkeys(mft.FOREIGN_COLUMNS, "na"))
    return cells


def v3_runs(cols, raw, nation_rows, control, with_db):
    """The runs of version 3: (kind, base, rows, want, year, needs the database)."""
    Y = 2005
    U = lambda *a, **k: user_row(cols, *a, **k)  # noqa: E731
    cup = U("u-cup", Y, "Scotland", "user_highland_cup", "cup", "na", "Highland Cup", form="K 16")
    res = U("u-res", Y, "Scotland", "user_reserve", "5", "16", "Reserve League", form="m=2")
    runs = [("v3-good", "u-cup", [cup], "good", Y, False),
            # nations whose nation rules row has a comp_file of its own (spain_rules, usa_rules)
            ("v3-good", "u-cup", [dict(cup, nation="Spain")], "good", Y, False),
            ("v3-good", "u-res", [dict(res, nation="United States", tier="9")], "good", Y, False), ("v3-good", "u-res", [res], "good", Y, False),
            ("v3-good", "u-res", [dict(res, clubs="21")], "good", Y, False),
            ("v3-good", "u-res", [dict(res, clubs="not_held")], "good", Y, False),
            ("v3-good", "u-res", [res, U("u-2", Y + 1, "Scotland", "user_reserve", "6", "16", "Reserve League"),
                                  U("u-3", Y + 1, "Scotland", "user_two", "5", "2", "Twice")], "good", Y, False),
            ("v3-good", "u-res", [dict(res, season="2003", clubs="1"), dict(res, id="u-4", season="2004")], "good", Y,
             False),
            ("v3-good", control, [dict(raw[control], record="", form="")], "good", raw_season(raw, control), False),
            ("v3-good", "u-cup", [cup, res], "good", Y, True),
            ("v3-good", "u-res", [res, dict(res, id="u-5", season="2008", clubs="12")], "good", Y + 1, True)]
    bad = [
        ("v3-user", [dict(cup, comp_file="user_Highland")]), ("v3-user", [dict(cup, comp_file="user_")]),
        ("v3-user", [dict(cup, comp_file="user_" + "a" * 41)]), ("v3-user", [dict(cup, comp_file="user_x;sco_prm")]),
        ("v3-user", [dict(cup, nation="Atlantis")]), ("v3-user", [dict(cup, nation="UEFA")]),
        ("v3-user", [dict(res, nation="CONCACAF", tier="3")]), ("v3-user", [dict(res, tier="3")]),
        ("v3-user", [dict(cup, tier="super_cup")]),
        ("v3-user", [cup, dict(res, id="u-x", season=str(Y + 1), comp_file="user_highland_cup", record="Highland Cup")]),
        ("v3-user", [cup, dict(cup, id="u-x")]), ("v3-user", [dict(cup, record="")]),
        ("v3-user", [cup, dict(cup, id="u-x", season=str(Y + 2), record="Other Cup")]),
        ("v3-user", [dict(res, up="2")]), ("v3-user", [dict(res, playoffs="text")]),
        ("v3-user", [dict(res, split="see_format")]), ("v3-user", [dict(res, clubs="na")]),
        ("v3-user", [res, U("u-x", Y + 3, "Scotland", "user_two", "5", "2", "Twice")]),
        ("v3-user", [dict(cup, id=f"u-{k}", comp_file=f"user_cup{k}") for k in range(17)]),
        ("v3-size", [dict(res, clubs="1")]), ("v3-size", [dict(res, clubs="0")]),
        ("v3-cap", [dict(res, clubs="22")]), ("v3-cap", [dict(res, clubs="100")]),
        ("v3-file", [dict(raw[control], record="Premier League", form="")]),
        ("v3-file", [dict(raw[control], record="", form="m=2")]),
        ("v3-file", [dict(raw[nation_rows[("England", Y)]], **dict(dict.fromkeys(mft.FOREIGN_COLUMNS, "keep"),
                                                                     record="x", form=""))]),
        ("v3-file", [dict(cup)], "35"),
    ]
    bad_db = [
        ("v3-name", [dict(cup, record="scottish premier league")]), ("v3-name", [dict(cup, record="Conference League")]),
        ("v3-record", [dict(cup, record="No Cup")]), ("v3-record", [dict(res, nation="England", tier="6")]),
        ("v3-record", [dict(res, record="Twice", clubs="2")]),
        ("v3-record", [cup, dict(cup, id="u-x", comp_file="user_cup_two")]),
        ("v3-record", [dict(res, clubs="17")]),
        ("v3-record", [U("u-t", Y, "Scotland", "user_tagged", "5", "3", "Tagged League")]),
        ("v3-record", [res, dict(res, id="u-x", season=str(Y + 2), clubs="18")]),
        ("v3-record", [dict(res, nation="England", tier="6", record="Highland Cup")]),
    ]
    for item in bad:
        runs.append((item[0], item[1][0]["id"], item[1], "bad35" if len(item) > 2 else "bad", Y, False))
    for kind, rows in bad_db:
        if with_db:
            runs.append((kind, rows[0]["id"], rows, "bad", Y, True))
    return runs, len(bad), len(bad_db) if with_db else 0


def raw_season(raw, i):
    return int(raw[i]["season"])


def main(argv):
    out_dir = arg(argv, "--out")
    data_dir = arg(argv, "--data")
    program = arg(argv, "--program")
    if len(argv) != 3:
        print(__doc__)
        return 2
    tool, rules = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    rows = make_rules.read_rows()
    table = mft.Table(rows)
    facts = table.facts
    cols, raw = raw_rows(rules)
    rnd = random.Random(SEED)
    cases = plants(rows, table, raw, rnd)
    work = out_dir or os.path.join(os.path.dirname(rules), "format-agree")
    os.makedirs(work, exist_ok=True)
    by_id = {r["id"]: r for r in rows}
    report, bad = [], 0
    controls = sorted({c[1] for c in cases})
    # Each run: (kind, base id, the rows of the file, expected "bad", "good" or "same", year).
    runs = []
    for kind, base, change, want in [("control", i, {}, "good") for i in controls] + cases:
        cells = dict(raw[base])
        cells.update(change)            # the id stays the base row's: the tool reads some tables by id
        runs.append((kind, base, [cells], want, by_id[base]["season"]))
        # The same file at a later year: the file's row then counts before the year, against the structure row of a
        # later season. Both checkers must give the same codes.
        later = by_id[base]["season"] + rnd.randint(1, 6)
        if later <= make_rules.LAST_SEASON:
            runs.append((kind + "+later", base, [cells], "same", later))
    # Up and down texts that name a play-off, or no longer name one: not in the hash of the C checker, which reads
    # them itself (season_format_text_playoff). Both checkers must give the same codes.
    for i in sorted(controls)[:TEXTS]:
        for col, text in (("up_text", "the 3rd to the 6th play a play-off"), ("down_text", "the 17th plays a play-out"),
                          ("up_text", "2"), ("down_text", "3")):
            cells = dict(raw[i], **{col: text})
            runs.append((col, i, [cells], "same", by_id[i]["season"]))
    # Faults of the reader: a bad count and an id in two rows.
    for i in sorted(controls)[:5]:
        runs.append(("file", i, [dict(raw[i], clubs="x")], "bad", by_id[i]["season"]))
        runs.append(("file", i, [dict(raw[i]), dict(raw[i])], "bad", by_id[i]["season"]))
    # Seasons of stages: a file with every league row of one competition and season, each matched to the nth row.
    stage_seasons = {}
    for i, f in facts.items():
        stage_seasons.setdefault((f["comp_file"], f["season"]), []).append(i)
    multi = sorted((k, v) for k, v in stage_seasons.items()
                   if len(v) > 1 and all(isinstance(by_id[i]["clubs"], int) for i in v)
                   and len({r["id"] for r in rows if (r["comp_file"], r["season"]) == k}) == len(v))
    rnd.shuffle(multi)
    for (f, season), ids in multi[:STAGES]:
        ids = [r["id"] for r in rows if r["id"] in ids]     # in the table's order, which nth follows
        whole = [dict(raw[i]) for i in ids]
        runs.append(("stages", ids[0], whole, "good", season))
        hurt = [dict(c) for c in whole]
        hurt[1]["clubs"] = "1"
        runs.append(("stages-size", ids[1], hurt, "bad", season))
    # Version 2: competition rows with na, nation rows (G5).
    na4 = dict.fromkeys(mft.FOREIGN_COLUMNS, "na")
    for i in sorted(controls)[:5]:
        runs.append(("v2-control", i, [dict(raw[i], **na4)], "good", by_id[i]["season"]))
    # The kinds of the tool are those of the game (season_nation.c squad_kinds).
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src", "recomp_rt", "win",
                            "season_nation.c"), encoding="utf-8").read()
    kinds_c = dict(re.findall(r'\{"([^"]+)", SEASON_NATION_KIND_(NON_EU|FOREIGN)\}', src))
    kinds_py = dict([(n, "NON_EU") for n in mft.SQUAD_NON_EU] + [(n, "FOREIGN") for n in mft.SQUAD_FOREIGN])
    if not kinds_c or kinds_c != kinds_py:
        print(f"format_check_agree: the squad kinds differ: C {sorted(kinds_c.items())} tool {sorted(kinds_py.items())}")
        return 1
    nation_rows = {(r["nation"], r["season"]): r["id"] for r in rows
                   if r["comp_file"] == "na" and r["comp"] == mft.NATION_RULES}
    # (nation, the four values, expected): the match squad numbers must be of the kind the game's rule holds.
    nation_cases = [("England", ("2", "keep", "3", "none"), "good"), ("Germany", ("keep", "none", "0", "50"), "good"),
                    ("Italy", ("none", "none", "20", "keep"), "good"), ("Turkey", ("keep", "4", "none", "none"), "good"),
                    ("France", ("0", "keep", "keep", "keep"), "good"), ("Croatia", ("6", "none", "keep", "keep"), "good"),
                    ("Portugal", ("20", "keep", "none", "keep"), "good"),
                    ("England", ("keep", "3", "keep", "keep"), "kind"), ("Wales", ("2", "keep", "keep", "keep"), "kind"),
                    ("Finland", ("3", "keep", "keep", "keep"), "kind"), ("Italy", ("keep", "4", "keep", "keep"), "kind")]
    for k, (nation, values, want) in enumerate(nation_cases):
        year = 2003 + k
        if (nation, year) not in nation_rows:
            print(f"format_check_agree: no nation rules row of {nation} {year}")
            return 1
        i = nation_rows[(nation, year)]
        four = dict(zip(mft.FOREIGN_COLUMNS, values))
        if want == "good":
            runs.append(("v2-good", i, [dict(raw[i], **four)], "good", year))
            # The same row before a later start year: it counts from the year.
            runs.append(("v2-good+later", i, [dict(raw[i], **four)], "good", year + 3))
        else:
            runs.append(("v2-kind", i, [dict(raw[i], **four)], "bad", year))
    eng, keep4 = nation_rows[("England", 2005)], dict.fromkeys(mft.FOREIGN_COLUMNS, "keep")
    if ("World (FIFA)", 2005) in nation_rows:
        w = nation_rows[("World (FIFA)", 2005)]
        runs.append(("v2-nation", w, [dict(raw[w], **keep4)], "bad", 2005))
    league = sorted(controls)[0]
    for change, extra in [({"squad_non_eu": "21"}, None), ({"sign_foreign": "51"}, None), ({"squad_foreign": "na"}, None),
                          ({"sign_non_eu": "-1"}, None), ({"comp": "Regionalliga Nord"}, None), ({"nation": ""}, None),
                          ({}, "twice"), ({}, "league"), ({}, "twice+new"), ({}, "ids")]:
        cells = [dict(raw[eng], **dict(keep4, **change))]
        if extra in ("twice", "twice+new"):
            cells.append(dict(cells[0], id=eng + "-b"))
        if extra == "ids":                         # ids z, a, z, a: the first line whose id an earlier line holds
            one = dict(raw[league], **na4)
            cells = [dict(one, id=x) for x in ("z-g5", "a-g5", "z-g5", "a-g5")]
        if extra == "twice+new":                   # two faults: the second nation row, then a comp_file new row
            cells.append(dict(raw[league], **dict(na4, id=league + "-n", comp_file="new")))
        if extra == "league":                      # a competition row with a foreign player rule
            cells = [dict(raw[league], **dict(na4, squad_non_eu="3"))]
        runs.append(("v2-file", eng, cells, "bad", 2005))
    # A nation row in a file of version 1.
    runs.append(("v2-file", eng, [dict(raw[eng])], "bad", 2005))
    runs = [r + (False,) for r in runs]
    # Version 3 (G6-2): created competitions, with a database of their records when the game's data is given.
    db_args = db = None
    if data_dir:
        dbdir = os.path.join(work, "created-db")
        if os.path.isdir(dbdir):
            import shutil
            shutil.rmtree(dbdir)
        p = subprocess.run([sys.executable, "-I", os.path.join(HERE, "created_database.py"), data_dir, dbdir,
                            "--add", "Scotland|Reserve League|16", "--add", "Scotland|Highland Cup|0",
                            "--add", "Scotland|Twice|2", "--add", "Scotland|Twice|0",
                            "--add", "Scotland|Tagged League|3", "--tag", "Tagged League|12",
                            "--add", "England|Reserve League|0"], capture_output=True, text=True)
        if p.returncode:
            print(f"format_check_agree: created_database.py: {p.stdout}{p.stderr}")
            return 1
        names = os.path.join(work, "names.txt")
        with open(names, "w", encoding="utf-8") as f:
            f.write("".join(x + "\n" for x in TEST_NAMES))
        db_args = (dbdir, names)
        db = mft.read_database(dbdir)
        db["refused"] = [x.encode("cp1252") for x in TEST_NAMES]
    else:
        print("format_check_agree: no --data, so the 10 version 3 rows of name and record do not run")
    v3, v3_planted, v3_planted_db = v3_runs(cols, raw, nation_rows, league, db is not None)
    runs += v3
    for n, (kind, base, cells, want, year, use_db) in enumerate(runs):
        text = file_text(cols, *cells, columns35=want == "bad35")
        want = "bad" if want == "bad35" else want
        path = os.path.join(work, f"case-{n:03d}-{kind}.tsv")
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(text)
        cc, ct, cl, cpairs = c_codes(tool, rules, path, year, db_args if use_db else None)
        pc, pt, pl, ppairs = py_codes(text, year, table, db if use_db else None)
        # They agree when the code sets are equal (codes_agree), a planted row gets the code of its kind on both sides,
        # and a good row passes both.
        need = KIND_CODE.get(kind.split("+")[0], "size")
        # A file that the reader refuses: both refuse it at the same line.
        ok = codes_agree(cc, pc, cells) and cl == pl
        if want == "bad":
            ok = ok and need in cc and need in pc
        if kind.startswith("v3"):
            # Version 3: both give the same faults at the same lines, and a planted single row (line 3) gets its code
            # at its own line.
            ok = ok and cpairs == ppairs and (want != "bad" or len(cells) > 1 or (3, need) in cpairs)
            ok = ok and (want != "good" or (cc == [] and pc == []))
        elif want == "good":
            ok = ok and cc == [] and pc == []
        bad += not ok
        note = "" if cc == pc and cl == pl else "codes or lines differ"
        change = {k: v for k, v in cells[0].items() if base in raw and raw[base].get(k) != v} \
            if len(cells) == 1 else {"rows": len(cells)}
        report.append((n, kind, base, year, ";".join(f"{k}={str(v)[:40]}" for k, v in change.items()), want,
                       ",".join(cc) if cc else ("pass" if cc == [] else "?"), ",".join(pc) or "pass",
                       ("ok" if ok else "DIFFER") + (f" ({note})" if note else ""), ct[:200], pt[:200]))
        if not ok:
            print(f"DIFFER case {n} {kind} {base} {year} {change}: C {cc} ({ct[:160]}) tool {pc} ({pt[:160]})")
    kinds = {}
    for r in report:
        kinds.setdefault(r[1], [0, 0])
        kinds[r[1]][0] += 1
        kinds[r[1]][1] += r[8].startswith("ok")
    with open(os.path.join(work, "rows.tsv"), "w", encoding="utf-8") as f:
        f.write("case\tkind\tbase\tyear\tchange\twant\tc\ttool\tagree\tc_text\ttool_text\n")
        for r in report:
            f.write("\t".join(str(x).replace("\t", " ") for x in r) + "\n")
    planted = sum(1 for c in cases if c[3] == "bad")
    print("format_check_agree: " + ", ".join(f"{k} {v[1]}/{v[0]}" for k, v in kinds.items()))
    print(f"format_check_agree: {planted} planted bad rows, {len(cases) - planted} good edits, {len(controls)} controls,"
          f" each also at a later year, {len(multi[:STAGES])} seasons of stages: {len(runs)} files,"
          f" {'all agree' if not bad else f'{bad} differ'}")
    print(f"format_check_agree: version 3: {v3_planted} planted bad rows without a database, {v3_planted_db} with one")
    if planted != 50:
        print(f"format_check_agree: {planted} planted rows, want 50")
        return 1
    if v3_planted != V3_PLANTED or v3_planted_db != (V3_PLANTED_DB if data_dir else 0):
        print(f"format_check_agree: {v3_planted} and {v3_planted_db} planted version 3 rows, want {V3_PLANTED} and "
              f"{V3_PLANTED_DB if data_dir else 0}")
        return 1
    if program and data_dir:
        bad += command_check(program, rules, data_dir, db_args[0], cols, raw, work)
    elif program:
        print("format_check_agree: --program needs --data, so the command line check does not run")
    return 1 if bad else 0


def command_check(program, rules, data_dir, dbdir, cols, raw, work):
    """--program: the game's own command, cm0102_recomp --check-formats --database, with the game's real list of names
    (season_formats_refuse_names: the names of set_key_ids read from cm0102.exe, and the record names of its own new
    competitions). A needed name and the Conference League's record name in lower case are refused with "name" at their
    lines, a good created league passes, and a database folder that cannot be read ends with exit code 2."""
    game = os.path.dirname(os.path.abspath(data_dir))
    Y = 2005
    res = user_row(cols, "u-res", Y, "Scotland", "user_reserve", "5", "16", "Reserve League")
    runs = [("good", [res], 0, [], dbdir),
            ("names", [res, user_row(cols, "u-prm", Y, "Scotland", "user_prm", "cup", "na", "Scottish Premier Division"),
                       user_row(cols, "u-ecl", Y, "Scotland", "user_ecl", "cup", "na", "uefa europa conference league")],
             1, [(4, "name"), (5, "name")], dbdir),
            ("no-database", [res], 2, None, os.path.join(work, "no-such-folder"))]
    env = dict(os.environ, RECOMP_RULES_TABLE=rules)
    fails = 0
    for name, cells, want_exit, want, folder in runs:
        path = os.path.join(work, f"command-{name}.tsv")
        report = os.path.join(work, f"command-{name}-report.txt")
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(file_text(cols, *cells))
        p = subprocess.run([program, "--game", game, "--check-formats", path, "--year", str(Y), "--database", folder,
                            "--out", report], env=env, capture_output=True, text=True)
        with open(report, encoding="utf-8") as f:
            lines = f.read().splitlines()
        got = sorted((int(x.split("\t")[1]), x.split("\t")[3]) for x in lines if x.startswith("fault\t"))
        ok = p.returncode == want_exit and (want is None or [g for g in got if g[1] == "name"] == want)
        print(f"format_check_agree: command {name}: exit {p.returncode}, faults {got}: {'ok' if ok else 'FAIL'}")
        fails += not ok
    return fails


if __name__ == "__main__":
    sys.exit(main(sys.argv[:]))
