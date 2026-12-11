#!/usr/bin/env python3
"""The FA's verdict at the end of World Cup qualifying (issue 282).

Usage:
    python3 tests/seasons/fa_review_run.py <cm0102_recomp> <game folder> --save <in.sav> --keep <folder> [--days 150]
        [--keep-faults]
    python3 tests/seasons/fa_review_run.py --log <stderr.txt>

When a World Cup qualifying section ends, record_season_honours 0x90fbe0 (vtable slot 12 of all six qualifying
classes) calls clear_competition_for_comp_clubs 0x775420, which calls review_national_team_performance 0x6a5610 for
every entrant. The review reads the section's grade (vtable +0x74) against the FA expectation (vtable +0x70) and
moves the FA confidence; a low verdict queues the manager's departure. RECOMP_FA_REVIEW_LOG=1 prints one line a review
(win/original_faults.c). The run loads a save made on holiday before the end of a South American section of a World
Cup of 48 teams (the suggested save: cp-2025.sav of the turbo 6 chain of the 0.8.3 final checks,
run-logs/release-0.8.3/final1/tfmt/ckpt, July 2025; the South American section ends on day 251, the African on day
286, the Asian on day 296), plays --days game days and checks the lines of three sections:
    - every nation placed within the qualifying places of the year's shape (places(): 1 to 5 in the 2006 shape, 1 to 7
      in 2026, 1 to 4 in 2030 with three hosts, Comp_Stats 0x13) gets a grade of 0 or more, and every nation placed
      below them a grade of 0 or less. The original's bound counts
      places below 6 - exempt (0x92164e, 0x9216a2), the 4 direct places of 2002 and the play-off place, so the 6th
      of 2026 was graded as out (F511)
    - Africa (group fa_verdicts of original_faults.c): a favourite (expectation -2) that wins its group (place code
      1) gets grade 0, and one placed below 1st gets -1. The original 0x911ba0 gives a favourite -1 always
    - Asia (group fa_verdicts), in the campaigns of 2026 and 2030 (reviews of 2025 and 2029: 4 direct places in each
      final group): a nation with place code 4, 5 or 7 (1st to 4th of a final group, set_club_progress 0x914730)
      gets a grade of 0 or more, and 1 when it was not the favourite (expectation -3: grade 0 sets the confidence to
      3500). The original 0x920260 counts only code 1
    - at least one review line of each of the three sections, no message box, and the program ends with code 0
--log reads an existing log and checks it the same way. The log of a build before the fix
(run-logs/fix-282/r5-2025-log/stderr.txt) must fail, and so must a run with --keep-faults
(RECOMP_ORIGINAL_FAULTS=keep:fa_verdicts) for Africa and Asia: that is the proof that the check finds the faults.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

LINE = re.compile(r"fa review: (.*), comp (\d+) \(vtable (\S+)\), day (\d+) of (\d+), expectation (-?\d+), grade "
                  r"(-?\d+), stats (\d+) (\d+) (\d+) (\d+), queued (-?\d+), confidence (-?\d+) -> (-?\d+)")
SOUTH_AMERICA = "0x970e2c"
AFRICA = "0x970ad0"
ASIA = "0x970b70"


def places(year):
    """The table places of a South American campaign that count as qualified, from the review's year (the campaign
    is for the World Cup of year + 1 or + 2), as season_wcq26.c counts them (rt_wcq26_south_america_bound): the
    original's 4 direct places and the play-off place (bound 6, so places 1 to 5: the 2006 shape); in the gate
    (World Cup of 48 teams) 6 direct places less the hosts of CONMEBOL and the tournament place (bound 8, so
    places 1 to 7 with no host). The World Cup of 2030 has three South American hosts (Uruguay, Argentina,
    Paraguay): 3 direct places and the play-off place, 1 to 4. None for a year of another shape."""
    if year < 2025:
        return 5
    return {2025: 7, 2029: 4}.get(year)


def check_log(path):
    fails, seen = [], {SOUTH_AMERICA: 0, AFRICA: 0, ASIA: 0}
    for line in open(path, encoding="latin-1"):
        m = LINE.search(line)
        if not m or m.group(3) not in seen:
            continue
        seen[m.group(3)] += 1
        team, grade, expect, place = m.group(1), int(m.group(7)), int(m.group(6)), int(m.group(9))
        if m.group(3) == AFRICA:
            if expect == -2 and place == 1 and grade not in (0, 99):
                fails.append(f"Africa: {team}, the favourite, won its group and has grade {grade}")
            if expect == -2 and place > 1 and grade not in (-1, 99):
                fails.append(f"Africa: {team}, the favourite, placed {place} (code) and has grade {grade}, not -1")
            continue
        if m.group(3) == ASIA:
            if int(m.group(5)) in (2025, 2029) and place in (4, 5, 7) and grade != 99 and grade < (expect == -3):
                fails.append(f"Asia: {team} ended in the direct places of a final group (code {place}) and has "
                             f"grade {grade}")
            continue
        team, grade, place = m.group(1), int(m.group(7)), int(m.group(9))
        qualifying = places(int(m.group(5)))
        print(f"  {team}: place {place}, grade {grade}, confidence {m.group(13)} -> {m.group(14)}")
        if grade == 99:
            continue                                    # no manager: no grade
        if qualifying is None:
            continue
        if place <= qualifying and grade < 0:
            fails.append(f"{team} placed {place} (a qualifying place) has grade {grade}")
        if place > qualifying and grade > 0:
            fails.append(f"{team} placed {place} (out) has grade {grade}")
        if 6 <= place <= qualifying and grade == 0 and int(m.group(6)) == -3 and int(m.group(14)) == 3500:
            fails.append(f"{team} placed {place} was graded as out (confidence set to 3500)")
    for vtable, name in ((SOUTH_AMERICA, "South American"), (AFRICA, "African"), (ASIA, "Asian")):
        if not seen[vtable]:
            fails.append(f"no {name} review line")
    return fails


def run(argv):
    import soak_run
    program, game = os.path.abspath(argv[0]), os.path.abspath(argv[1])
    save, keep = os.path.abspath(soak_run.arg(argv, "--save")), os.path.abspath(soak_run.arg(argv, "--keep"))
    days = int(soak_run.arg(argv, "--days", 150))
    os.environ["RECOMP_FA_REVIEW_LOG"] = "1"
    if "--keep-faults" in argv:
        os.environ["RECOMP_ORIGINAL_FAULTS"] = "keep:fa_verdicts"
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
