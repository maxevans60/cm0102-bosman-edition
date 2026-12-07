#!/usr/bin/env python3
"""Tie rules, bench and substitutes by season (0.7.4 slice 7, issues 223 and 224, decision L11).

Usage:
    python3 tests/seasons/tie_rules_run.py <cm0102_recomp> <game folder> [--only <name>,...] [--jobs n]
        [--keep <folder>]

Each run is a season jump of tests/seasons/rules_report_check.py with changing rules off (the start season's rules
stay), RECOMP_SEASON_SUBS_LOG=fixtures and RECOMP_SEASON_TIES_LOG=1 (a line for each round, changed or kept). The runs:
    cl2002   Summer 2002 (own database), England, the season 2002/03: the UEFA silver goal plays as full extra time,
             so the Champions League final (round code 150, a knockout stage of the original's 13) loses the golden
             goal bit, and so does the UEFA Cup final
    cl2004   Summer 2004, England, the season 2004/05: no golden goal in the Champions League final (issue 223)
    cl2026   October 2026, England, the season 2026/27: no golden goal in the Champions League final (the forum
             report of issue 223 on the October 2026 database)
    bel2026  October 2026, Belgium, the season 2026/27 (issues 223, 224 and 228): the Belgian Cup semi-finals (two
             legs, round code 130) have no away goals rule, and every Belgian Cup fixture (RECOMP_SEASON_SUBS_LOG=
             fixtures, at least 100) packs 5 substitutes used and the engine's 9 on the bench
    bel2026-on  the same with changing rules on
The checks of each run: the jump ends with code 0 and shows no message box of the game; the log lines of
src/recomp_rt/win/season_ties.c and season_kind_subs.c named above. A run takes about 15 to 40 minutes on a loaded
machine. --jobs (default 1, at most 4).
"""
import concurrent.futures
import os
import re
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rules_report_check as rrc  # noqa: E402
import uefa_formats_run as ufr  # noqa: E402

DB = "/Users/max/Projects/cm0102/test-fixtures/databases"
ENV = {"RECOMP_SEASON_SUBS_LOG": "fixtures", "RECOMP_SEASON_TIES_LOG": "1"}


def tie_lines(log, file, season):
    """The ties lines of a file and season: (round code, legs, first word, deciding word, text) after the change,
    or as kept (text "kept")."""
    key = f"{season}/{(season + 1) % 100:02d}"
    head = rf"recomp: ties: {re.escape(file)} {key} round \d+ \(code (-?\d+), (\d) legs?\): flags "
    changed = re.compile(head + r"\S+ \S+ \S+ -> ([0-9a-f]{4}) ([0-9a-f]{4}) [0-9a-f]{4} \((.*)\)")
    kept = re.compile(head + r"([0-9a-f]{4}) ([0-9a-f]{4}) [0-9a-f]{4} kept")
    out = [(int(m.group(1)), int(m.group(2)), int(m.group(3), 16), int(m.group(4), 16), m.group(5))
           for m in changed.finditer(log)]
    return out + [(int(m.group(1)), int(m.group(2)), int(m.group(3), 16), int(m.group(4), 16), "kept")
                  for m in kept.finditer(log)]


def jump(name, work, season, database, nations, own_tmp=None, options=None):
    def body(program, game):
        db = database
        if db is None:
            db = rrc.run_database([], season, own_tmp)
        code, _ = rrc.run(program, game, season, season, db, nations, [], work, 14400, options, ENV)
        found, log = ufr.boxes(work)
        fails = [] if code == 0 else [f"{name}: the jump ended with code {code}"]
        fails += [f"{name}: message box {b}" for b in found]
        if "rules table: none" in log or not re.search(r"rules table: \d+ rows", log):
            fails.append(f"{name}: the game read no rules table")
        return fails, log
    return body


def golden_final(name, log, season, word):
    lines = [t for t in tie_lines(log, "european_cup", season) if t[0] == 150]
    if not lines:
        return [f"{name}: no ties line for the Champions League final (code 150) of {season}"]
    fails = []
    for code, _legs, first, deciding, text in lines:
        if first & 0x80 or deciding & 0x80:
            fails.append(f"{name}: the final keeps the golden goal bit ({first:04x} {deciding:04x})")
        if text != "kept" and f"golden goal {word}" not in text:
            fails.append(f"{name}: final line says {text!r}, want golden goal {word}")
    return fails


def run_cl(name, season, word, database=None):
    def run(program, game, work):
        with tempfile.TemporaryDirectory(prefix="cm0102-ties-db-") as tmp:
            fails, log = jump(name, work, season, database, ["England"], tmp)(program, game)
        fails += golden_final(name, log, season, word)
        if season == 2002:        # the UEFA Cup final of 2002/03 (silver goal) loses the bit too
            ucf = [t for t in tie_lines(log, "uefa_cup", season) if t[0] == 150]
            if not ucf or any(t[2] & 0x80 for t in ucf):
                fails.append(f"{name}: the UEFA Cup final of 2002/03: {ucf or 'no ties line'}")
        print(f"{name}: {len(tie_lines(log, 'european_cup', season))} Champions League rounds changed")
        return fails
    return run


def run_bel(name, changing_rules):
    def run(program, game, work):
        season = 2026
        fails, log = jump(name, work, season, os.path.join(DB, "October 2026"), ["Belgium"],
                          options={"changing_rules": changing_rules})(program, game)
        semis = [t for t in tie_lines(log, "bel_fa_cup", season) if t[1] == 2]
        if not semis:
            fails.append(f"{name}: no ties line for a two-legged round of the Belgian Cup in 2026/27")
        for code, _legs, _first, deciding, text in semis:
            if not deciding & 0x4 or (text != "kept" and "away goals off" not in text):
                fails.append(f"{name}: Belgian Cup round code {code}: away goals not off ({deciding:04x}, {text!r})")
        # Issue 228: every fixture of the Belgian Cup 2026/27, its knockout stages too, packs 9 named and 5 used.
        words = re.findall(r"season subs fixture: bel_fa_cup 2026/27 bench (\d+) used (\d+)", log)
        wrong = sorted({w for w in words if w != ("9", "5")})
        if len(words) < 100 or wrong:
            fails.append(f"{name}: Belgian Cup 2026/27 fixtures: {len(words)}, with a bench and used other than 9 "
                         f"and 5: {wrong}")
        print(f"{name}: {len(words)} Belgian Cup fixtures of 2026/27")
        return fails
    return run


RUNS = {"cl2002": run_cl("cl2002", 2002, "silver goal, played as full extra time"),
        "cl2004": run_cl("cl2004", 2004, "none"),
        "cl2026": run_cl("cl2026", 2026, "none", os.path.join(DB, "October 2026")),
        "bel2026": run_bel("bel2026", "off"),
        "bel2026-on": run_bel("bel2026-on", "on")}


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    only = rrc.arg(argv, "--only")
    names = only.split(",") if only else list(RUNS)
    jobs = min(4, int(rrc.arg(argv, "--jobs", "1")))
    keep = rrc.arg(argv, "--keep")
    root = os.path.abspath(keep) if keep else tempfile.mkdtemp(prefix="cm0102-ties-")
    fails = []
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        futures = {pool.submit(RUNS[n], program, game, os.path.join(root, n)): n for n in names}
        for f in concurrent.futures.as_completed(futures):
            got = f.result()
            print(f"{futures[f]}: {'PASS' if not got else 'FAIL'}")
            fails += got
    for f in fails:
        print("FAIL", f)
    print(f"tie_rules_run: {'PASS' if not fails else 'FAIL'} ({len(names)} runs, work in {root})")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
