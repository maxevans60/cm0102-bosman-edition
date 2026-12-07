#!/usr/bin/env python3
"""An MLS season that a build before the divisions made in the original's tables plays its All-Star game on a build
with the divisions (F341, src/recomp_rt/win/season_mls.c playoff_of).

Usage:
    python3 tests/seasons/mls_old_tables_run.py <cm0102_recomp> <game folder> [--keep <folder>]

The save: RECOMP_INTL_PLAYER_SAVE, else test-fixtures/issue207-2030.sav, the save of issue 207 (0.7.2, a game from
2025/26 with changing rules on, 19 May 2030, not on holiday). Its MLS of 2030 has the original's three tables of 4
(the main object and stages 0 and 1) in a league of 12. A build with the divisions of 2027-28 gave that season the
divisions: its All-Star squads came from stage 1 alone (4 West clubs, no East club), and
UsaMlsAllStars::select_squads stopped at "usa_mls_all_stars..cpp 476" on day 204 of 2030 (0.8.1, and 0.8.2 before
the fix, at turbo 6 and with the turbo off). The run loads the save, goes on holiday, plays 100 days at turbo 6
with the checks on and saves. The checks: no message box, exit code 0, and the save is dated after day 210 of 2030
(the squads are picked after day 204).
"""
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "future"))
import soak_run  # noqa: E402
import history_check  # noqa: E402
import intl_idle_load_run as idle  # noqa: E402

DAYS = 100
PAST_DAY = 210              # select_squads stopped after day 204 of 2030 (the state line before the box)


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    keep = os.path.abspath(soak_run.arg(argv, "--keep")) if "--keep" in argv else tempfile.mkdtemp(prefix="mls-old-")
    save = os.environ.get("RECOMP_INTL_PLAYER_SAVE", os.path.join(idle.FIXTURES, "issue207-2030.sav"))
    if not os.path.isfile(save):
        print(f"mls_old_tables_run.py: no save {save}")
        return 2
    work = os.path.join(keep, "mls")
    if os.path.exists(work):
        print(f"mls_old_tables_run.py: {work} exists; use a new --keep folder")
        return 2
    soak_run.LEG_ENV.update({"RECOMP_TURBO": "6", "RECOMP_CHECKS": "1"})
    o = {"program": os.path.abspath(argv[1]), "game": os.path.abspath(argv[2]), "last": 2300, "seed": 1,
         "rules": "on", "database": None, "timeout": 3600}
    code, took, box = idle.load_not_on_holiday(o, work, save, DAYS)
    fails = [f"message box: {box}"] if box else [f"exit code {code}"] if code != 0 else []
    out = os.path.join(work, "user", soak_run.smoke_run.SAVE_NAME)
    if not os.path.exists(out):
        fails.append("no save after the load")
    else:
        date = history_check.Game(out).date
        if date <= (2030, PAST_DAY):
            fails.append(f"the save is dated {date}, not after day {PAST_DAY} of 2030")
    shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)
    for f in fails:
        print("FAIL  " + f)
    print(f"{'ok  ' if not fails else 'FAIL'}  mls old tables: the save of issue 207 plays {DAYS} days past the "
          f"All-Star game in {took:.0f} s (work folder {keep})")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
