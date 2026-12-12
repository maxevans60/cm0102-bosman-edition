#!/usr/bin/env python3
"""The Champions League group draw guard in a season with the original's format (fault F525, box Database.cpp 13126).

Usage: python3 tests/seasons/cl_draw_classic_run.py <cm0102_recomp> <game folder> [--keep <folder>]

A 2001 England game with the draw guard forced (RECOMP_DRAW_GUARD=force) plays to the first Champions League group
draw (about 100 days after the start). The guard must set the halves of the 32 clubs ("the halves of the 32 clubs
are set" in the log), and the game must show no error box. Before the fix the guard skipped every season that has no
access list (a season before 2009/10), so a draw with 5 clubs of a pot that have partners in the same half left a
group row empty (a long game: 2007/08, seed 4, regen_fixes off, run-logs/086-s2-crash132).
"""
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import soak_run as s  # noqa: E402

SET = "the halves of the 32 clubs are set"


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    keep = argv[argv.index("--keep") + 1] if "--keep" in argv else tempfile.mkdtemp(prefix="cl_draw_classic_")
    s.LEG_ENV.update({"RECOMP_DRAW_GUARD": "force"})
    o = {"program": os.path.abspath(argv[1]), "game": os.path.abspath(argv[2]), "keep": keep, "start": 2001, "last": 2002,
         "seed": 1, "nations": ["England"], "database": None, "rules": "on", "days": 365, "timeout": 1800,
         "extra": [], "checkpoints": 0}
    work = os.path.join(keep, "leg00")
    code, took, box = s.new_game_leg(o, work, 110)
    log = open(os.path.join(work, "stderr.txt"), encoding="latin-1").read()
    if box:
        print(f"FAIL: box {box}")
        return 1
    if SET not in log:
        print(f"FAIL: the draw guard did not run in a 2001 season (no '{SET}' in {work}/stderr.txt)")
        return 1
    print(f"ok: the guard set the halves of the draw in 2001, no box ({took:.0f} s)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
