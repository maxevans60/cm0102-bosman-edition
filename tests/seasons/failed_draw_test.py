#!/usr/bin/env python3
"""F387: every verdict of a run fails a "FAILED (" line, a draw that the game could not make (ctest season_failed_draw).

The 0.8.2 checks passed with "recomp: club chain: asia_club_champ 2010: FAILED (a draw), the cup ends" (F385) in
their logs: the box report, the league-advance check, the fan-out leg result and rules_report_check.py --run did not
read the line. No game is played here: a small script stands in for the program."""
import contextlib
import io
import os
import sys
import tempfile

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import box_report  # noqa: E402
import fanout_run  # noqa: E402
import rules_report_check as rrc  # noqa: E402
import soak_run  # noqa: E402
import sweep  # noqa: E402

CHAIN = "recomp: club chain: asia_club_champ 2008: FAILED (a draw), the cup ends"
FORMS = "recomp: cup forms: eng_fa_cup 2010: FAILED (a tie), the cup ends"
OTHER = ["recomp: club chain: a match day of 2008 moves 3 days", "random hook test: FAILED",
         "FAILED: 2", "FAIL  recomp: check"]


def main():
    bad = []

    def check(name, got, want):
        if got != want:
            bad.append(f"{name}: got {got!r}, want {want!r}")

    with tempfile.TemporaryDirectory() as tmp:
        leg = os.path.join(tmp, "leg2008")
        os.makedirs(leg)
        log = os.path.join(leg, "stderr.txt")
        with open(log, "w") as f:
            f.write("\n".join(OTHER + [CHAIN, FORMS]) + "\n")
        report = os.path.join(leg, "report.tsv")
        with open(report, "w") as f:
            f.write("#bosman-rules-report\t2\n")

        check("failed_lines", rrc.failed_lines(log), [CHAIN, FORMS])
        check("first_failed", soak_run.first_failed(log), CHAIN)
        check("no log", soak_run.first_failed(log + ".none"), None)
        check("league advance", rrc.league_advance([report]), [f"{log}: {CHAIN}", f"{log}: {FORMS}"])
        check("league advance exit", rrc.main(["x", "--league-advance", report]), 1)
        real = rrc.check
        rrc.check = lambda *a, **k: []
        out = io.StringIO()
        try:
            with contextlib.redirect_stdout(out):
                code = rrc.main(["x", report])
        finally:
            rrc.check = real
        check("report beside its log", (code, f"FAIL  failed draw: {CHAIN}" in out.getvalue()), (1, True))
        check("sweep findings", [k for k, _, _ in sweep.log_findings(log)], ["failed", "failed"])

        # The box report: a group of its own, NEW unless a register row quotes the line (of any year).
        events, _ = box_report.scan([tmp])
        groups = box_report.group(events)
        check("box report kinds", sorted((g["first"]["kind"], g["first"]["addr"]) for g in groups),
              [("failed", "club chain"), ("failed", "cup forms")])
        row = {"id": "F385", "status": "fixed", "box_address": "-",
               "box_text": "none (draw): asia_club_champ 2010: the pairing relaxes, then asia_club_champ 2010: "
                           "FAILED (a draw), the cup ends"}
        marks = {g["first"]["addr"]: box_report.register_text(g, [row]) for g in groups}
        check("register", marks, {"club chain": "F385 (fixed)", "cup forms": "NEW"})

        # The fan-out leg result. A --keep-going sweep still plays the later years from the leg's save.
        real = soak_run.load_leg
        soak_run.load_leg = lambda oo, work, src, days: (0, 1.0, None)
        real_options = fanout_run.options
        fanout_run.options = lambda o: {}
        try:
            r = fanout_run.run_leg({}, fanout_run.Leg(2008, "load", "x.sav", None, None), leg)
        finally:
            soak_run.load_leg, fanout_run.options = real, real_options
        check("fan-out result", (r["result"], r["box"]), ("failed draw", CHAIN))
        check("hand on", [fanout_run.hands_on(x, k) for x, k in
                          (("ok", False), ("failed draw", True), ("failed draw", False), ("box", True))],
              [True, True, False, False])

        # rules_report_check.run(), which --run and the season run scripts use: exit code 0 with a FAILED line.
        program = os.path.join(tmp, "game.sh")
        with open(program, "w") as f:
            f.write(f"#!/bin/sh\necho '{CHAIN}' >&2\n")
        os.chmod(program, 0o755)
        real = rrc.rules_table
        rrc.rules_table = lambda p, g: ""
        try:
            code, _ = rrc.run(program, tmp, 2008, None, None, ["England"], [], os.path.join(tmp, "run"), 60)
        finally:
            rrc.rules_table = real
        if os.name != "nt":
            check("run() code", code, "failed draw")

    for b in bad:
        print("FAIL", b)
    print("PASS" if not bad else f"FAILED: {len(bad)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
