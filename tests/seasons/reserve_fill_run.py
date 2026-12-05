#!/usr/bin/env python3
"""Reserve fill run (0.8.0, H6a/H6b): the club moves never fill a top division with a reserve or youth side.

Usage:
    python3 tests/seasons/reserve_fill_run.py <cm0102_recomp> <game folder> [--database <folder>] [--keep <folder>]

The run takes a copy of the program and its seasons folder, and leaves the 2026/27 Serie A list out of
seasons/clubs.tsv. The October 2026 database holds 18 Serie A clubs, so the club moves (season_clubs.c, move_clubs)
fill two open places, as in a start with no list. It plays a 2026/27 start with Italy (rules_report_check.py --run
--start-only) and reads the clubs of Serie A at the start from the report. It fails (exit code 1) when Serie A does
not hold 20 clubs, or holds a club of the database's reserve division (the record "Reserve") or a club whose name
says it is a reserve side. Before the fix the two places went to Cosenza Primavera and Genoa Primavera (club records
of "Reserve"). About 1 minute.
"""
import os
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
DATABASE = "/Users/max/Projects/cm0102/test-fixtures/databases/October 2026/October 2026 Data Update"
SEASON, DIVISION = 2026, "Italian Serie A"


def arg(argv, name, default=None):
    return argv[argv.index(name) + 1] if name in argv else default


def records(path, size):
    data = open(path, "rb").read()
    return [data[i:i + size] for i in range(0, len(data) - size + 1, size)]


def name_of(rec):
    return rec[4:56].split(b"\0")[0].decode("latin-1")


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[0]), os.path.abspath(argv[1])
    database = arg(argv, "--database", DATABASE)
    if not os.path.exists(os.path.join(database, "club.dat")):
        print(f"SKIP: no database at {database}")
        return 77
    comps = {struct.unpack_from("<i", r, 0)[0]: name_of(r) for r in records(os.path.join(database, "club_comp.dat"), 107)}
    target = next(i for i, n in comps.items() if n == DIVISION)
    reserve_ids = {i for i, n in comps.items() if n.startswith("Reserve")}
    reserve = {name_of(r) for r in records(os.path.join(database, "club.dat"), 581)
               if struct.unpack_from("<i", r, 0x57)[0] in reserve_ids}
    work = os.path.abspath(arg(argv, "--keep") or tempfile.mkdtemp(prefix="cm0102-reserve-fill-"))
    os.makedirs(work, exist_ok=True)
    prog = os.path.join(work, os.path.basename(program))
    shutil.copy2(program, prog)
    seasons = os.path.join(work, "seasons")
    if os.path.exists(seasons):
        shutil.rmtree(seasons)
    shutil.copytree(os.path.join(os.path.dirname(program), "seasons"), seasons)
    path = os.path.join(seasons, "clubs.tsv")
    lines = open(path, "rb").read().split(b"\n")
    drop = f"{SEASON}\t{DIVISION}\t".encode()
    body = [l for l in lines[2:] if l and not l.startswith(drop)]
    head = lines[0].split(b"\t")
    head[2] = str(len(body)).encode()
    open(path, "wb").write(b"\n".join([b"\t".join(head), lines[1], *body]) + b"\n")
    print(f"reserve_fill_run: {len(lines) - 3 - len(body)} rows of the {SEASON} {DIVISION} list left out")
    run = os.path.join(work, "run")
    if os.path.exists(run):
        shutil.rmtree(run)
    subprocess.run([sys.executable, os.path.join(HERE, "rules_report_check.py"), "--run", prog, game, "--year",
                    str(SEASON), "--nations", "italy", "--database", database, "--start-only", "--keep", run],
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    report = os.path.join(run, "report.tsv")
    if not os.path.exists(report):
        print(f"FAIL  no report ({run})")
        return 1
    clubs = []
    for line in open(report, encoding="latin-1"):
        c = line.rstrip("\n").split("\t")
        if c[0] == "club" and c[2] == "start" and int(c[3]) == target:
            clubs.append(c[5])
    bad = [n for n in clubs if n in reserve]
    print(f"reserve_fill_run: {DIVISION} holds {len(clubs)} clubs at the {SEASON} start")
    fails = 0
    if len(clubs) != 20:
        print(f"FAIL  {DIVISION} holds {len(clubs)} clubs, not 20")
        fails += 1
    for n in bad:
        print(f"FAIL  {DIVISION} holds the reserve side {n!r}")
        fails += 1
    print("PASS" if not fails else f"FAILED: {fails}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
