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
    part = fr.plan_fanout(2016, 2027, F, allcp - {"cp-2019.sav", "cp-2023.sav"}, available=True)
    check("available years", [l.year for l in part], [y for y in range(2016, 2028) if y not in (2019, 2023)])
    check("available last", part[-1].save_days, None)
    check("available no last", fr.plan_fanout(2016, 2027, F, allcp - {"cp-2027.sav"}, True)[-1].save_days, 365)
    raises("available none", lambda: fr.plan_fanout(2016, 2027, F, set(), True))
    ho = fr.plan_fanout(2016, 2027, F, allcp - {"cp-2027.sav", "cp-2023.sav"}, handoff=True)
    check("handoff order", [l.year for l in ho], [y for y in range(2016, 2027) if y != 2023] + [2023, 2027])
    check("handoff last", ho[-1].save_days, None)
    raises("handoff first", lambda: fr.plan_fanout(2016, 2027, F, allcp - {"cp-2016.sav"}, handoff=True))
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
    # Track H12: longest legs first, --games auto, the QoS split and the times of an earlier run.
    L = [fr.Leg(y, "load", f"/ck/cp-{y}.sav", 365 if y < 2027 else None, None) for y in range(2016, 2028)]
    t5, off = {"RECOMP_TURBO": "5"}, {}
    check("longest first years", [l.year for l in fr.longest_first(L, allcp, t5)], list(range(2027, 2015, -1)))
    check("longest first handoff", [l.year for l in fr.longest_first(L, allcp - {"cp-2020.sav", "cp-2021.sav"}, t5)],
          [y for y in range(2027, 2015, -1) if y not in (2020, 2021)] + [2020, 2021])
    check("longest first times", [l.year for l in fr.longest_first(L[:3], allcp, t5, {2016: 900, 2017: 100})],
          [2016, 2018, 2017])
    check("turbo off longer", fr.leg_seconds(L[0], off) > 4 * fr.leg_seconds(L[0], t5), True)
    check("turbo 0 is off", fr.leg_seconds(L[0], {"RECOMP_TURBO": "0"}), fr.leg_seconds(L[0], off))
    check("later longer", fr.leg_seconds(L[-1], t5) > fr.leg_seconds(L[0], t5), True)
    check("auto best", fr.auto_games(24, 0, 99, best=12), 12)
    check("auto others", fr.auto_games(21, 5, 99, best=12), 7)
    check("auto cap", fr.auto_games(24, 0, 6, best=12), 6)
    check("auto legs", fr.auto_games(3, 0, 99, best=12), 3)
    check("auto even rounds", fr.auto_games(25, 0, 99, best=18), 13)
    check("auto one round", fr.auto_games(18, 0, 99, best=18), 18)
    check("auto three rounds", fr.auto_games(40, 0, 99, best=18), 14)
    check("auto floor", fr.auto_games(25, 20, 99, best=12), 1)
    check("qos off", fr.qos_prefix("off", 10), ([], True))
    check("qos split long", fr.qos_prefix("split", 5, 6), ([], True))
    check("qos split short", fr.qos_prefix("split", 6, 6), (["taskpolicy", "-c", "utility"], False))
    check("games arg", (fr.games_arg("auto"), fr.games_arg("4")), ("auto", 4))
    with tempfile.TemporaryDirectory() as d:
        with open(os.path.join(d, "fanout.tsv"), "w") as f:
            f.write("leg\tseason\tresult\tseconds\n2016\t2016/17\tok\t381\n2017\t2017/18\tbox\t20\n")
        check("read times", fr.read_times(os.path.join(d, "fanout.tsv")), {2016: 381.0})
    # Games at each leg's start: 3 at once, then a leg that starts when the first ends.
    check("overlap", fr.overlap([(0, 100), (0, 120), (0, 90), (100, 200)]), [3, 3, 3, 2])
    check("overlap one", fr.overlap([(0, 10), (10, 20)]), [1, 1])
    # The checkpoint folder reader.
    with tempfile.TemporaryDirectory() as d:
        for n in ("cp-2018.sav", "cp-2016.sav", "cp-x.sav", "made-with.txt", "cp-2017.tmp"):
            open(os.path.join(d, n), "w").close()
        check("years", fr.checkpoint_years(d), [2016, 2018])
        check("years none", fr.checkpoint_years(d + "/no"), [])
    # The import of checkpoints: the year of a save, the options, and a folder tree of made-up legs.
    ok = ["recomp: rules report: season 2019/20 start on 01.08.2019",
          "recomp: rules report: season 2019/20 end on 01.06.2020",
          "recomp: saved /x/samesave.sav after 365 game days (result 1)"]
    check("year ok", fr.saved_checkpoint_year(ok), 2020)
    check("year short leg", fr.saved_checkpoint_year(ok[:2] + ["recomp: saved /x after 60 game days (result 1)"]), None)
    check("year start report", fr.saved_checkpoint_year([ok[0], ok[2]]), None)
    check("year no save", fr.saved_checkpoint_year(ok[:2]), None)
    check("year autumn", fr.saved_checkpoint_year(["recomp: rules report: season 2019/20 end on 01.11.2020", ok[2]]), None)
    check("options none", fr.extra_options("display = classic\nchanging_rules = on\ndatabase = x\n# c\na = on\n"), [])
    check("options some", fr.extra_options("display = classic\ndatabase = x\nmore_loans = 5\nclean_sheets = on\n# c\na = on\n"),
          ["more_loans = 5", "clean_sheets = on"])
    with tempfile.TemporaryDirectory() as d:
        def leg(path, lines, settings):
            os.makedirs(os.path.join(d, path, "user"))
            with open(os.path.join(d, path, "stderr.txt"), "w") as f:
                f.write("\n".join(lines) + "\n")
            with open(os.path.join(d, path, "user", "settings.txt"), "w") as f:
                f.write(settings)
            with open(os.path.join(d, path, "user", "samesave.sav"), "w") as f:
                f.write(path)
        plain = "display = classic\nchanging_rules = on\ndatabase = x\n# c\n"
        leg("run1/leg00", ok, plain)
        leg("run1/leg01", [l.replace("2019/20", "2020/21").replace("2019", "2020") for l in ok], plain)
        leg("run1/leg02", [l.replace("2019/20", "2021/22").replace("2019", "2021") for l in ok], plain + "")
        leg("run2/leg00", ok, plain)                                   # the same year again: the first stays
        leg("run3/leg00", [l.replace("2019/20", "2025/26").replace("2019", "2025") for l in ok],
            "display = classic\ndatabase = x\nmore_loans = 5\n# c\n")   # an option on
        leg("run3/leg01", ok[:2] + ["recomp: saved /x after 30 game days (result 1)"], plain)
        ck = os.path.join(d, "ck")
        os.makedirs(ck)
        open(os.path.join(ck, "cp-2021.sav"), "w").close()               # exists: not copied
        got = fr.import_checkpoints([d + "/run1", d + "/run2", d + "/run3"], ck, 2016, 2027)
        check("import years", [g[0] for g in got], [2020, 2022])
        check("import source", got[0][1].endswith("run1/leg00/user/samesave.sav"), True)
        check("import content", open(os.path.join(ck, "cp-2020.sav")).read(), "run1/leg00")
        check("import sources.tsv", open(os.path.join(ck, "sources.tsv")).read().count("\n"), 2)
        check("import files", sorted(os.listdir(ck)), ["cp-2020.sav", "cp-2021.sav", "cp-2022.sav", "sources.tsv"])
        got = fr.import_checkpoints([d + "/run3"], ck, 2016, 2027, all_options=True)
        check("import all options", [g[0] for g in got], [2026])
        check("import range", fr.import_checkpoints([d + "/run3"], ck, 2030, 2040, True), [])
    # --handoff --keep-going: leg 2005 shows a box and hands no save on. Leg 2006 has no checkpoint, and leg 2007 waits
    # for the save of 2006. The run must end (0.8.12: 2007 waited for ever), and leg 2008 (own checkpoint) plays.
    with tempfile.TemporaryDirectory() as d:
        ck, keep = os.path.join(d, "ck"), os.path.join(d, "keep")
        os.makedirs(ck)
        for y in (2005, 2008):
            open(os.path.join(ck, fr.cp_name(y)), "w").close()
        played = []

        def fake_leg(o, leg, work):
            played.append(leg.year)
            os.makedirs(work, exist_ok=True)
            res = "box" if leg.year == 2005 else "ok"
            return dict(result=res, seconds=1, box="Error" if res == "box" else "", md5=None, save=os.path.join(d, "x"))

        saved = fr.run_leg, fr.gate, fr.write_run_info, fr.final_checks
        fr.run_leg, fr.gate, fr.write_run_info, fr.final_checks = fake_leg, lambda k: None, lambda o: None, \
            lambda *a: []
        try:
            import threading
            o = dict(checkpoints=ck, keep=keep, first=2005, last=2008, available=False, handoff=True, games=2,
                     times_from=None, qos="off", program="cm0102_recomp", keep_going=True, report=None)
            out = {}
            t = threading.Thread(target=lambda: out.setdefault("rc", fr.fanout(o)), daemon=True)
            t.start()
            t.join(20)
            check("handoff after a box ends", t.is_alive(), False)
            check("handoff after a box rc", out.get("rc"), 1)
            check("handoff after a box played", sorted(played), [2005, 2008])
        finally:
            fr.run_leg, fr.gate, fr.write_run_info, fr.final_checks = saved
    for b in bad:
        print("FAIL", b)
    print("PASS" if not bad else f"FAILED: {len(bad)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
