#!/usr/bin/env python3
"""The engine rows of the national cups, part 1, across a save (0.7.4 slice 23, issue 142; the rows in
tools/seasons/cup_formats/den.tsv, rus.tsv, tur.tsv and jap.tsv, docs/research/2026-12-02-cups-part1-rows.md).

Usage:
    python3 tests/seasons/cups_part1_run.py <cm0102_recomp> <game folder> [--keep <folder>] [--year 2016]
        [--save-days n] [--play-days n] [--reuse]

The first program starts a game of --year (default 2016, its own database) with Denmark, Russia, Turkey and Japan and
changing rules on, and saves --save-days game days after the start (default 130). A second program loads that save
and plays --play-days (default 260) into the next editions. The checks:
    first   the first run ends with the save and no message box, and the engine built the editions of the start year
            that an engine row holds (the Danish Cup, the Russian Cup, the Emperor's Cup) with the row's rounds and
            the class's clubs;
    load    the second run ends with code 0 and no message box;
    next    after the load the engine builds the next editions, the Turkish Cup of 2017/18 too (its 2016/17
            edition plays the group code of 0.6.0, season_cup_groups.c). A cup starts its next edition only when its
            stages are complete, so this line also shows that the edition before it ended.
    none    no line "cup engine: ... not applied" for these cups.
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

import cup_engine_run as cer  # noqa: E402

NATIONS = ["Denmark", "Russia", "Turkey", "Japan"]
FILES = ("den_cup", "rus_cup", "tur_cup", "jap_emp_cup")
# The engine line of an edition: the rows of the cup table (a Cup class keeps its clubs: den 92, rus 48, tur 64,
# jap_emp 80).
ROWS = {
    2016: [("den_cup 2016/17", r"7 rounds, 92 clubs"), ("rus_cup 2016/17", r"9 rounds, 48 clubs"),
           ("jap_emp_cup 2016/17", r"7 rounds, 80 clubs")],
    2017: [("den_cup 2017/18", r"7 rounds, 92 clubs"), ("rus_cup 2017/18", r"9 rounds, 48 clubs"),
           ("tur_cup 2017/18", r"9 rounds, 64 clubs"), ("jap_emp_cup 2017/18", r"7 rounds, 80 clubs")],
    2025: [("den_cup 2025/26", r"7 rounds, 92 clubs"), ("jap_emp_cup 2025/26", r"7 rounds, 80 clubs")],
    2026: [("den_cup 2026/27", r"7 rounds, 92 clubs"), ("tur_cup 2026/27", r"9 rounds, 64 clubs"),
           ("jap_emp_cup 2026/27", r"7 rounds, 80 clubs")],
}


def not_applied(log, where):
    return [f"{where}: {x.strip()}" for x in log.split("\n")
            if "recomp: cup engine: " in x and "not applied" in x and any(f in x for f in FILES)]


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    import rules_report_check as rrc
    import club_world_check as cwc
    program, game = os.path.abspath(argv[0]), os.path.abspath(argv[1])
    keep = rrc.arg(argv, "--keep", None)
    year = int(rrc.arg(argv, "--year", "2016"))
    save_days = int(rrc.arg(argv, "--save-days", "130"))
    play_days = int(rrc.arg(argv, "--play-days", "260"))
    if year not in ROWS or year + 1 not in ROWS:
        print(f"--year must be one of {', '.join(str(y) for y in ROWS if y + 1 in ROWS)}")
        return 2
    work = os.path.abspath(keep) if keep else tempfile.mkdtemp(prefix="cm0102-cups-part1-")
    again = os.path.join(work, "again")
    if "--reuse" not in argv:
        db = rrc.run_database([], year, os.path.join(work, "owndb"))
        code, _ = rrc.run(program, game, year + 1, year, db, NATIONS, [], work, 7200,
                          {"changing_rules": "on"}, {"RECOMP_SAVE_AFTER_DAYS": str(save_days)})
        if code != 0 and not os.path.exists(os.path.join(work, "user", "samesave.sav")):
            print(f"FAIL first: the run ended with code {code} and no save ({work})")
            return 1
    log = cer.read(work)
    fails = cer.boxes(log, "first") + cer.engine_lines(log, ROWS[year], "first") + not_applied(log, "first")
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
        log = cer.read(again)
        if code != 0:
            fails.append(f"load: the second run ended with code {code} ({again})")
        fails += cer.boxes(log, "load") + cer.engine_lines(log, ROWS[year + 1], "next") + not_applied(log, "load")
    for f in fails:
        print("FAIL", f)
    print(("FAIL" if fails else "PASS") + f" national cups part 1 across a save of the {year} start ({work})")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
