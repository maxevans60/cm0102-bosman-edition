#!/usr/bin/env python3
"""The Champions League group draw guard in a game of the original's format (fault F525, box Database.cpp 13126).

Usage: python3 tests/seasons/cl_draw_classic_run.py <cm0102_recomp> <game folder> [--keep <folder>] [--seeds 6]

For each seed a 2001 England game plays to the first Champions League group draw and 110 days on, twice: with the
guard off (RECOMP_DRAW_GUARD=off, the original's draw) and with it on. The checks:
    - no run shows an error box, and no group draw news reads a club with no nation (the box of F525);
    - the guard run logs its line for the draw ("the draw is the original's" or "N picks and M halves changed");
    - where the guard changed nothing, its save is the same as the save with the guard off, byte for byte (the draw
      that the original finishes stays the original's draw);
    - where it changed a draw, the off run has the box and the guard run has none (a draw that the original does not finish).
The many-seed proof of the same rules is ctest -R cl_draw_halves (the original draw and the guard on 100000 sets of clubs).
The long game of the fault (2007/08, seed 4, regen_fixes off) is a 64 MB save: it stays in run-logs/086-s2-crash132.
"""
import concurrent.futures
import hashlib
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import soak_run as s  # noqa: E402

GUARD = "recomp: uefa: Champions League group draw guard:"


def one(program, game, keep, seed, mode):
    if mode == "off":
        s.LEG_ENV.update({"RECOMP_DRAW_GUARD": "off"})
    o = {"program": program, "game": game, "keep": keep, "start": 2001, "last": 2002, "seed": seed, "nations": ["England"],
         "database": None, "rules": "on", "days": 365, "timeout": 1800, "extra": [], "checkpoints": 0}
    work = os.path.join(keep, f"seed{seed}-{mode}")
    code, took, box = s.new_game_leg(o, work, 110)
    with open(os.path.join(work, "stderr.txt"), encoding="latin-1") as f:
        log = f.read()
    save = os.path.join(work, "user", "samesave.sav")
    digest = None
    if os.path.exists(save):
        with open(save, "rb") as f:
            digest = hashlib.md5(f.read()).hexdigest()
    print(f"RESULT {seed} {mode} {box or ''}|{digest}|{'|'.join(l[len(GUARD):].strip() for l in log.splitlines() if l.startswith(GUARD))}")
    return 0


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    if "--one" in argv:                                    # a child: one game
        i = argv.index("--one")
        return one(program, game, argv[i + 3], int(argv[i + 1]), argv[i + 2])
    keep = os.path.abspath(argv[argv.index("--keep") + 1]) if "--keep" in argv else tempfile.mkdtemp(prefix="cl_draw_classic_")
    seeds = int(argv[argv.index("--seeds") + 1]) if "--seeds" in argv else 6
    jobs = [(seed, mode) for seed in range(1, seeds + 1) for mode in ("off", "on")]

    def run(job):
        r = subprocess.run([sys.executable, os.path.abspath(__file__), program, game, "--one", str(job[0]), job[1], keep],
                           capture_output=True, text=True)
        line = [l for l in r.stdout.splitlines() if l.startswith("RESULT ")]
        return job, line[0] if line else None, (r.stdout + r.stderr)[-300:]

    fails = []
    results = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=6) as ex:
        for job, line, tail in ex.map(run, jobs):
            if line is None:
                fails.append(f"seed {job[0]} {job[1]}: the game run gave no RESULT line (no stderr.txt or it failed): {tail.strip()}")
            else:
                results[job] = line.split(" ", 3)[3]
    for seed in range(1, seeds + 1):
        if (seed, "off") not in results or (seed, "on") not in results:
            continue
        box_off, rest_off = results[(seed, "off")].split("|", 1)
        box_on, rest_on = results[(seed, "on")].split("|", 1)
        dig_off, _ = rest_off.split("|", 1)
        dig_on, guard_log = rest_on.split("|", 1)
        if box_on:
            fails.append(f"seed {seed}: the guard run shows a box: {box_on}")
        if not guard_log:
            fails.append(f"seed {seed}: the guard run has no guard line for the draw")
        changed = "changed" in guard_log and "original's" not in guard_log
        if not changed and not box_off and dig_off != dig_on:
            fails.append(f"seed {seed}: the guard changed nothing and the save differs from the save with the guard off")
        if changed and not box_off:
            print(f"seed {seed}: the guard changed a draw that the original finishes ({guard_log}): see the review of F525")
            fails.append(f"seed {seed}: the guard changed a draw that the original finishes")
        print(f"seed {seed}: off '{box_off or 'no box'}', on '{box_on or 'no box'}', guard: {guard_log or '-'}, "
              f"saves {'equal' if dig_off == dig_on else 'differ'}")
    for f in fails:
        print("FAIL", f)
    print("PASS" if not fails else "FAILED")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
