#!/usr/bin/env python3
"""ctest state_audit: the audits of tests/audit/state_audit.py on small dumps that the test writes. Plays no game.

The fixtures: a load and a start-2025 phase of a made-up game with a division "Italian Serie A" of 4 clubs, a World Cup
history, a yearly league history and a few people. Each fault below is planted once, and the test checks that the
audit finds it with the right origin and finds nothing in a clean copy."""
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import state_audit as sa  # noqa: E402

CLUB_HEAD = "row\tid\tname\tnation_id\tnation\tdivision_id\tdivision\treputation"
STAFF_HEAD = ("row\tid\tfirst\tsecond\tcommon\tborn_year\tborn_day\tage_field\tage\tnation_id\tnation\tclub_id\tclub"
              "\tjob\tjoined_year\tjoined_day\tdata_end_year\tdata_end_day\tplayer\tkind\tcontract_club_id"
              "\tcontract_end_year\tcontract_end_day")
HIST_HEAD = "row\tkind\tcomp_id\tcomp\tyear\tfirst_id\tfirst\tsecond_id\tsecond\tthird_id\tthird\thost_id\thost"


def clubs(division_of, renumber=0, rename=None):
    """The game renumbers the clubs and renames the divisions at the start (state_audit.club_keys)."""
    rows = [CLUB_HEAD]
    for i, (cid, name) in enumerate([(1, "Inter"), (2, "Napoli"), (3, "Pisa"), (4, "Monza"), (5, "Sassuolo")]):
        div = division_of.get(cid, "")
        if div and rename:
            div = rename
        rows.append(f"{i}\t{cid + renumber}\t{name}\t7\tItaly\t{'10' if div else ''}\t{div}\t5000")
    return rows


def person(i, first, second, born_year, born_day, age, club, end_year, job=11, joined=2024, player=1):
    return (f"{i}\t{i}\t{first}\t{second}\t\t{born_year}\t{born_day}\t{age}\t{age}\t7\tItaly\t{1 if club else ''}\t"
            f"{'Inter' if club else ''}\t{job}\t{joined}\t180\t{end_year}\t150\t1\t0\t{1 if club else ''}\t"
            f"{end_year if club else ''}\t{150 if club else ''}").replace("\t150\t1\t0\t", f"\t150\t{player}\t0\t", 1)


def history(wc_years, league_years):
    rows = [HIST_HEAD]
    n = 0
    for y in wc_years:
        rows.append(f"{n}\tnation\t900\tFIFA World Cup\t{y}\t1\tBrazil\t2\tGermany\t\t\t\t")
        n += 1
    for y, w in league_years:
        rows.append(f"{n}\tclub\t50\tItalian Serie A\t{y}\t1\t{w}\t2\tNapoli\t\t\t\t")
        n += 1
    return rows


def phase(root, name, season, year, day, club_rows, staff_rows, hist_rows, done=True):
    d = os.path.join(root, name)
    os.makedirs(d)
    meta = ["key\tvalue", f"phase\t{name.split('-')[0]}", f"season\t{season}", "start_year\t2025",
            f"game_date\t{year}-07-15", f"game_day\t{day}", f"game_year\t{year}", "changing_rules\ton"]
    for fn, rows in (("meta.tsv", meta), ("clubs.tsv", club_rows), ("staff.tsv", staff_rows),
                     ("history.tsv", hist_rows)):
        with open(os.path.join(d, fn), "w", encoding="cp1252") as f:
            f.write("\n".join(rows) + "\n")
    if done:
        open(os.path.join(d, "done.txt"), "w").write("done\n")


LEAGUE = [(y, "Inter" if y % 2 else "Juventus") for y in range(2015, 2026)]
SERIE_A = {1: "Italian Serie A", 2: "Italian Serie A", 3: "Italian Serie A", 5: "Italian Serie A"}


def make(root, start_divs=SERIE_A, load_divs=SERIE_A, wc=(2010, 2014, 2018, 2022), load_wc=(1990, 1994, 1998, 2002),
         league=LEAGUE, staff=None):
    staff = staff or [person(1, "Lautaro", "Martinez", 1997, 210, 27, True, 2029),
                      person(2, "Old", "Keeper", 1980, 10, 45, True, 2027)]
    phase(root, "load", -1, 2001, 0, clubs(load_divs), [STAFF_HEAD] + staff, history(load_wc, league))
    phase(root, "start-2025", 2025, 2025, 195, clubs(start_divs, 100, "Serie A"), [STAFF_HEAD] + staff, history(wc, league))
    ref = os.path.join(root, "ref")
    os.makedirs(ref)
    with open(os.path.join(ref, "top_divisions.tsv"), "w") as f:
        f.write("season\tdivision\tclub_id\tclub\n")
        for cid, n in ((1, "Inter"), (2, "Napoli"), (3, "Pisa"), (5, "Sassuolo")):
            f.write(f"2025\tItalian Serie A\t{cid}\t{n}\n")
    with open(os.path.join(ref, "league_sizes.tsv"), "w") as f:
        f.write("season\tdivision\tclubs\n2025\tItalian Serie A\t4\n")
    return ref


def run(**kw):
    root = tempfile.mkdtemp(prefix="state-audit-test-")
    try:
        ref = make(root, **kw)
        f, _ = sa.audit_dump(root, {"reference": ref})
        return [(r["check"], r["origin"]) for r in f.rows], f
    finally:
        shutil.rmtree(root)


def expect(name, got, want):
    ok = sorted(got) == sorted(want)
    print(("PASS  " if ok else "FAIL  ") + f"{name}: {sorted(got)}" + ("" if ok else f", expected {sorted(want)}"))
    return ok


def main():
    ok = True
    got, _ = run()
    ok &= expect("clean", got, [])
    # Serie A: Monza in place of Pisa at the start, Pisa in Serie A at the load: the game moved it (code)
    got, _ = run(start_divs={1: "Italian Serie A", 2: "Italian Serie A", 4: "Italian Serie A", 5: "Italian Serie A"})
    ok &= expect("club moved by the game", got, [("missing-club", "code"), ("extra-club", "code")])
    # the same at the load too: the data holds it (data)
    wrong = {1: "Italian Serie A", 2: "Italian Serie A", 4: "Italian Serie A", 5: "Italian Serie A"}
    got, _ = run(start_divs=wrong, load_divs=wrong)
    ok &= expect("club wrong in the data", sorted(set(got)),
                 [("division-clubs", "data"), ("extra-club", "data"), ("missing-club", "data")])
    # a division of 3 clubs
    got, _ = run(start_divs={1: "Italian Serie A", 2: "Italian Serie A", 3: "Italian Serie A"},
                 load_divs={1: "Italian Serie A", 2: "Italian Serie A", 3: "Italian Serie A"})
    ok &= expect("division size", sorted(set(got)),
                 [("division-clubs", "data"), ("division-size", "data"), ("missing-club", "data")])
    # the World Cup two years late after the shift, in step at the load: code
    got, _ = run(wc=(2012, 2016, 2020, 2024))
    ok &= expect("world cup two years late", got, [("history-off-cycle", "code")] * 4)
    # one World Cup row off its cycle at the load too: data
    got, _ = run(wc=(2010, 2014, 2019, 2022), load_wc=(1990, 1994, 1999, 2002))
    ok &= expect("world cup row off in the data", sorted(got),
                 sorted([("history-off-cycle", "data")] * 2))
    # a league row a year late: 2020 twice, 2019 empty
    league = [(y, w) for y, w in LEAGUE if y != 2019] + [(2020, "Milan")]
    got, _ = run(league=league)
    ok &= expect("league row a year late", got, [("history-year-twice", "data"), ("history-year-twice", "-")])
    # a row after the season
    got, _ = run(league=LEAGUE + [(2027, "Roma")])
    ok &= expect("future row", got, [("history-future", "data")])
    # contracts and ages
    staff = [person(1, "Lautaro", "Martinez", 1997, 210, 27, True, 2024),          # ended 2024
             person(2, "Old", "Keeper", 1980, 10, 44, True, 2027),               # shows 44, is 45
             person(3, "Far", "Contract", 2000, 10, 25, True, 2040),             # 15 years
             person(4, "Kid", "Player", 2015, 10, 10, True, 2027),               # a player of 10
             person(5, "Late", "Joiner", 1995, 10, 30, True, 2027, joined=2026)]
    got, _ = run(staff=staff)
    ok &= expect("dates", sorted(c for c, _ in got),
                 sorted(["contract-ended", "age-shown", "contract-far", "player-age", "joined-later"]))
    # the year shift: 25 people move +24 from the load, one stays (the start shows him 24 years too old)
    root = tempfile.mkdtemp(prefix="state-audit-test-")
    try:
        ref = make(root)
        load = [STAFF_HEAD] + [person(i, f"P{i}", "X", 1975, 100, 26, True, 2027) for i in range(25)] + \
            [person(30, "Adriano", "Galliani", 1920, 211, 81, True, 2027, job=3, player=0)]
        start = [STAFF_HEAD] + [person(i, f"P{i}", "X", 1999, 100, 26, True, 2027) for i in range(25)] + \
            [person(30, "Adriano", "Galliani", 1920, 211, 104, True, 2027, job=3, player=0)]
        for name, rows in (("load", load), ("start-2025", start)):
            with open(os.path.join(root, name, "staff.tsv"), "w", encoding="cp1252") as fh:
                fh.write("\n".join(rows) + "\n")
        f, _ = sa.audit_dump(root, {"reference": ref})
        ok &= expect("birth shift outlier", sorted(r["check"] for r in f.rows),
                     ["birth-shift-outlier", "staff-age"])
    finally:
        shutil.rmtree(root)
    # the output lines
    root = tempfile.mkdtemp(prefix="state-audit-test-")
    try:
        ref = make(root, wc=(2012, 2016, 2020, 2024))
        f, notes = sa.audit_dump(root, {"reference": ref})
        sa.write(f, os.path.join(root, "a.md"), os.path.join(root, "c.txt"), "t", notes)
        lines = open(os.path.join(root, "c.txt")).read().splitlines()
        ok &= expect("check lines", [ln.split(": ")[1] for ln in lines], ["check failed"] * 4)
        ok &= expect("line form", [lines[0].startswith("recomp: check failed: state-history-off-cycle: start-2025: ")],
                     [True])
    finally:
        shutil.rmtree(root)
    print("PASS" if ok else "FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
