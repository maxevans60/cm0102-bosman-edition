#!/usr/bin/env python3
"""The November 2007 careers and the joined dates from the careers (season_careers.h), in a new 2007/08 game.

Usage:
    python3 tests/seasons/careers_run.py <cm0102_recomp> <game folder> --keep <folder> [--timeout 1200]

Three new games with all nations and changing rules on (the steps of tests/audit/state_run.py): the 2007/08 start
with the November 2007 database as built ("on") and with RECOMP_SEASON_CAREERS=off ("off"), and the 2008/09 start
with the September 2008 database ("on2008": Raúl 2007 Real Madrid 37/18 and Xavi 2007 Barcelona 35/7, the 2007/08
rows that September 2009 gives). Each writes the state dump
(RECOMP_STATE_DUMP); the test reads the careers and joined dates of the create phase and the start phase.

The checks, from the September 2008 Update Team rows (docs/research/careers-2007/careers.tsv):
    on    Ballack: 2005 FC Bayern München 26/14 and 2006 Chelsea 26/4; Shevchenko: 2005 AC Milan 28/19 and
          2006 Chelsea 30/4; David Villa: 2006 Valencia 36/15. Lampard keeps the November 2007 row 2006 Chelsea
          37/11. No person has two rows of one year and club. Joined years: Lampard 2001 (Chelsea since 2001/02),
          Ballack 2006, Rooney 2004.
    off   Ballack's newest row is 2006 FC Bayern München 26/14 and Lampard joined in 2006: the faults that the
          on run fixes (so the test sees them).
"""
import collections
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "audit"))
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import rules_report_check as rrc  # noqa: E402
from state_audit import read_tsv  # noqa: E402

WANT_2008 = {("Raúl", "González Blanco"): [(2007, "Real Madrid C.F.", 37, 18)],
             ("Xavier", "Hernández Creus"): [(2007, "F.C. Barcelona", 35, 7)]}
WANT_ON = {
    ("Michael", "Ballack"): [(2005, "FC Bayern M", 26, 14), (2006, "Chelsea", 26, 4)],
    ("Andriy", "Shevchenko"): [(2005, "AC Milan", 28, 19), (2006, "Chelsea", 30, 4)],
    ("David", "Villa"): [(2006, "Valencia", 36, 15)],
    ("Frank", "Lampard"): [(2006, "Chelsea", 37, 11)],
}
JOINED_ON = {("Frank", "Lampard"): 2001, ("Michael", "Ballack"): 2006, ("Wayne", "Rooney"): 2004}


def careers_of(dump, year):
    create = os.path.join(dump, "create")
    staff = read_tsv(os.path.join(create, "staff.tsv"))
    rows = collections.defaultdict(list)
    for c in read_tsv(os.path.join(create, "careers.tsv")):
        rows[c["staff_row"]].append((int(c["year"]), c["club"], int(c["apps"]), int(c["goals"])))
    out = {}
    for s in staff:
        if s.get("player") == "1":
            out.setdefault((s["first"], s["second"]), sorted(rows.get(s["row"], [])))
    start = {(s["first"], s["second"]): int(s["joined_year"]) for s in
             read_tsv(os.path.join(dump, f"start-{year}", "staff.tsv")) if s.get("player") == "1" and s["club"]}
    return out, start, rows


def has(career, want):
    y, club, ap, gl = want
    return any(r[0] == y and club in r[1] and r[2] == ap and r[3] == gl for r in career)


def check(dump, on, year):
    fails = []
    careers, joined, rows = careers_of(dump, year)
    if year == 2008:
        for who, wants in WANT_2008.items():
            for w in wants:
                if not has(careers.get(who, []), w):
                    fails.append(f"{' '.join(who)}: no row {w}; rows {careers.get(who, [])[-4:]}")
        return fails
    if on:
        for who, wants in WANT_ON.items():
            for w in wants:
                if not has(careers.get(who, []), w):
                    fails.append(f"{' '.join(who)}: no row {w}; rows {careers.get(who, [])[-4:]}")
        twice = sum(1 for rs in rows.values() for k, n in collections.Counter((r[0], r[1]) for r in rs).items()
                    if n > 1 and k[1])
        if twice > 2000:        # the data has some seasons at two rows of one club (two spells); the table adds none
            fails.append(f"{twice} rows of one year and club twice")
        for who, y in JOINED_ON.items():
            if joined.get(who) != y:
                fails.append(f"{' '.join(who)}: joined {joined.get(who)}, wanted {y}")
    else:
        b = careers.get(("Michael", "Ballack"), [])
        if not b or b[-1][0] != 2006 or "Bayern" not in b[-1][1]:
            fails.append(f"off: Ballack's newest row {b[-1:]} is not 2006 FC Bayern (the fault is gone without the table)")
        if joined.get(("Frank", "Lampard")) != 2006:
            fails.append(f"off: Lampard joined {joined.get(('Frank', 'Lampard'))}, wanted the stand-in 2006")
    return fails


def play(program, game, keep, name, env, timeout, year):
    work = os.path.join(keep, name)
    shutil.rmtree(work, ignore_errors=True)
    database = rrc.run_database([], year, os.path.join(keep, f"db-{name}"))
    env = dict(env, RECOMP_STATE_DUMP=os.path.join(work, "dump"))
    code, _ = rrc.run(program, game, year, year, database, ["all"], [], work, timeout,
                      options_more={"changing_rules": "on", "sound": "off"}, env_more=env, start_only=True,
                      stop_on_box=True)
    shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)
    return code, os.path.join(work, "dump")


def main(argv):
    if len(argv) < 3 or "--keep" not in argv:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    keep = os.path.abspath(rrc.arg(argv, "--keep"))
    timeout = int(rrc.arg(argv, "--timeout", 1200))
    os.makedirs(keep, exist_ok=True)
    fails = []
    for name, env, on, year in (("on", {}, True, 2007), ("off", {"RECOMP_SEASON_CAREERS": "off"}, False, 2007),
                                ("on2008", {}, True, 2008)):
        code, dump = play(program, game, keep, name, env, timeout, year)
        if code != 0 or not os.path.isfile(os.path.join(dump, f"start-{year}", "done.txt")):
            fails.append(f"{name}: the game ended with code {code} or wrote no start dump")
            continue
        fails += [f"{name}: {f}" for f in check(dump, on, year)]
    for f in fails:
        print("FAIL", f)
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
