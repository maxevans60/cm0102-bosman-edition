#!/usr/bin/env python3
"""load_bench.py <name> <program> <game folder> <save> <days> <work folder> [ENV=VALUE ...]

Loads a save, plays <days> game days on holiday (season jump, fixed clock, seed 1, all nations), saves and ends.
Prints one line: name, exit code, seconds, box, md5 of the end save. The same script runs on the Mac, in a Linux
container and on a rented server (speed track E), so the numbers are of one method. Seconds include the load of the
save (about 35 s) and the write of the end save; compare two machines with the same <days>, or take two runs of
different days and divide the difference of the seconds by the difference of the days.
"""
import hashlib
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
for d in (HERE, os.path.join(HERE, "..", "smoke"), os.path.join(HERE, "..", "fixtures")):
    sys.path.insert(0, d)
sys.dont_write_bytecode = True
import smoke_run  # noqa: E402
import soak_run as sr  # noqa: E402

_sleep = time.sleep
time.sleep = lambda x: _sleep(min(x, 0.5))     # the poll of soak_run.play: a short run ends within a second of its game


def main(argv):
    if len(argv) < 7:
        print(__doc__)
        return 2
    name, prog, game, save, days, work = argv[1], *(os.path.abspath(a) for a in argv[2:5]), int(argv[5]), os.path.abspath(argv[6])
    for a in argv[7:]:
        k, v = a.split("=", 1)
        sr.LEG_ENV[k] = v
    o = dict(program=prog, game=game, start=2001, last=2300, seed=1, nations=["all"], database=None, rules="on",
             timeout=7200, extra=[])
    code, took, box = sr.load_leg(o, work, save, days)
    out = os.path.join(work, "user", smoke_run.SAVE_NAME)
    md5 = hashlib.md5(open(out, "rb").read()).hexdigest() if os.path.exists(out) else "none"
    print(f"{name}\tcode {code}\t{took:.1f}s\tbox {box}\t{md5}", flush=True)
    return 0 if code == 0 and not box else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
