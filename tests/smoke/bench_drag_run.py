#!/usr/bin/env python3
"""Drag and drop with the bench of 15 onto rows 20..25 of the tactics screen (docs/specs/2026-12-13-bench-15-spec.md).

Usage: python3 tests/smoke/bench_drag_run.py <cm0102_recomp> <game folder> <out folder> [--dir <fixtures folder>]

- on: loads prematch15.sav (fixtures.py make-prematch --set bench_size=15 --out prematch15.sav: a new game made
  with bench_size = 15, saved on the morning of Arsenal v W.B.A., 18.8.01, whose fixture names 15) with
  bench_size = 9. The fixture's stored bench should still be used. On the squad screen it changes two named substitutes and drags one bench box onto
  another (a swap), gives the two unnumbered players numbers (Auto, Submit), checks that "Proceed to the match?"
  has no warning, opens Arsenal Tactics in the match (26 rows) and drags row 26 (substitute 15) onto Edu (row 11).
- off: loads prematch.sav with no bench option or switch, names a bench of 9 and drags row 20 (substitute 9) onto
  Edu: the control.
Both play the match to the end (5-fulltime.bmp). A run passes when its tactics list has the rows its drag needs
(the log of RECOMP_BENCH_RECORD_LOG, on only), the substitution box came (0x591b70), the match reached full time
and its stderr has no "message box from" line. Dumps and stderr stay in <out folder>/<run>, with a .png of each dump.
"""
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402

# on: the squad screen of prematch15.sav (Saturday 18.8.01 AM, before Arsenal v W.B.A., whose fixture names 15):
# the assistant picks the team and names all 15 substitutes. The filter shows the available reserves (rows as dumped
# on 2026-11-27). A click on a named box frees its place, a click on an empty box takes the first free place: Upson
# (SB10) and Volz (SB14) out, then Volz in at SB10 and Upson at SB14. A reserve with no squad number would stop the
# league match at the squad numbers screen. Taylor's box (SB1) dragged onto Garry's (SB13)
# swaps two named substitutes. All on the squad screen of the match: the save comes from a holiday with a month of
# unread news, and Continue Game shows the next unread item first (about 51 of them). So the run presses Space 60
# times with short soft waits (RECOMP_SCRIPT_SOFT_WAIT=1, this run only): the presses read the news, show the
# day's fixtures, the squad screen of the match and "Proceed to the match?", where a Space does nothing. No there
# goes back to the squad screen of the match.
TO_MATCH_DAY = ["wait continue 3000", "300 press space"] * 60 + [
    "wait screen:0x7260f0",                 # Proceed to the match?
    "1000 click 358 573",                   # No
    "wait screen:0x454900",                 # the squad screen of the match
]
NAME_15 = [
    "1500 click 592 135",                   # Assistant
    "wait popup",
    "1000 click 545 159 | 928 205",         # Pick best team
    "3000 click 717 135",                   # Filter
    "wait popup",
    "1000 click 744 406",                   # Include Reserves
    "2500 click 717 135",
    "wait popup",
    "1000 click 744 327",                   # Available Only
    "2500 dump {d}/0-picked.bmp",
    "3500 click 455 438",                   # Upson out of SB10
    "4500 click 455 369",                   # Volz out of SB14
    "5500 click 455 369",                   # Volz into SB10 (the first free place)
    "6500 click 455 438",                   # Upson into SB14
    "8000 dump {d}/1-squad-named.bmp",
    "8500 down 128 277",                    # Taylor's box (SB1)
    "8800 move 250 285",
    "9100 move 400 295",
    "9400 move 455 300",
    "9700 up 455 300",                      # onto Garry's box (SB13): the two swap their bench places
    "11000 dump {d}/2-squad-swap.bmp",
    "wait continue",
    "1500 press space",                     # Continue Game
    "wait screen:0x475520",                 # squad numbers: the assistant named Taylor and Noble, who have none
    "1000 dump {d}/2a-numbers.bmp",
    "1500 click 592 154",                   # Auto
    "3000 click 705 573",                   # Submit
    "5000 click 705 573",                   # Submit new squad number changes? Yes
]
# off: the squad screen of 20.7.01 in prematch.sav (the match check's steps to it): the filter and four selection
# boxes fill the bench of 9 (Holloway, Shaaban, Chilvers, Hoyte).
NAME_9 = [
    "1500 click 717 135",                   # Filter
    "wait popup",
    "1000 click 744 406",                   # Include Reserves
    "2500 click 717 135",
    "wait popup",
    "1000 click 744 327",                   # Available Only
    "2500 click 128 231",
    "3500 click 128 254",
    "4500 click 128 300",
    "5500 click 128 323",
    "7000 dump {d}/1-squad.bmp",
    "wait continue",
    "500 press space",
]
TO_MATCH = [
    "wait screen:0x7260f0",
    "1000 dump {d}/2b-proceed.bmp",
    "1500 click 705 573",                   # Proceed to the match? Yes
    "wait match",
    "1000 click 45 254",                    # Commentary Speed
    "wait popup",
    smoke_run.SPEED_CLICKS["very-fast"],    # Very Fast (Faster and Fastest above it)
    "wait label:Kick Off",
    "1000 click 45 120",                    # Kick Off Match
    "4000 click 45 210",                    # Arsenal Tactics
    "wait screen:0x899ea0",
    "2000 dump {d}/3-tactics.bmp",
]
# The tactics list: rect 145..545 (800x600). With 20 rows and no heading a row is 19.3 pixels from y 152; with
# 26 rows and the heading row a row is 14.8 pixels from y 145 (bench_ui.py).
ROW_20 = lambda r: 162 + (r - 1) * 193 // 10      # noqa: E731
ROW_26 = lambda r: 145 + r * 148 // 10 + 7        # noqa: E731


def drag(y_from, y_to):
    return [f"2500 down 123 {y_from}", f"2800 move 123 {(y_from + y_to) // 2}", f"3100 move 123 {y_to + 5}",
            f"3400 move 123 {y_to}", f"3700 up 123 {y_to}", "5000 dump {d}/3b-dragged.bmp", "5500 click 705 573"]


AFTER = [
    "wait screen:0x591b70",                 # Please Confirm: the substitution
    "1000 dump {d}/4-confirm.bmp",
    "1500 click 705 573",                   # Yes
    "wait label:Resume",
    "1000 click 45 120",
    "2500 dump {d}/4b-commentary.bmp",      # the match goes on: the commentary of the substitution
    "wait label:Re-start 600000",           # half time
    "1000 click 45 120",
    "wait label:Continue 600000",           # full time
    "1000 dump {d}/5-fulltime.bmp",
    "1500 click 359 97",                    # Match Stats: the substitutions used
    "3000 dump {d}/6-stats.bmp",
    "4000 click 45 120",
    "5000 quit",
]
RUNS = {     # name: (save, settings, environment, steps to the squad screen, squad steps, drag, rows the drag needs)
    "on": ("prematch15.sav", {"bench_size": "9"}, {"RECOMP_SCRIPT_SOFT_WAIT": "1", "RECOMP_BENCH_RECORD_LOG": "1"},
           TO_MATCH_DAY, NAME_15, drag(ROW_26(26), ROW_26(11)), 26),
    "off": ("prematch.sav", {}, {}, smoke_run.MATCH_STEPS[:smoke_run.MATCH_STEPS.index("wait screen:0x454900") + 1],
            NAME_9, drag(ROW_20(20), ROW_20(11)), 20),
}


def play(program, game, folder, out, name):
    save_name, options, env_extra, pre, squad, tactics, need = RUNS[name]
    save = os.path.join(folder, save_name)
    run = os.path.join(out, name)
    shutil.rmtree(run, ignore_errors=True)
    user, home, shots = (os.path.join(run, d) for d in ("user", "home", "shots"))
    for d in (user, home, shots):
        os.makedirs(d)
    shutil.copyfile(save, os.path.join(user, save_name))
    fixtures.write_settings(user, "widescreen", list(options.items()))
    to_match = TO_MATCH
    if save_name == "prematch15.sav":       # Arsenal play at home: their tactics are the first of the two buttons
        to_match = [t.replace("4000 click 45 210", "4000 click 45 165") for t in TO_MATCH]
        to_match[to_match.index(smoke_run.SPEED_CLICKS["very-fast"])] = smoke_run.SPEED_CLICKS["fastest"]
        ratings_step = to_match.index("wait label:Kick Off") + 1
        to_match[ratings_step:ratings_step] = [
            "200 click 307 527 | 492 704",   # Player Ratings
            "700 dump {d}/2c-ratings.bmp",
        ]
    steps = smoke_run.without_intro_click(smoke_run.load_steps(fixtures)) + pre + squad + to_match + tactics + AFTER
    env = dict(os.environ, HOME=home, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", RECOMP_NO_BOX="1",
               RECOMP_SCREEN_LOG="1", RECOMP_USER_DIR=user, RECOMP_FIXED_CLOCK="1",
               RECOMP_SCRIPT="; ".join(smoke_run.scaled_steps("widescreen", shots, steps)))
    for key in ("RECOMP_TEST_BENCH_LAYOUT", "RECOMP_TEST_BENCH_UI_NAMED", "RECOMP_TEST_FIXTURE_BENCH"):
        env.pop(key, None)
    env.update(env_extra)
    log = os.path.join(run, "stderr.txt")
    with open(log, "wb") as f:
        try:
            r = subprocess.run([program, "--game", game, "-seed", "1"], env=env, stdout=subprocess.DEVNULL,
                               stderr=f, timeout=900)
            code = r.returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
    with open(log, encoding="latin-1") as f:
        err = f.read()
    for f in sorted(os.listdir(shots)):
        if f.endswith(".bmp") and shutil.which("sips"):
            subprocess.run(["sips", "-s", "format", "png", os.path.join(shots, f), "--out",
                            os.path.join(shots, f[:-4] + ".png")], capture_output=True)
    rows = [int(n) for n in re.findall(r"bench ui: tactics rows (\d+)", err)]
    reached = [ln.split("reached ")[1].split(" after")[0] for ln in err.splitlines() if "script reached" in ln]
    checks = {
        "tactics rows": (max(rows) if rows else 20) >= need,
        "substitution box": "screen:0x591b70" in reached,
        "full time": "label:Continue" in reached,
        "no message box": "message box from" not in err,
        "exit 0": code == 0,
    }
    if name == "on":
        checks["layouts activated by the save"] = "bench of 15 on (saved game)" in err
        checks["live Player Ratings refresh"] = "rebuilding Player Ratings after a roster change" in err
    timed = [ln[:160] for ln in err.splitlines() if "timed out" in ln]
    return name, checks, rows, timed, shots


def main(argv):
    if len(argv) < 4:
        print(__doc__)
        return 2
    program, game, out = (os.path.abspath(a) for a in argv[1:4])
    folder = argv[argv.index("--dir") + 1] if "--dir" in argv else fixtures.DEFAULT_DIR
    for save_name in ("prematch.sav", "prematch15.sav"):
        if not os.path.exists(os.path.join(folder, save_name)):
            print(f"FAIL: no saved test game {os.path.join(folder, save_name)} (tests/fixtures/fixtures.py "
                  "make-prematch, with --set bench_size=15 --out prematch15.sav for the second)")
            return 1
    os.makedirs(out, exist_ok=True)
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        for name, checks, rows, timed, shots in pool.map(lambda n: play(program, game, folder, out, n), RUNS):
            bad = [k for k, ok in checks.items() if not ok]
            failed += bool(bad)
            print(f"{'ok  ' if not bad else 'FAIL'} {name}: tactics rows logged {rows or 'none'}, "
                  f"failed {bad or 'nothing'}; dumps in {shots}")
            for line in timed:
                print(f"      {line}")
    print("PASS" if not failed else "FAIL")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
