#!/usr/bin/env python3
"""Spain's third tier play-offs across a save (0.7.4 slice 11, items P20 and P21; season_spa_playoffs.c).

Usage:
    python3 tests/seasons/spa_playoffs_run.py <cm0102_recomp> <game folder> [--keep <folder>] [--only p20,p21one,p21]
        [--p21-days n] [--s14-days n]

Each case starts a game with Spain and its third tier (RECOMP_TEST_EXTRA) and changing rules on, and saves in the
middle of the play-off: after its first round is drawn and before the round whose clubs come later is drawn. A second
program loads that save and plays on past the season change.
    p20  2010 (September 2010 database), save 314 game days after the start (May 2011). Before the save: the line of
         the group winners' ties and the route. After the load: round 2 and the title final drawn, round 3 drawn, two
         more clubs go up (four in all), the title final's winner takes the honours
    p21one  2021 (one match at neutral grounds), save 312 game days after the start (May 2022). After the load: the
         finals drawn, two clubs go up, the title final's winner takes the honours
    p21  2025 (December 2025 database), save 311 game days after the start (May 2026). Before the save: the line of
         the cross-group play-off. After the load: the finals drawn, two clubs go up
    s14  2020 (the subgroups season, S14), save in the second phase (--s14-days game days after the start). Before the
         save: the 102 clubs in the five real groups, phase 1 of each (subgroups of 10 and 10, or 11 and 10 in groups 2
         and 3) and phase 2 made (sections of 6, 6 and 8, or 6, 7 and 8). After the load: the play-off of the promotion
         groups and its round 2 drawn, four clubs go up. A save in phase 2 must keep the sections (the state bytes of the
         rows) and the table order: each group's line of its rows' sections in table order once when phase 2 is made and
         once on the first day after the load (10 lines)
    s14old  2020, a save of the 0.7.3 build (four groups of 20) before the play-offs, loaded by this build, which plays the
         class's play-off groups and relegation play-off to the end of the season: 2021/22 starts with 40 clubs
    p18old  2016 (October 2016 database), a save of the 0.7.3 build (RECOMP_REF073) during the Segunda's play-off of
         four (drawn on day 154 of 2017; v0.7.3 season_playoffs.c dates the semi-finals' legs 3 and 7 days after the
         draw, so the save on day 160 falls between them), loaded by this build, which plays the rest of that play-off
         with the ladder's code of P18: its final is drawn and won, and 2017/18 sets up the ladder. Before the save no
         line of 2017/18 and no line of a play-off that ended (v0.7.3 writes its round lines only with
         RECOMP_PLAYOFF_LOG; its fallback lines say "goes up"). That the winner of a ladder goes up is the format-row
         check's proof (the rules report's club lines)
The checks of each run: code 0, no message box, no line "FAULT" of the file. Exit code 1 on a failure. A case takes
about 40 minutes.
"""
import os
import re
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))

# The 0.7.3 reference build (tag v0.7.3), for the save of an earlier build (p18old).
REF073 = os.environ.get("RECOMP_REF073", "/Users/max/Projects/cm0102/run-logs/0.7.4-lead/ref073/build/cm0102_recomp")

CASES = {
    "p20": dict(year=2010, save=314, play=70,
                first=[r"spa playoffs: 2010: group winners' ties and the route \(P20\)"],
                after=[r"spa playoffs: 2010: round 2 drawn", r"spa playoffs: 2010: the title final drawn",
                       r"spa playoffs: 2010: round 3 drawn", r"spa playoffs: 2010: .* wins the title final, the honours"],
                up=4),
    "p21one": dict(year=2021, save=312, play=70,
                   first=[r"spa playoffs: 2021: cross-group play-off .* legs 1"],
                   after=[r"spa playoffs: 2021: the finals drawn", r"spa playoffs: 2021: .* wins the title final, the honours"],
                   up=2),
    "s14": dict(year=2020, save=0, play=120,
                first=[r"spa groups: 102 clubs dealt, groups of 20, 21, 21, 20 and 20, 102 in the group of the real",
                       r"subgroups: spa_second_b 2020 .*: phase 2 made on day \d+, sections 6\+7\+8"],
                count=[(r"subgroups: spa_second_b 2020 .*: phase 1, subgroups of 10 and 10", 3),
                       (r"subgroups: spa_second_b 2020 .*: phase 1, subgroups of 11 and 10", 2),
                       (r"subgroups: spa_second_b 2020 .*: phase 2 made on day \d+, sections 6\+6\+8", 3),
                       (r"subgroups: spa_second_b 2020 .*: phase 2 made on day \d+, sections 6\+7\+8", 2),
                       (r"subgroups: spa_second_b 2020: table order by section 0{6}1{6}2{8}\n", 6),
                       (r"subgroups: spa_second_b 2020: table order by section 0{6}1{7}2{8}\n", 4)],
                every=[(r"subgroups: spa_second_b 2020: table order by section \S*", r".* 0{6}1{6,7}2{8}$")],
                after=[r"spa playoffs: 2020: the play-off of the promotion groups \(S14\), 16 clubs",
                       r"spa playoffs: 2020: round 2 of the play-off of the promotion groups drawn"],
                up=4),
    "s14old": dict(year=2020, save=290, play=130, first_program=REF073,
                   first=[],
                   after=[r"new divisions: spa_second_b 2021: .* 40 clubs"],
                   not_first=[r"spa groups: ", r"new divisions: spa_second_b 2021"],
                   count=[(r"subgroups: spa_second_b 2020: 6 days for 2 and 4 rounds", 4)],   # the class's play-off groups
                   up=None),
    "p18old": dict(year=2016, save=328, play=70, first_program=REF073,
                   first=[r"playoffs: spa_second 2016: play-off of places 3, 4, 5 and 6 drawn on day \d+"],
                   after=[r"ladder: spa_second 2016: play-off round 2 tie 1:",
                          r"ladder: spa_second 2016: play-off won by", r"ladder: spa_second 2017: places 3 to 6"],
                   not_first=[r"(playoffs|ladder): spa_second 2017: places 3 to 6", r"spa_second 2016: .*goes up",
                              r"spa_second 2016: play-off won by"],
                   up=None),
    "p21": dict(year=2025, save=0, play=70,
                first=[r"spa playoffs: 2025: cross-group play-off of the 2nd to 5th \(P21\)"],
                after=[r"spa playoffs: 2025: the finals drawn"],
                up=2),
}


def read(work):
    path = os.path.join(work, "stderr.txt")
    return open(path, encoding="latin-1").read() if os.path.exists(path) else ""


def checks(log, where, wanted):
    fails = [f"{where}: {x.strip()}" for x in log.split("\n") if "recomp: message box from" in x or "FAULT" in x]
    fails += [f"{where}: no line '{w}'" for w in wanted if not re.search(w, log)]
    return fails


def case(name, c, program, game, work):
    import rules_report_check as rrc
    import club_world_check as cwc
    again = os.path.join(work, "again")
    db = rrc.run_database([], c["year"], os.path.join(work, "owndb"))
    first_program = c.get("first_program") or program
    if not os.path.exists(first_program):
        return [f"{name}: no program {first_program} for the save"]
    code, _ = rrc.run(first_program, game, c["year"] + 1, c["year"], db, ["England", "Spain"], ["spain"], work, 7200,
                      {"changing_rules": "on"}, {"RECOMP_SAVE_AFTER_DAYS": str(c["save"])})
    save = os.path.join(work, "user", "samesave.sav")
    first = read(work)
    fails = checks(first, f"{name} first", c["first"])
    if not os.path.exists(save):
        return fails + [f"{name} first: no save (code {code}, {work})"]
    for w in c["after"]:
        if re.search(w, first):
            fails.append(f"{name} first: '{w}' came before the save, so the save is not in the middle of the play-off")
    for w in c.get("not_first", []):
        if re.search(w, first):
            fails.append(f"{name} first: '{w}' came before the save (the other build's form of the play-off's end)")
    os.makedirs(again, exist_ok=True)
    shutil.copyfile(save, os.path.join(again, "spa.sav"))
    r, saved = cwc.load_and_play(program, game, os.path.join(again, "spa.sav"), again, c["play"], timeout=5400)
    log = read(again)
    if (r.returncode if saved else (r.returncode or 1)) != 0:
        fails.append(f"{name} load: the second run ended with code {r.returncode} ({again})")
    fails += checks(log, f"{name} load", c["after"])
    up = len(re.findall(r"spa playoffs: %d: .* goes up" % c["year"], first + log))
    for pattern, want in c.get("count", []):
        got = len(re.findall(pattern, first + log))
        if got != want:
            fails.append(f"{name}: {got} lines '{pattern}', want {want}")
    for pattern, must in c.get("every", []):        # each such line, also one written again after a refill
        for line in re.findall(pattern, first + log):
            if not re.match(must, line):
                fails.append(f"{name}: '{line}' does not keep each section together")
    if c["up"] is not None and up != c["up"]:
        fails.append(f"{name}: {up} clubs went up through the play-off, not {c['up']}")
    return fails


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    import rules_report_check as rrc
    program, game = os.path.abspath(argv[0]), os.path.abspath(argv[1])
    keep = rrc.arg(argv, "--keep", None)
    only = rrc.arg(argv, "--only", "p20,p21one,p21").split(",")
    CASES["p21"]["save"] = int(rrc.arg(argv, "--p21-days", "311"))
    CASES["s14"]["save"] = int(rrc.arg(argv, "--s14-days", "280"))
    root = os.path.abspath(keep) if keep else tempfile.mkdtemp(prefix="cm0102-spa-playoffs-")
    fails = []
    for name in only:
        fails += case(name, CASES[name], program, game, os.path.join(root, name))
    for f in fails:
        print("FAIL", f)
    print(("FAIL" if fails else "PASS") + f" Spain's third tier play-offs across a save ({root})")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
