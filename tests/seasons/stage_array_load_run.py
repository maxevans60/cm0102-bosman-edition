#!/usr/bin/env python3
"""The stage array of a League cup after a load before its draw (issue 242, F485; src/recomp_rt/win/season_cup_engine.c,
groups_again).

Usage:
    python3 tests/seasons/stage_array_load_run.py <cm0102_recomp> <game folder> --save <in.sav> [--keep <folder>]
        [--days n] [--cup hol_cup]

The save is a game with changing rules on, saved between the season start of the KNVB Cup (or the Coppa Italia) and
its draw, after a season in which the cup engine played its knockout or phases: the load then makes a stage array of
the saved count of stages, smaller than the class's. A save of a player (issue 242: a 2026/27 start, saved on
21.06.2027) is such a save. It stays outside git.

The script loads the save, plays --days game days (default 2) across the draw, and saves (tests/fixtures/fixtures.py
play with RECOMP_SAVE_AFTER_DAYS). Then it loads the new save and plays 1 day. The checks:
    first   the first run ends with code 0 and the save, and no message box shows
    grows   the log has "cup engine: <cup> ...: the stage array grows from n to m slots": the class's groups or the
            engine's knockout got an array of the class's slots before they wrote their stages
    again   the second run ends with code 0 and the save, and no message box shows
Without the fix the first run ends with "call to 0" or the second with "heap full" (Cup::load_from_disk 0x520c8a
reads a stage count that the first run wrote over). Exit code 1 on a failure. A run takes about two minutes.
"""
import os
import re
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402

# Continue Game until the save of RECOMP_SAVE_AFTER_DAYS ends the run. A loaded game shows no news screen, so the
# load waits for Continue Game instead of the first news screen.
STEPS = ["wait label:Continue 300000", "1000 click 45 120", "2000 key space"] * 25


def arg(argv, name, default):
    return argv[argv.index(name) + 1] if name in argv else default


def run(program, game, save, out, days):
    folder, name = os.path.split(os.path.abspath(save))
    steps = os.path.join(out, "steps.txt")
    os.makedirs(out, exist_ok=True)
    with open(steps, "w") as f:
        f.write("\n".join(STEPS) + "\n")
    load = list(fixtures.LOAD_STEPS)
    fixtures.LOAD_STEPS[-1] = "wait continue"
    try:
        code = fixtures.play(program, game, folder, name, steps, out, "classic", [], days)
    finally:
        fixtures.LOAD_STEPS[:] = load
    log_path = os.path.join(out, "stderr.txt")
    log = open(log_path, encoding="latin-1").read() if os.path.exists(log_path) else ""
    return code, log, os.path.join(out, smoke_run.SAVE_NAME)


def main(argv):
    if len(argv) < 2 or "--save" not in argv:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[0]), os.path.abspath(argv[1])
    save = os.path.abspath(arg(argv, "--save", ""))
    keep = arg(argv, "--keep", None)
    days = int(arg(argv, "--days", "2"))
    cup = arg(argv, "--cup", "hol_cup")
    work = os.path.abspath(keep) if keep else tempfile.mkdtemp(prefix="cm0102-stage-array-")
    fails = []
    code, log, first = run(program, game, save, os.path.join(work, "first"), days)
    boxes = [x.strip() for x in log.split("\n") if "recomp: message box from" in x]
    if code != 0 or not os.path.exists(first):
        fails.append(f"first: code {code}, save {'made' if os.path.exists(first) else 'missing'}: "
                     f"{log.strip().splitlines()[-1] if log.strip() else 'no log'}")
    fails += [f"first: {b}" for b in boxes]
    grows = re.findall(rf"recomp: cup engine: {re.escape(cup)} [^:]*: the stage array grows from \d+ to \d+ slots", log)
    print(f"grows: {grows[0] if grows else 'no line'}")
    if not grows:
        fails.append(f"grows: no line for {cup}")
    if os.path.exists(first):
        again_dir = os.path.join(work, "again")
        os.makedirs(again_dir, exist_ok=True)
        moved = os.path.join(again_dir, "first.sav")
        shutil.copyfile(first, moved)
        code, log, again = run(program, game, moved, os.path.join(again_dir, "out"), 1)
        boxes = [x.strip() for x in log.split("\n") if "recomp: message box from" in x]
        if code != 0 or not os.path.exists(again):
            fails.append(f"again: code {code}: {log.strip().splitlines()[-1] if log.strip() else 'no log'}")
        fails += [f"again: {b}" for b in boxes]
    for f in fails:
        print(f"FAIL {f}")
    print("PASS" if not fails else f"{len(fails)} failures", f"(work folder {work})")
    if not keep and not fails:
        shutil.rmtree(work, ignore_errors=True)
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
