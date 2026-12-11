#!/usr/bin/env python3
"""The FA's verdict at the end of World Cup qualifying (issue 282).

Usage:
    python3 tests/seasons/fa_review_run.py <cm0102_recomp> <game folder> --save <in.sav> --keep <folder> [--days 60]
    python3 tests/seasons/fa_review_run.py --log <stderr.txt>

When a World Cup qualifying section ends, record_season_honours 0x90fbe0 (vtable slot 12 of all six qualifying
classes) calls clear_competition_for_comp_clubs 0x775420, which calls review_national_team_performance 0x6a5610 for
every entrant. The review reads the section's grade (vtable +0x74) against the FA expectation (vtable +0x70) and
moves the FA confidence; a low verdict queues the manager's departure. RECOMP_FA_REVIEW_LOG=1 prints one line a review
(win/original_faults.c). The run loads a save made on holiday before the end of a South American section of a World
Cup of 48 teams (the suggested save: cp-2025.sav of the turbo 6 chain of the 0.8.3 final checks,
run-logs/release-0.8.3/final1/tfmt/ckpt, July 2025; the section ends on day 251), plays --days game days and checks
the South American lines:
    - every nation placed 1st to 7th (Comp_Stats 0x13: the 6 direct places and the tournament place of 2026) gets a
      grade of 0 or more, and every nation placed 8th or lower a grade of 0 or less. The original's bound counts
      places below 6 - exempt (0x92164e, 0x9216a2), the 4 direct places of 2002 and the play-off place, so the 6th
      of 2026 was graded as out (fault F-row of issue 282)
    - at least one South American review line, no message box, and the program ends with code 0
--log reads an existing log and checks it the same way. The log of a build before the fix
(run-logs/fix-282/r5-2025-log/stderr.txt) must fail: that is the proof that the check finds the fault.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

LINE = re.compile(r"fa review: (.*), comp (\d+) \(vtable (\S+)\), day (\d+) of (\d+), expectation (-?\d+), grade "
                  r"(-?\d+), stats (\d+) (\d+) (\d+) (\d+), queued (-?\d+), confidence (-?\d+) -> (-?\d+)")
SOUTH_AMERICA = "0x970e2c"
PLACES = 7          # 6 direct and the tournament place, with no host


def check_log(path):
    fails, seen = [], 0
    for line in open(path, encoding="latin-1"):
        m = LINE.search(line)
        if not m or m.group(3) != SOUTH_AMERICA:
            continue
        seen += 1
        team, grade, place = m.group(1), int(m.group(7)), int(m.group(9))
        print(f"  {team}: place {place}, grade {grade}, confidence {m.group(13)} -> {m.group(14)}")
        if grade == 99:
            continue                                    # no manager: no grade
        if place <= PLACES and grade < 0:
            fails.append(f"{team} placed {place} (a qualifying place) has grade {grade}")
        if place > PLACES and grade > 0:
            fails.append(f"{team} placed {place} (out) has grade {grade}")
        if place in (6, 7) and grade == 0 and int(m.group(6)) == -3 and int(m.group(14)) == 3500:
            fails.append(f"{team} placed {place} was graded as out (confidence set to 3500)")
    if not seen:
        fails.append("no South American review line")
    return fails


def run(argv):
    import soak_run
    program, game = os.path.abspath(argv[0]), os.path.abspath(argv[1])
    save, keep = os.path.abspath(soak_run.arg(argv, "--save")), os.path.abspath(soak_run.arg(argv, "--keep"))
    days = int(soak_run.arg(argv, "--days", 60))
    os.environ["RECOMP_FA_REVIEW_LOG"] = "1"
    o = {"program": program, "game": game, "rules": "on", "database": None, "last": 2099, "seed": 1, "timeout": 5400}
    work = os.path.join(keep, "fa_review")
    code, took, box = soak_run.load_leg(o, work, save, days)
    print(f"run: code {code} after {took:.0f} s, log {os.path.join(work, 'stderr.txt')}")
    fails = []
    if code != 0:
        fails.append(f"the program ended with {code}" + (f" ({box})" if box else ""))
    return fails + check_log(os.path.join(work, "stderr.txt"))


def main(argv):
    if "--log" in argv:
        fails = check_log(argv[argv.index("--log") + 1])
    elif len(argv) >= 3 and "--save" in argv and "--keep" in argv:
        fails = run(argv[1:])
    else:
        print(__doc__)
        return 2
    for f in fails:
        print("FAIL:", f)
    print("PASS" if not fails else f"{len(fails)} failures")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
