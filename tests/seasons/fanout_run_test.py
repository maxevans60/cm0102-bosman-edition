#!/usr/bin/env python3
"""ctest of tests/seasons/fanout_run.py without a game: the planning of the legs of both modes, the schedule of the
games and the reader of a checkpoint folder.

Usage:
    python3 -I tests/seasons/fanout_run_test.py
"""
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fanout_run as fr  # noqa: E402


def main():
    bad = []

    def check(name, got, want):
        if got != want:
            bad.append(f"{name}: got {got!r}, want {want!r}")

    def raises(name, fn):
        try:
            fn()
        except ValueError as e:
            return str(e)
        bad.append(f"{name}: no ValueError")
        return ""

    F = "/ck"
    allcp = {fr.cp_name(y) for y in range(2016, 2028)}
    # Fan-out 2016 to 2027: 12 legs, each loads its checkpoint, only the last has no save.
    legs = fr.plan_fanout(2016, 2027, F, allcp)
    check("fanout count", len(legs), 12)
    check("fanout years", [l.year for l in legs], list(range(2016, 2028)))
    check("fanout src", legs[3].src, "/ck/cp-2019.sav")
    check("fanout kinds", {l.kind for l in legs}, {"load"})
    check("fanout saves", [l.save_days for l in legs], [365] * 11 + [None])
    check("fanout out", {l.out for l in legs}, {None})
    check("fanout one year", [l.key() for l in fr.plan_fanout(2020, 2020, F, allcp)],
          [(2020, "load", "/ck/cp-2020.sav", None, None)])
    msg = raises("fanout missing", lambda: fr.plan_fanout(2016, 2027, F, allcp - {"cp-2020.sav", "cp-2027.sav"}))
    check("fanout missing names", ("cp-2020.sav" in msg, "cp-2027.sav" in msg, "cp-2021.sav" in msg), (True, True, False))
    raises("fanout order", lambda: fr.plan_fanout(2027, 2016, F, allcp))
    # Make: a new game for the first checkpoint, then one leg of 365 days for each later one.
    legs = fr.plan_make(2016, 2027, F)
    check("make count", len(legs), 12)
    check("make first", legs[0].key(), (2016, "new", None, fr.START_DAYS, "/ck/cp-2016.sav"))
    check("make second", legs[1].key(), (2016, "load", "/ck/cp-2016.sav", 365, "/ck/cp-2017.sav"))
    check("make last", legs[-1].key(), (2026, "load", "/ck/cp-2026.sav", 365, "/ck/cp-2027.sav"))
    check("make outs", [os.path.basename(l.out) for l in legs], [fr.cp_name(y) for y in range(2016, 2028)])
    # A run that stopped goes on from the checkpoints that exist.
    legs = fr.plan_make(2016, 2027, F, {fr.cp_name(y) for y in range(2016, 2021)})
    check("make resume", [l.key()[:2] for l in legs[:2]], [(2020, "load"), (2021, "load")])
    check("make resume count", len(legs), 7)
    check("make done", fr.plan_make(2016, 2027, F, allcp), [])
    raises("make range", lambda: fr.plan_make(2027, 2027, F))
    # The schedule: 12 legs of 100 s on 4 games take 3 rounds, on 1 game 12 rounds, on 20 games one round.
    check("schedule 4", max(fr.schedule([100] * 12, 4)[1]), 300)
    check("schedule 1", max(fr.schedule([100] * 12, 1)[1]), 1200)
    check("schedule 20", max(fr.schedule([100] * 12, 20)[1]), 100)
    check("schedule uneven", fr.schedule([300, 100, 100, 100], 2)[1], [300, 100, 200, 300])
    check("schedule empty", fr.schedule([], 4), ([], []))
    # The checkpoint folder reader.
    with tempfile.TemporaryDirectory() as d:
        for n in ("cp-2018.sav", "cp-2016.sav", "cp-x.sav", "made-with.txt", "cp-2017.tmp"):
            open(os.path.join(d, n), "w").close()
        check("years", fr.checkpoint_years(d), [2016, 2018])
        check("years none", fr.checkpoint_years(d + "/no"), [])
    for b in bad:
        print("FAIL", b)
    print("PASS" if not bad else f"FAILED: {len(bad)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
