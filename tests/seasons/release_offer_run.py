#!/usr/bin/env python3
"""A human release of a player under a part-exchange offer (issue 132, fault F435, original-faults group
release_offers, tools/recomp/original_faults.py at 0x4e5670).

Usage:
    python3 tests/seasons/release_offer_run.py <cm0102_recomp> <game folder> --checkpoints <folder> --year <Y>
        --keep <folder> [--keep-faults | --any] [--env NAME=VALUE ...]

The run is one fan-out leg (tests/seasons/fanout_run.py) from cp-<Y>.sav with RECOMP_TEST_RELEASE=1. At the first
human turn with an open offer that carries part-exchange players, the runtime (release_test_turn,
src/recomp_rt/win/original_faults.c) releases the player of that offer as the "terminate contract" dialog does
(0x4e5610). The monkey has no terminate action, so this makes the state of a human release.

The checks: the test release line is there. With the fix, the release line "his offers are cancelled" is there and
no line "crash site 0x84aebb" comes. --keep-faults runs with RECOMP_ORIGINAL_FAULTS=keep:release_offers: it passes
only when the crash site 0x84aebb is reached after the release (the fault of the original).

--any runs with RECOMP_TEST_RELEASE=any: the test takes the first open offer of any kind and the fix cancels the
offers of its player (cancel_offers_for_released_player 0x8df9b0), so that the cancel runs in a game where no
part-exchange offer is open (they need a human club). It passes when the release and cancel lines are there, the
crash site is not reached and the leg ends ok with no box.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TEST = re.compile(r"recomp: test release: staff (\d+) of club (\d+) '([^']*)', offer of club (\d+), day (\d+) of (\d+)")
FIXED = re.compile(r"recomp: release: staff (\d+): his offers are cancelled")
SITE = re.compile(r"recomp: crash site 0x84aebb reached, day (-?\d+), year (-?\d+)")


def arg(argv, name, default=None):
    return argv[argv.index(name) + 1] if name in argv else default


def main(argv):
    if len(argv) < 3 or "--checkpoints" not in argv or "--year" not in argv or "--keep" not in argv:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    year, keep = int(arg(argv, "--year")), os.path.abspath(arg(argv, "--keep"))
    keep_faults, any_offer = "--keep-faults" in argv, "--any" in argv
    cmd = [sys.executable, os.path.join(HERE, "fanout_run.py"), program, game, "--checkpoints",
           os.path.abspath(arg(argv, "--checkpoints")), "--keep", keep, "--first", str(year), "--last", str(year),
           "--available", "--games", "1", "--max-games", "1",
           "--env", "RECOMP_TEST_RELEASE=" + ("any" if any_offer else "1")]
    if keep_faults:
        cmd += ["--env", "RECOMP_ORIGINAL_FAULTS=keep:release_offers"]
    for i, a in enumerate(argv):
        if a == "--env":
            cmd += ["--env", argv[i + 1]]
    subprocess.run(cmd)
    log = os.path.join(keep, f"leg{year}", "stderr.txt")
    text = open(log, errors="replace").read() if os.path.exists(log) else ""
    test, fixed, site = TEST.search(text), FIXED.search(text), SITE.search(text)
    fails = []
    if not test:
        fails.append("no test release line in " + log)
    else:
        print("test release: staff %s of club %s '%s', offer of club %s, day %s of %s" % test.groups())
        if keep_faults:
            if not site:
                fails.append("the fault did not show: no crash site 0x84aebb after the release")
            else:
                print("crash site 0x84aebb reached on day %s of %s (the original's fault)" % site.groups())
        else:
            if not fixed or fixed.group(1) != test.group(1):
                fails.append("no line that the player's offers are cancelled")
            if site:
                fails.append("crash site 0x84aebb reached on day %s of %s" % site.groups())
    table = os.path.join(keep, "fanout.tsv")
    rows = [l.split("\t") for l in open(table).read().splitlines()[1:]] if os.path.exists(table) else []
    if not any(r[0] == str(year) and r[2] == "ok" for r in rows):
        fails.append(f"the leg {year} did not end ok ({table})")
    for f in fails:
        print("FAIL  " + f)
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
