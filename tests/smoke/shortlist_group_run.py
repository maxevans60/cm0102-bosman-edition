#!/usr/bin/env python3
"""Shortlist groups survive a save and a load in a 2001 game with changing rules off (issue 195, 0.8.12).

Usage:
    python3 tests/smoke/shortlist_group_run.py <cm0102_recomp> <game folder> <out folder>

Runs, on a new game of 2001/02 with England and changing_rules = off:
    save    at the first human turn the runtime gives the first player of the staff table group B, as the Action menu
            of his profile does (RECOMP_TEST_SHORTLIST_GROUP=set, finding.c). The game plays a day and saves.
    load    the save loads and plays a day. At the first human turn the runtime prints the group of that player
            (RECOMP_TEST_SHORTLIST_GROUP=show). It must be group B (2) again.
The save must hold the part bosman_player_log.dat, which keeps the group rows (player_log.h).
"""
import os
import re
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "fixtures"))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402
import squad_numbers_run as base  # noqa: E402

GROUP = re.compile(r"shortlist group test: staff (\d+) has group (\d)")


def main(argv):
    if len(argv) != 4:
        print(__doc__)
        return 2
    program, game, out = argv[1:]
    code, log, save = base.play(program, game, out, "group-save", base.NEW_GAME + base.HOLIDAY + ["600000 quit"], [],
                                {"RECOMP_SAVE_AFTER_DAYS": "1", "RECOMP_TEST_SHORTLIST_GROUP": "set"})
    before = GROUP.findall(log)
    base.check(code == 0 and os.path.exists(save), f"save: the game with a group saves (code {code})")
    base.check(before[:1] and before[0][1] == "2", f"save: the player has group B {before[:1]}")
    base.check("message box from" not in log, "save: no error box")
    if os.path.exists(save):
        with open(save, "rb") as f:
            base.check(b"bosman_player_log.dat" in f.read(), "save: the save holds the player log part")
        steps = list(fixtures.LOAD_STEPS) + base.HOLIDAY + ["600000 quit"]
        code, log, _ = base.play(program, game, out, "group-load", steps, [],
                                 {"RECOMP_SAVE_AFTER_DAYS": "1", "RECOMP_TEST_SHORTLIST_GROUP": "show"}, save)
        after = GROUP.findall(log)
        base.check(code == 0, f"load: the game loads and plays a day (code {code})")
        base.check("changing rules on" not in log, "load: the save is a 2001 game with changing rules off")
        base.check(bool(after) and bool(before) and after[0] == before[0],
                   f"load: the same player still has group B {before[:1]} {after[:1]}")
        base.check("message box from" not in log, "load: no error box")
    print("shortlist groups:", "FAILED" if base.failures else "passed")
    return 1 if base.failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
