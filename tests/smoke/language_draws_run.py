#!/usr/bin/env python3
"""The draws of the added competitions in a game with the names in another language (issues 243 and 244).

Usage:
    python3 tests/smoke/language_draws_run.py <cm0102_recomp> <game folder> [--keep <folder>] [--only a,b]
        [--database <folder of the October 2026 database>]

Each run is a new 3.9.68 game of 2001/02 with changing rules on, seed 1, Tier A and turbo, to June 2003 with the
daily checks on. It passes the draws of 7 September 2002, 12 October 2002 and 12 February 2003. About a minute
each, one game at a time:
    english    the reference
    french     no box, no failed draw, no check failure, and the same groups on the same days as in English
    portuguese the same
    failed     English with RECOMP_TEST_CHAIN_FAIL=new_acn_qual, which stops that draw after its first group: the
               fixtures of the half-made cup go again, so no box comes

With --database, two more runs make a new 2026/27 game of that database with all leagues, to the first turn:
    clubs-english and clubs-italian must move the same clubs: the same "club moves" log lines, and every club in
    the same division.
"""
import os
import re
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
for d in (HERE, os.path.join(HERE, "..", "seasons"), os.path.join(HERE, "..", "seasons", "future"),
          os.path.join(HERE, "..", "fixtures")):
    sys.path.insert(0, d)
import fixtures  # noqa: E402
import lng_fit_run  # noqa: E402
import rules_report_check as rrc  # noqa: E402
import smoke_run  # noqa: E402
import soak_run  # noqa: E402

# The language values of game.cfg (season_english.c): 0 is the English of a first start.
RUNS = {"english": 0, "french": 2, "portuguese": 9, "failed": 0}
GROUP = re.compile(r"^recomp: club chain: (\S+ \d+ group .*? days from [\d.]+):")
BAD = ("recomp: message box from", "recomp: check failed", "call to 0 from")


def play(program, game, work, name):
    user = os.path.join(work, name, "user")
    os.makedirs(user, exist_ok=True)
    fixtures.write_settings(user, "classic", [("changing_rules", "on")])
    lng_fit_run.wait_room()
    if not lng_fit_run.language_cfg(program, game, user, RUNS[name]):
        return None, [], ["no game.cfg"]
    league_steps = rrc.league_steps

    def steps(nations, extra):
        s = [x for x in league_steps(nations, extra) if x not in lng_fit_run.SETTINGS + [smoke_run.SETTINGS_WAIT]]
        if name == "portuguese":        # its manager menu has Go on Holiday at another place
            s = [x.replace("150 427 | 199 474", "150 385") for x in s]
        return s

    env = {"RECOMP_TIER_A": "1", "RECOMP_CHECKS": "1"}
    if name == "failed":
        env["RECOMP_TEST_CHAIN_FAIL"] = "new_acn_qual"
    saved = {k: os.environ.get(k) for k in env}
    os.environ.update(env)
    soak_run.LEG_ENV["RECOMP_TURBO"] = "1"
    rrc.league_steps = steps
    options = {"program": program, "game": game, "rules": "on", "database": None, "seed": 1, "start": 2001,
               "last": 2002, "nations": ["England"], "extra": [], "timeout": 3600}
    try:
        lng_fit_run.wait_room()
        code, _, box = soak_run.new_game_leg(options, os.path.join(work, name), 0)
    finally:
        rrc.league_steps = league_steps
        for k, v in saved.items():
            os.environ.pop(k, None) if v is None else os.environ.__setitem__(k, v)
    with open(os.path.join(work, name, "stderr.txt"), encoding="latin-1") as f:
        lines = f.read().splitlines()
    problems = [l[:160] for l in lines if any(b in l for b in BAD)]
    if code != 0 or box:
        problems.append(f"code {code}, box {box}")
    return code, lines, problems


def clubs(program, game, work, name, language, database):
    """A new game up to the state dump of its first human turn. The dump "create" comes before the club moves
    (database_trim_staff_tables 0x524d70), so it shows none. Returns (club log lines, divisions, problems)."""
    out = os.path.join(work, name)
    user, home, shots = soak_run.folders(out)
    fixtures.write_settings(user, "classic", [("changing_rules", "on")])
    lng_fit_run.wait_room()
    if not lng_fit_run.language_cfg(program, game, user, language):
        return [], {}, ["no game.cfg"]
    soak_run.settings(user, "on", database)
    steps = [x for x in rrc.league_steps(["all"], []) if x not in lng_fit_run.SETTINGS + [smoke_run.SETTINGS_WAIT]]
    dump = os.path.join(out, "dump")
    env = soak_run.leg_env(program, game, user, home, shots, steps, 2026, os.path.join(out, "report.tsv"),
                           {"RECOMP_START_SEASON": "2026", "RECOMP_STATE_DUMP": dump, "RECOMP_CLUB_LOG": "1"})
    log, done = os.path.join(out, "stderr.txt"), os.path.join(dump, "start-2026", "done.txt")
    lng_fit_run.wait_room()
    with open(log, "w") as f:
        p = subprocess.Popen([program, "--game", game, "-seed", "1"], env=env, stdout=subprocess.DEVNULL, stderr=f)
        start = time.time()
        while p.poll() is None and not os.path.exists(done) and time.time() - start < 3600:
            time.sleep(5)
        if p.poll() is None:
            p.kill()            # our own game, by its handle
            p.wait()
    if not os.path.exists(done):
        return [], {}, ["no new game"]
    with open(log, encoding="latin-1") as f:
        lines = f.read().splitlines()
    problems = [l[:160] for l in lines if any(b in l for b in BAD)]
    with open(os.path.join(dump, "start-2026", "clubs.tsv"), encoding="latin-1") as f:
        divisions = {r.split("\t")[1]: r.split("\t")[5] for r in f.read().splitlines()[1:]}
    moves = [l for l in lines if l.startswith("recomp: club moves") and ".tsv" not in l]
    return moves, divisions, problems


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    opt = lambda name, default: argv[argv.index(name) + 1] if name in argv else default  # noqa: E731
    keep = opt("--keep", None)
    work = os.path.abspath(keep) if keep else tempfile.mkdtemp(prefix="language-draws-")
    database = opt("--database", None)
    names = [x for x in opt("--only", ",".join(RUNS)).split(",") if x in RUNS]
    english, failures = None, 0
    if database:
        reference = None
        for name, language in (("clubs-english", 0), ("clubs-italian", 4)):
            moves, divisions, problems = clubs(program, game, work, name, language, os.path.abspath(database))
            if reference is None:
                reference = moves, divisions
                if not moves:
                    problems.append("no club move")
            elif (moves, divisions) != reference:
                other = sum(1 for k in reference[1] if divisions.get(k) != reference[1][k])
                problems.append(f"{other} clubs in another division than in English: {moves[-1:]}")
            print(f"{name}: {len(divisions)} clubs: {'FAIL' if problems else 'pass'}")
            for p in problems[:8]:
                print("   ", p[:300])
            failures += bool(problems)
    for name in names:
        _, lines, problems = play(program, game, work, name)
        groups = sorted(m.group(1) for m in map(GROUP.match, lines) if m)
        failed = [l for l in lines if "FAILED (" in l]
        removed = [l for l in lines if l.startswith("recomp: orphan fixture removed")]
        if name == "failed":
            if not failed:
                problems.append("the test switch stopped no draw")
            if not removed:
                problems.append("no half-made fixture was removed")
        else:
            problems += [l[:160] for l in failed + removed]
            if not groups:
                problems.append("no group was drawn")
            if name == "english":
                english = groups
            elif english is not None and groups != english:
                other = sorted(set(english) ^ set(groups))
                problems.append(f"{len(groups)} groups, English {len(english)}: {other[:4]}")
        print(f"{name}: {len(groups)} groups: {'FAIL' if problems else 'pass'}")
        for p in problems[:8]:
            print("   ", p)
        failures += bool(problems)
    print(f"work folder: {work}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
