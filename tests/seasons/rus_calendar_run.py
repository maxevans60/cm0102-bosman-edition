#!/usr/bin/env python3
"""Russia's calendar move: the long season of 2011/12 and the seasons of July to May from 2012/13 (0.7.4 slice 6;
the rules and dates in src/recomp_rt/win/season_calendar_move.h).

Usage:
    python3 tests/seasons/rus_calendar_run.py <cm0102_recomp> <game folder> --keep <folder> [--saves 310]
        [--start 2010] [--last 2012] [--database <folder>] [--timeout 14400] [--reuse]
        [--old-save <cm0102_recomp of 0.7.3>]

A season game with changing rules on, England and Russia, played as the season jump (Tier A, soak_run.py legs). The
default makes a new game from the 2010 database (start 10 July 2010) that saves after 310 game days, on 16 May 2011 in
the first stage of the long season; a second program loads that save and plays through the move to the end of
2012/13 (1 June 2013). Without --database the 2010 start takes the database of rules_report_check.py. RECOMP_CALENDAR_LOG,
RECOMP_SEASON_CHANGE_LOG and RECOMP_SIZE_LOG write the lines that the checks read:
    changes   entry 27 changes on 27 December 2010 (day 360, the edition of 2011) and on 20 June 2012 (the edition of
              2012/13), once each, and never on 27 December 2011 or in June 2011;
    long      the 2011 templates of rus_prm and rus_first hold 44 and 52 dates, the second stage of 14 to May 2012 (rus_prm:
              two in November 2011, 12 from March; rus_first: from March);
    split     each league splits once in 2011 (8+8 after 30, 8+12 after 38);
    played    edition 2011 of rus_prm ends with 44 matches a club, rus_first with 52;
    calendar  the 2012 template of rus_prm holds 30 dates from July 2012 to May 2013;
    save      the load gives the Russian entry of its save (edition, update day, start, end, years);
    news      one news item a season;
    soak      no box, no season change net (soak_run.py).
--old-save makes the save of May 2011 with the 0.7.3 build (L10: a save from before the move loads and plays on; --last
is then 2013 unless given). Its edition 2011 holds the class's 30 rounds, so it plays to November 2011 and keeps the original's
update day: entry 27 changes on 27 December 2011 (the edition of 2012, July 2012 to May 2013), not in 2012, and on 20
June 2013. The long-season checks then do not apply.
--start 2011 --saves "" makes a new game in the long season (the September 2011 database) and plays it to the end
of 2012/13: the entry keeps the original's update day while the game is made, has none from the end of the new game
to the end of 2011 ("the new game made", update day 65535), gets 20 June on 1 January 2012 and changes once, on 20 June
2012.
--reuse checks the logs in --keep again. Exit code 1 on a failure.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import soak_run  # noqa: E402
import ire_calendar_run  # noqa: E402


def old_faults(keep):
    """--old-save: the checks of a 0.7.3 save of May 2011 loaded by this build."""
    text = "\n".join(t for _n, t in ire_calendar_run.logs(keep))
    out = []
    changes = [(s, int(d), int(y)) for s, d, y in
               re.findall(r"recomp: season change: entry 27 starts (\d+)/\d+ on day (\d+) of (\d+)", text)]
    for want in (("2012", 360, 2011), ("2013", 170, 2013)):
        if changes.count(want) != 1:
            out.append(f"changes: entry 27 starts {want[0]} on day {want[1]} of {want[2]}: {changes.count(want)} times, "
                       f"want 1 (all: {changes})")
    if [c for c in changes if c[2] == 2012]:
        out.append(f"changes: entry 27 changes in 2012: {changes}")
    if re.search(r"recomp: league sizes: rus_prm split 2011: after", text):
        out.append("split: the 0.7.3 edition 2011 of rus_prm split")
    played = re.findall(r"recomp: league sizes: rus_prm played 2011: \d+ clubs, (\d+) matches", text)
    if played != ["30"]:
        out.append(f"played: rus_prm 2011: {played}, want ['30']")
    m = re.search(r"recomp: league sizes: rus_prm template 2012: new (\d+)((?: \d{4}-\d\d-\d\d\+?)*)", text)
    dates = m.group(2).split() if m else []
    if not m or int(m.group(1)) != 30 or min(d.rstrip("+") for d in dates) < "2012-06-21" or \
            max(d.rstrip("+") for d in dates) > "2013-05-31":
        out.append(f"calendar: rus_prm 2012: {m.group(1) if m else 'no'} dates, want 30 from July 2012 to May 2013")
    return out


def wait_for_room():
    """The rule of the 0.7.4 build brief: a test game starts while fewer than 16 games run on the Mac and the 1-minute
    load is under 24."""
    import subprocess
    import time
    while True:
        games = subprocess.run(["pgrep", "-x", "cm0102_recomp"], capture_output=True, text=True).stdout.split()
        if os.getloadavg()[0] < 24 and len(games) < 16:
            return
        time.sleep(30)


ire_calendar_run.wait_for_room = wait_for_room


def faults(keep, start=2010):
    legs = ire_calendar_run.logs(keep)
    text = "\n".join(t for _n, t in legs)
    out = []
    changes = [(s, int(d), int(y)) for s, d, y in
               re.findall(r"recomp: season change: entry 27 starts (\d+)/\d+ on day (\d+) of (\d+)", text)]
    if start == 2011:
        for what, update in (("the competitions made", 360), ("the new game made", 65535),
                             ("the last year of the edition", 170)):
            if not re.search(r"recomp: calendar: Russia 2011: the long season \(%s\), [^\n]*update day %d\n" %
                             (what, update), text):
                out.append(f"new game: no entry of the long season ({what}) with update day {update}")
    for want in ((("2011", 360, 2010),) if start == 2010 else ()) + (("2012", 170, 2012),):
        got = [c for c in changes if c == want]
        if len(got) != 1:
            out.append(f"changes: entry 27 starts {want[0]} on day {want[1]} of {want[2]}: {len(got)} times, want 1 "
                       f"(all: {changes})")
    wrong = [c for c in changes if (c[2] == 2011) or (c[2] == 2012 and c[1] != 170)]
    if wrong:
        out.append(f"changes: entry 27 changes in 2011 or on another day of 2012: {wrong}")
    for f, n in (("rus_prm", 44), ("rus_first", 52)):
        m = re.search(r"recomp: calendar: %s 2011: the long season (\d+)((?: \d+/\d+)*)" % f, text)
        if not m or int(m.group(1)) != n:
            out.append(f"long: {f} 2011: {m.group(1) if m else 'no'} dates, want {n}")
            continue
        days = [tuple(int(x) for x in d.split("/")) for d in m.group(2).split()]
        second, autumn = days[-14:], 2 if f == "rus_prm" else 0
        if second[:autumn] != [(322, 2011), (329, 2011)][:autumn]:
            out.append(f"long: {f} 2011: rounds 31 and 32 {second[:2]} are not on 19 and 26 November 2011")
        if any(y != 2012 or not 59 <= d <= 151 for d, y in second[autumn:]):
            out.append(f"long: {f} 2011: the spring dates {second[autumn:]} are not from March to May 2012")
        if any(y != 2011 for _d, y in days[:-14]):
            out.append(f"long: {f} 2011: a first-stage date outside 2011")
    for f, want in (("rus_prm", "after 30, sections 8+8"), ("rus_first", "after 38, sections 8+12")):
        made = re.findall(r"recomp: league sizes: %s split 2011: (after \d+, sections [\d+]+)" % f, text)
        if made != [want]:
            out.append(f"split: {f} 2011: {made}, want [{want!r}]")
    played = {(f, int(e)): int(mt) for f, e, mt in
              re.findall(r"recomp: league sizes: (rus_prm|rus_first) played (\d+): \d+ clubs, (\d+) matches", text)}
    for key, n in ((("rus_prm", 2011), 44), (("rus_first", 2011), 52)):
        if played.get(key) != n:
            out.append(f"played: {key[0]} {key[1]}: {played.get(key)} matches a club, want {n}")
    m = re.search(r"recomp: league sizes: rus_prm template 2012: new (\d+)((?: \d{4}-\d\d-\d\d\+?)*)", text)
    if not m:
        m = re.search(r"recomp: league sizes: rus_prm template 2012: class (\d+)((?: \d{4}-\d\d-\d\d\+?)*)", text)
    dates = m.group(2).split() if m else []
    if not m or int(m.group(1)) != 30 or min(d.rstrip("+") for d in dates) < "2012-06-21" or \
            max(d.rstrip("+") for d in dates) > "2013-05-31":
        out.append(f"calendar: rus_prm 2012: {m.group(1) if m else 'no'} dates "
                   f"{dates[:1] + dates[-1:] if dates else ''}, want 30 from July 2012 to May 2013")
    items = re.findall(r"recomp: season change: news item for (\d+)/\d+ part 1 sent", text)
    for s in set(items):
        if items.count(s) != 1:
            out.append(f"news: {items.count(s)} items for {s}")
    entry = re.compile(r"recomp: calendar: Russia entry at (save|load) on day \d+ of \d+: (.*)")
    for i in range(len(legs) - 1):
        saves = [m.group(2) for m in entry.finditer(legs[i][1]) if m.group(1) == "save"]
        loads = [m.group(2) for m in entry.finditer(legs[i + 1][1]) if m.group(1) == "load"]
        if not saves or not loads or saves[-1] != loads[0]:
            out.append(f"save: {legs[i][0]} saved {saves[-1:] or 'nothing'}, {legs[i + 1][0]} loaded "
                       f"{loads[:1] or 'nothing'}")
    return out


def main(argv):
    if len(argv) < 3 or "--keep" not in argv:
        print(__doc__)
        return 2
    keep = os.path.abspath(soak_run.arg(argv, "--keep"))
    start = int(soak_run.arg(argv, "--start", "2010"))
    last = int(soak_run.arg(argv, "--last", "2013" if "--old-save" in argv else "2012"))
    env = ["--env", "RECOMP_TIER_A=1", "--env", "RECOMP_CALENDAR_LOG=1", "--env", "RECOMP_SEASON_CHANGE_LOG=1",
           "--env", "RECOMP_SIZE_LOG=1"]
    code = 0
    if "--reuse" not in argv:
        for i in range(0, len(env), 2):
            name, value = env[i + 1].split("=", 1)
            soak_run.LEG_ENV[name] = value
        db = soak_run.arg(argv, "--database")
        if not db:
            import rules_report_check as rrc
            db = rrc.season_database(start)
        o = {"program": os.path.abspath(argv[0]), "game": os.path.abspath(argv[1]), "start": start, "last": last,
             "seed": 1, "nations": ["England", "Russia"], "database": os.path.abspath(db), "rules": "on",
             "timeout": int(soak_run.arg(argv, "--timeout", "14400")), "extra": []}
        old = soak_run.arg(argv, "--old-save")
        if old:
            run_new_game = soak_run.new_game_leg

            def old_new_game(o2, work, days):          # the first leg (the save of May 2011) on the 0.7.3 build
                return run_new_game(dict(o2, program=os.path.abspath(old)), work, days)
            soak_run.new_game_leg = old_new_game
        code = ire_calendar_run.run_legs(o, keep, [int(x) for x in soak_run.arg(argv, "--saves", "310").split(",") if x])
    fails = old_faults(keep) if "--old-save" in argv else faults(keep, start)
    for f in fails:
        print("FAIL", f)
    ok = not fails and code == 0
    print(("PASS" if ok else "FAIL") + f" rus_calendar ({keep})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
