#!/usr/bin/env python3
"""The cup engine by season across a save (0.7.4 slice 5, issue 142; src/recomp_rt/win/season_cup_engine.c).

Usage:
    python3 tests/seasons/cup_engine_run.py <cm0102_recomp> <game folder> [--keep <folder>] [--save-days n]
        [--play-days n] [--reuse]

The first program starts a 2025 game (the 2025 database) with Italy, Holland and Belgium and changing rules on, and
saves --save-days game days after the start (default 130: November 2025, inside the knockouts). A second program
loads that save and plays --play-days (default 260: to August 2026) across the finals and into the 2026/27 editions.
The checks:
    first   the first run ends with the save and no message box, and the engine built the 2025/26 editions:
            the Coppa Italia (7 rounds, 44 clubs), the KNVB Cup (8 rounds) and the Belgian Cup (12 rounds);
    load    the second run ends with code 0 and no message box. The Coppa Italia and the KNVB Cup keep their knockout
            in the loaded stage array (season_cup_engine.c, after_constructor), so the season end reads it;
    next    after the load the engine builds the 2026/27 editions: Coppa Italia 7 rounds, KNVB Cup 8 rounds, Belgian
            Cup 11 rounds. A cup starts its next edition only when its stages are complete (all_stages_complete
            0x48ce10 before start_new_season at 0x5d5d1c), so this line also shows that the 2025/26 edition ended.
Exit code 1 on a failure. A run takes about an hour.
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

FIRST = [("ita_cup 2025/26", r"a knockout of 7 rounds, 44 clubs"),
         ("hol_cup 2025/26", r"a knockout of 8 rounds, \d+ clubs"),
         ("bel_fa_cup 2025/26", r"12 rounds, \d+ clubs")]
NEXT = [("ita_cup 2026/27", r"a knockout of 7 rounds, 44 clubs"),
        ("hol_cup 2026/27", r"a knockout of 8 rounds, \d+ clubs"),
        ("bel_fa_cup 2026/27", r"11 rounds, \d+ clubs")]


def read(work):
    path = os.path.join(work, "stderr.txt")
    return open(path, encoding="latin-1").read() if os.path.exists(path) else ""


def engine_lines(log, wanted, where):
    fails = []
    for cup, text in wanted:
        if not re.search(rf"recomp: cup engine: {re.escape(cup)}: {text}", log):
            got = re.findall(rf"recomp: cup engine: {re.escape(cup)}: .*", log)
            fails.append(f"{where}: no engine line '{cup}: {text}' ({got or 'no line'})")
    return fails


def boxes(log, where):
    return [f"{where}: {x.strip()}" for x in log.split("\n") if "recomp: message box from" in x]


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    import rules_report_check as rrc
    import club_world_check as cwc
    program, game = os.path.abspath(argv[0]), os.path.abspath(argv[1])
    keep = rrc.arg(argv, "--keep", None)
    save_days = int(rrc.arg(argv, "--save-days", "130"))
    play_days = int(rrc.arg(argv, "--play-days", "260"))
    year = 2025
    work = os.path.abspath(keep) if keep else tempfile.mkdtemp(prefix="cm0102-cup-engine-")
    again = os.path.join(work, "again")
    if "--reuse" not in argv:
        db = rrc.run_database([], year, os.path.join(work, "owndb"))
        code, _ = rrc.run(program, game, year + 1, year, db, ["Italy", "Holland", "Belgium"], [], work, 7200,
                          {"changing_rules": "on"}, {"RECOMP_SAVE_AFTER_DAYS": str(save_days)})
        if code != 0 and not os.path.exists(os.path.join(work, "user", "samesave.sav")):
            print(f"FAIL first: the run ended with code {code} and no save ({work})")
            return 1
    log = read(work)
    fails = boxes(log, "first") + engine_lines(log, FIRST, "first")
    if not os.path.exists(os.path.join(work, "user", "samesave.sav")):
        fails.append(f"first: no save ({work})")
    if not fails:
        if "--reuse" not in argv:
            os.makedirs(again, exist_ok=True)
            shutil.copyfile(os.path.join(work, "user", "samesave.sav"), os.path.join(again, "cups.sav"))
            r, saved = cwc.load_and_play(program, game, os.path.join(again, "cups.sav"), again, play_days, timeout=5400)
            code = r.returncode if saved else (r.returncode or 1)
        else:
            code = 0
        log = read(again)
        if code != 0:
            fails.append(f"load: the second run ended with code {code} ({again})")
        fails += boxes(log, "load") + engine_lines(log, NEXT, "next")
    for f in fails:
        print("FAIL", f)
    print(("FAIL" if fails else "PASS") + f" cup engine across a save of November 2025 ({work})")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
