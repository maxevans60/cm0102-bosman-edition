#!/usr/bin/env python3
"""Scouting with no club (0.8.13): the original's get_scout_request_status 0x7f8ff0 stops with the box
"scout_manager.cpp 1643" for a manager with no club, so Scout Squad and Scout These must not be offered to him.

Usage:
    python3 tests/smoke/no_club_scout_run.py <cm0102_recomp> <game folder> [--keep <folder>]

Runs, classic, at most two games at a time:
    new       a new game up to Arsenal's squad before Take Control: a click where Scout Squad was, then a right-click
              on a player and "Shortlist group A" in his Action menu
    resigned  from start.sav (the fixtures): Resign from Club, then the Player & Staff Search, a click where Scout These
              was, then a right-click on a player
    with-club from start.sav: the Player & Staff Search, a click on Scout These
Checks: no run shows a message box, and each run reaches its last dump. The dumps go to --keep: with-club.png must
show Scout These as "Asked: n", resigned-search.png no button.
"""
import concurrent.futures
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402

# A new game up to the squad of the club picked on Select Team (Arsenal), then the clicks.
NEW = smoke_run.STEPS[:smoke_run.STEPS.index("wait screen:0x454900") + 1] + [
    "2000 click 735 53", "4000 dump {d}/new-club.bmp", "5000 rclick 545 208", "8000 dump {d}/new-menu.bmp",
    "9000 click 700 141", "12000 dump {d}/new-group.bmp", "13000 quit"]
RESIGNED = ["1000 click 45 165", "3000 click 155 240", "7000 click 705 572", "12000 click 45 165",
            "15000 click 165 177", "wait screen:0x808690", "3000 click 485 134", "6000 dump {d}/resigned-search.bmp",
            "7000 rclick 250 269", "10000 dump {d}/resigned-menu.bmp", "11000 quit"]
WITH_CLUB = ["1000 click 45 165", "4000 click 190 302", "wait screen:0x808690", "3000 click 485 134",
             "6000 dump {d}/with-club.bmp", "7000 quit"]
RUNS = {"new": (NEW, "new-group"), "resigned": (RESIGNED, "resigned-menu"), "with-club": (WITH_CLUB, "with-club")}


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    keep = argv[argv.index("--keep") + 1] if "--keep" in argv else None
    with tempfile.TemporaryDirectory(prefix="cm0102-no-club-") as work:
        def run(name):
            steps, _ = RUNS[name]
            out = os.path.join(work, name)
            user = os.path.join(out, "user")
            os.makedirs(user)
            fixtures.write_settings(user, "classic", [("full_player_search", "on")] if name == "resigned" else [])
            if name != "new":
                shutil.copy(os.path.join(fixtures.DEFAULT_DIR, "start.sav"), user)
                steps = fixtures.LOAD_STEPS + steps
            steps = [s.format(d=out) for s in steps]
            r, _ = fixtures.run(program, game, "classic", user, steps, {"RECOMP_SCREEN_LOG": "1"}, 600)
            return out, r

        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            results = dict(zip(RUNS, pool.map(run, RUNS)))
        failed = 0
        for name, (out, r) in results.items():
            boxes = [line for line in r.stderr.splitlines() if "message box from" in line]
            last = os.path.join(out, RUNS[name][1] + ".bmp")
            if boxes or r.returncode or not os.path.exists(last):
                print(f"FAIL  {name}: exit {r.returncode}, last dump {os.path.exists(last)}, {boxes[:2]}")
                failed += 1
            else:
                print(f"ok    {name}: no message box")
            if keep:
                os.makedirs(keep, exist_ok=True)
                for f in os.listdir(out):
                    if f.endswith(".bmp"):
                        shutil.copy(os.path.join(out, f), keep)
                open(os.path.join(keep, name + ".log"), "w").write(r.stderr)
        print("FAIL" if failed else "PASS")
        return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
