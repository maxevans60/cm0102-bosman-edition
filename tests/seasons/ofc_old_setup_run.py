#!/usr/bin/env python3
"""The OFC Nations Cup of 2008 set up by a build before 0.7.0 and drawn by a later build (the forum save of 19 June 2008).

Usage:
    python3 tests/seasons/ofc_old_setup_run.py <cm0102_recomp> <game folder> --keep <folder> --database <Summer 2006>
        [--nations England,Italy] [--seed 1] [--save <save of the fault>]

The fault: a build before 0.7.0 set up the 2008 edition as the original's two groups of 3 (+0x2c 2, the draw on
8 March 2008). From 0.7.0 the draw took one group of 4 by the rules table alone, so group B (stage[0]) was never
built, and the day after group A's table was complete (20 June 2008) League::update_for_date 0x6847c0 called the
empty stage: "call to 0, which is not a recompiled function (from 0x6848fb)" (season_intl_ofc.c, one_staged).

The legs (soak_run.py's leg functions, Tier A, seed 1, changing rules on):
    1. new: a new 2006/07 game with RECOMP_TEST_OFC_OLD_SETUP=1 (the set-up of a build before 0.7.0), saved at the
       first human turn 781 game days after its first (testrun.c's count: day 195 of 2006 to day 244 of 2008, 1
       September). The draw must take the original's six (no "one group of 4" line).
    2. save (with --save, first): the save of the fault (made off holiday: the steps wait for Continue and go on
       holiday), loaded and played 75 game days, to early September 2008. The load must turn the class into the
       edition of one group (its log line).
The checks of each leg: the program ends with code 0, shows no message box and no call to a missing function, and
saves on or after day 244 of 2008 (1 September).
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import soak_run  # noqa: E402

NEW_DAYS = 781
SAVE_DAYS = 75
PASS_DAY = 244               # 1 September 2008 (day 0 is 1 January; 2008 is a leap year)
TURN = re.compile(r"recomp: game date (\d+)/(\d+) at a human turn")
SAVED = re.compile(r"recomp: saved .* after (\d+) game days")
SWITCH = "the OFC Nations Cup of one group is set up as before 0.7.0"
ONE_GROUP = "oceania_nations 2008: one group of 4"
REPAIR = "oceania_nations 2008: a group of 4 drawn on the set-up of two groups of 3"
CRASH = "which is not a recompiled function"
HOLIDAY_CLICK = "1000 click 150 406"


def save_leg(o, work, save, days):
    """soak_run.load_leg for a save made off holiday: the load waits for the Continue button, then the smoke run's
    Go on Holiday steps (smoke_run.STEPS after its first news) with the click of this save's menu."""
    import fixtures
    smoke = soak_run.smoke_run
    user, home, shots = soak_run.folders(work)
    soak_run.settings(user, o["rules"], o["database"])
    import shutil
    shutil.copyfile(save, os.path.join(user, "soak.sav"))
    load = [s if s != "wait first-news" else "wait continue" for s in fixtures.LOAD_STEPS]
    holiday = smoke.STEPS[smoke.STEPS.index("wait first-news") + 1:]
    holiday = [s for s in holiday if "dump" not in s and "quit" not in s]
    # The menu of this save has a second squad row (Werder Bremen (A) Squad), so Go on Holiday is one row higher
    # (150 406) and the smoke run's 150 427 is Holiday until next match, which ends before the first friendly.
    holiday = [HOLIDAY_CLICK if s.startswith("1000 click 150 427") else s for s in holiday]
    steps = smoke.without_intro_click(load) + holiday + [f"{o['timeout'] * 1000} quit"]
    env = soak_run.leg_env(o["program"], o["game"], user, home, shots, steps, o["last"], os.path.join(work, "report.tsv"),
                           {"RECOMP_SAVE_AFTER_DAYS": str(days)})
    return soak_run.play([o["program"], "--game", o["game"], "-seed", str(o["seed"])], env,
                         os.path.join(work, "stderr.txt"), o["timeout"])


def check(work, result, need=(), refuse=()):
    code, _, box = result
    fails = []
    if box:
        fails.append(f"box: {box}")
    elif code != 0:
        fails.append(f"exit {code}")
    if not os.path.exists(os.path.join(work, "user", soak_run.smoke_run.SAVE_NAME)):
        fails.append("no save")
    with open(os.path.join(work, "stderr.txt"), encoding="latin-1") as f:
        log = f.read()
    for line in log.splitlines():
        if CRASH in line:
            fails.append(line.strip())
    # The save day: the first turn plus the days of the "saved" line, in testrun.c's count (year * 366 + day). The
    # log holds one turn in 7 days, so the last logged turn can come before the save.
    turns = [(int(y), int(d)) for d, y in TURN.findall(log)]
    saved = SAVED.search(log)
    at = turns[0][0] * 366 + turns[0][1] + int(saved.group(1)) if turns and saved else None
    if at is None or at < 2008 * 366 + PASS_DAY:
        fails.append(f"no save on or after day {PASS_DAY} of 2008 (saved on {divmod(at, 366) if at else None})")
    fails += [f"no line \"{n}\"" for n in need if n not in log]
    fails += [f"a line \"{r}\"" for r in refuse if r in log]
    return fails


def main(argv):
    if len(argv) < 3 or "--keep" not in argv or "--database" not in argv:
        print(__doc__)
        return 2
    arg = soak_run.arg
    o = {"program": os.path.abspath(argv[1]), "game": os.path.abspath(argv[2]), "keep": os.path.abspath(arg(argv, "--keep")),
         "start": 2006, "last": 2008, "seed": int(arg(argv, "--seed", 1)),
         "nations": arg(argv, "--nations", "England,Italy").split(","), "database": os.path.abspath(arg(argv, "--database")),
         "rules": "on", "timeout": 4 * 3600, "extra": []}
    soak_run.LEG_ENV.update({"RECOMP_TIER_A": "1"})
    os.makedirs(o["keep"], exist_ok=True)
    fails = []
    save = arg(argv, "--save")
    if save:
        work = os.path.join(o["keep"], "save")
        soak_run.wait_for_room()
        r = save_leg(o, work, os.path.abspath(save), SAVE_DAYS)
        fails += [f"save: {f}" for f in check(work, r, need=(REPAIR,))]
    work = os.path.join(o["keep"], "new")
    soak_run.LEG_ENV["RECOMP_TEST_OFC_OLD_SETUP"] = "1"
    soak_run.wait_for_room()
    r = soak_run.new_game_leg(o, work, NEW_DAYS)
    fails += [f"new: {f}" for f in check(work, r, need=(SWITCH,), refuse=(ONE_GROUP,))]
    for f in fails:
        print(f"FAIL  {f}")
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
