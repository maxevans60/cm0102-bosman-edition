#!/usr/bin/env python3
"""Calendar-year leagues take their club count and their club list from one rules row at a start (fault F134, first
logged as F126; season_clubs_list_season in src/recomp_rt/win/season_clubs.c).

Usage:
    python3 tests/seasons/calendar_lists_run.py <cm0102_recomp> <game folder> [--years 2007,2008,2020]
        [--games 3] [--keep <folder>]

Each year is a start report alone (rules_report_check.py --run --start-only, all nations, changing rules off, the
season database of the year). The club moves count a division by the row of its edition (season_sizes_clubs and
season_league_edition_row: edition 2007 of the Allsvenskan plays row 2006, the real 2007, 14 clubs). Before the fix
they took the list of the season's row (row 2007, the real 2008, 16 clubs), so the division kept 14 of 16 listed
clubs: GIF Sundsvall and IFK Norrkoping stayed out, and the 14 were not the real 2007 clubs. The check
(rules_report_check.club_differences, list_season and CALENDAR_LIST_FILES) compares each listed division with the
list of its edition's row. The run fails on a club_list line of a calendar-year division (CALENDAR_LIST_FILES) that
names a listed club the database holds and the division lacks, a division_clubs line of such a division, a message
box or a run with no report (KNOWN: lines of another cause). Default years: 2007 (Sweden: count 14, season list
16), 2008 (Norway: 14 and 16) and 2020 (Japan: J1 18 and 20).
"""
import concurrent.futures
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rules_report_check as rrc  # noqa: E402

DIVISIONS = tuple(rrc.CALENDAR_LIST_FILES)
# Lines of another cause, the same before and after the fix: the 2008 MLS list names Chivas USA and Houston Dynamo,
# which the check finds in the September 2008 data and the game does not (the expected file of 2008 holds the line).
KNOWN = {(2008, "American Major League")}


def one(program, game, year, work):
    cmd = [sys.executable, "-I", os.path.join(HERE, "rules_report_check.py"), "--run", program, game, "--year",
           str(year), "--nations", "all", "--start-only", "--keep", work]
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    out = r.stdout
    # The run compares with an expected file of its name, which a start of all nations does not have: the check of the
    # report alone (no --expected) prints every difference.
    db = next((l.split(": ", 1)[1].strip() for l in out.splitlines() if l.startswith("database: ")), "")
    report = os.path.join(work, "report.tsv")
    if os.path.exists(report):
        data = db if db.startswith("/") else os.path.join(game, "Data")
        r2 = subprocess.run([sys.executable, "-I", os.path.join(HERE, "rules_report_check.py"), report, "--data", data,
                             "--start-only"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                            errors="replace")
        out += "\n--- check of the report alone ---\n" + r2.stdout
    with open(work + ".log", "w") as f:
        f.write(out)
    fails = []
    for line in out.splitlines():
        division = next((d for d in DIVISIONS if f"{d}:" in line), None)
        if not division or (year, division) in KNOWN:
            continue
        # A listed club that the database holds and the division lacks. "Others" alone are clubs in the place of
        # listed clubs that the database lacks (a stand-in), as in any other division.
        if "club_list" in line and "not in it: -;" not in line:
            fails.append(f"{year}: {line.strip()[:400]}")
        if "division_clubs" in line:
            fails.append(f"{year}: {line.strip()[:400]}")
        if "message box" in line or "the run wrote no report" in line or "the run ended with code" in line:
            fails.append(f"{year}: {line.strip()[:400]}")
    print(f"{year}: {len(fails)} faults (log {work}.log)")
    return fails


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    years = [int(y) for y in rrc.arg(argv, "--years", "2007,2008,2020").split(",")]
    games = int(rrc.arg(argv, "--games", "3"))
    keep = os.path.abspath(rrc.arg(argv, "--keep", None) or tempfile.mkdtemp(prefix="calendar-lists-"))
    os.makedirs(keep, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=games) as ex:
        results = list(ex.map(lambda y: one(program, game, y, os.path.join(keep, str(y))), years))
    fails = [f for r in results for f in r]
    for f in fails:
        print("FAIL  " + f)
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
