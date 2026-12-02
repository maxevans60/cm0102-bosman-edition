#!/usr/bin/env python3
"""The season change of June 2008 (issue 151, 0.7.4 slice 34).

Usage:
    python3 tests/seasons/june_2008_run.py <cm0102_recomp> <game folder> --keep <folder> --database <Summer 2006>
        [--nations all|England,Italy] [--club cesena] [--seed 1] [--match-engine]

The report: a 2006/07 game (our own Summer 2006 database) with changing rules on stops on 18 to 20 June 2008, at the
first Continue after the news item of the 2008/09 rules. 2008 is a leap year, so the update days of the league table
entries come one date earlier: day 170 (19 June) for entries 2, 14 (England) and most others, where the season point
and the news item of 2008/09 come, and day 171 (20 June) for entry 3 (the UEFA competitions). The day before an
entry's update day the original runs its season-end step (game_season_update_pass 0x5d5ae0, branch at 0x5d5e21).

The legs (soak_run.py's leg functions, Tier A, seed 1, changing rules on):
    1. a new 2006/07 game, saved at the first human turn 689 days or more after its first. testrun.c counts a day as
       year * 366 + day of the year, so from the first turn on day 195 of 2006 (15 July) the save comes on day 152
       of 2008 (1 June), the checkpoint of the spec. The leg must save before day 169 of 2008 (18 June), so that
       the later legs start before the reported window.
    2. the checkpoint loaded, Tier A, saved 35 game days later: early July 2008
    3. with --match-engine: the checkpoint loaded with the match engine on (no season jump), 35 days, to early July
--club cesena makes the human the manager of Cesena (Italy, Serie B in 2006/07) in place of Arsenal. The clicks hold
only for the Summer 2006 database with --nations England,Italy (Italy is then the second row of the Nation box of
Select Team, and Cesena the row at 155 320 of its list: pictures of slice 34, runs script-ces and script-ces2), so
the script refuses other settings, and the checkpoint leg must log the news of Cesena's new manager in 2006.

The checks of each leg: the program ends with code 0, shows no message box and leaves its save; legs 2 and 3 reach a
human turn on or after day 172 of 2008 (21 June) and send the news item of 2008/09.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import soak_run  # noqa: E402

CHECKPOINT_DAYS = 689        # testrun.c days (year * 366 + day): day 195 of 2006 to day 152 of 2008 (1 June)
LEG_DAYS = 35
WINDOW_DAY = 169             # 18 June 2008, the first day of the reported stop
PASS_DAY = 172               # 21 June 2008 (day 0 is 1 January; 2008 is a leap year)
CLUBS = {"cesena": ("155 320", "Cesena appoin")}    # Select Team click (Italy list, Summer 2006), news headline
TURN = re.compile(r"recomp: game date (\d+)/(\d+) at a human turn")      # testrun.c logs one turn in 7 days
SAVED = re.compile(r"recomp: saved .* after (\d+) game days")
CLUB_NEWS = re.compile(r"date (\d+)/2006: .*left bar.*")                    # a state line of 2006 (waits.c)
NEWS = "season change: news item for 2008/09"


def club_steps(click):
    """The new game steps with the human's club picked from the Italy list (Nation box, second row)."""
    plain = soak_run.rrc.league_steps

    def steps(nations, extra):
        out = []
        for s in plain(nations, extra):
            if s.startswith("2000 click 155 ") or s == "1000 click 155 163":       # Select Team: the first club
                out += ["1500 click 172 155", "2500 click 145 199", "3500 click " + click]
            else:
                out.append(s)
        return out
    return steps


def no_jump(leg_env):
    def env(*a, **k):
        e = leg_env(*a, **k)
        e.pop("RECOMP_SEASON_JUMP", None)         # the jump turns the match engine off (season_report.c)
        return e
    return env


def check(work, result, past, club_news=None):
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
    turns = [(int(y), int(d)) for d, y in TURN.findall(log)]
    if not past:
        # The save day: the first turn plus the days of the "saved" line, in testrun.c's count (year * 366 + day).
        saved = SAVED.search(log)
        at = turns[0][0] * 366 + turns[0][1] + int(saved.group(1)) if turns and saved else None
        if at is None or at >= 2008 * 366 + WINDOW_DAY:
            day = (at // 366, at % 366) if at is not None else None
            fails.append(f"the checkpoint is not before day {WINDOW_DAY} of 2008 (saved on {day})")
        if club_news and not any(club_news in m.group(0) for m in CLUB_NEWS.finditer(log)):
            fails.append(f"no news \"{club_news}\" in 2006: the human manages another club")
    else:
        if not any(t >= (2008, PASS_DAY) for t in turns):
            fails.append(f"no human turn on or after day {PASS_DAY} of 2008 (last {turns[-1] if turns else None})")
        if NEWS not in log:
            fails.append("no news item of 2008/09")
    return fails


def main(argv):
    if len(argv) < 3 or "--keep" not in argv or "--database" not in argv:
        print(__doc__)
        return 2
    arg = soak_run.arg
    o = {"program": os.path.abspath(argv[1]), "game": os.path.abspath(argv[2]), "keep": os.path.abspath(arg(argv, "--keep")),
         "start": 2006, "last": 2008, "seed": int(arg(argv, "--seed", 1)),
         "nations": arg(argv, "--nations", "all").split(","), "database": os.path.abspath(arg(argv, "--database")),
         "rules": "on", "timeout": 4 * 3600, "extra": []}
    club = arg(argv, "--club")
    if club:
        if club not in CLUBS or o["nations"] != ["England", "Italy"] or os.path.basename(o["database"]) != "Summer 2006":
            print("june_2008_run.py: --club cesena needs --nations England,Italy and the Summer 2006 database folder")
            return 2
        soak_run.rrc.league_steps = club_steps(CLUBS[club][0])
    soak_run.LEG_ENV.update({"RECOMP_TIER_A": "1", "RECOMP_SEASON_CHANGE_LOG": "1"})
    os.makedirs(o["keep"], exist_ok=True)
    fails = []
    first = os.path.join(o["keep"], "checkpoint")
    soak_run.wait_for_room()
    r = soak_run.new_game_leg(o, first, CHECKPOINT_DAYS)
    fails += [f"checkpoint: {f}" for f in check(first, r, False, CLUBS[club][1] if club else None)]
    save = os.path.join(first, "user", soak_run.smoke_run.SAVE_NAME)
    if not fails:
        work = os.path.join(o["keep"], "tier-a")
        soak_run.wait_for_room()
        fails += [f"tier-a: {f}" for f in check(work, soak_run.load_leg(o, work, save, LEG_DAYS), True)]
    if not fails and "--match-engine" in argv:
        del soak_run.LEG_ENV["RECOMP_TIER_A"]
        soak_run.leg_env = no_jump(soak_run.leg_env)
        work = os.path.join(o["keep"], "match-engine")
        soak_run.wait_for_room()
        fails += [f"match-engine: {f}" for f in check(work, soak_run.load_leg(o, work, save, LEG_DAYS), True)]
    for f in fails:
        print(f"FAIL  {f}")
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
