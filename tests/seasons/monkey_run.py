#!/usr/bin/env python3
"""Monkey manager runs (speed track H5): the human manager acts at random each game day through the game's screens
(src/recomp_rt/win/monkey.c, RECOMP_MONKEY=<seed>).

Usage:
    python3 tests/seasons/monkey_run.py <cm0102_recomp> <game folder> <save> --keep <folder> [--seed 1] [--days 365]
        [--actions 3] [--env NAME=VALUE ...] [--replay] [--timeout 14400] [--last 2300]

Each run loads the save (a July checkpoint of a season game, made on holiday) as soak_run.py's load_leg does, plays
--days game days with RECOMP_MONKEY=<seed> and RECOMP_MONKEY_ACTIONS=<actions>, saves and ends. It stops at the
first message box of the game, as the soaks do, and at a stall: no new action line for 10 minutes. The run folder holds stderr.txt, the action log actions.txt (the
"recomp: monkey:" lines) and result.txt.

--replay plays the same days twice with the same seed (folders run1 and run2) and passes when the two action logs
and the two end saves are the same. A box then replays from its seed.
"""
import hashlib
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import soak_run as sr  # noqa: E402
import smoke_run  # noqa: E402

PREFIX = "recomp: monkey:"
STALL = 600         # seconds with no new action line: the game waits for input it will not get


def play(args, env, log, timeout):
    """soak_run.play with a stall check: the monkey acts every game day, so a log with no new action line for
    STALL seconds after the first one is a game that waits on a screen. Returns (code, seconds, box)."""
    start = time.time()
    seen, last = 0, time.time()
    with open(log, "w") as out:
        p = subprocess.Popen(args, env=env, stdout=subprocess.DEVNULL, stderr=out)
        box = None
        while p.poll() is None:
            time.sleep(5)
            box = sr.first_box(log)
            n = len(actions(log))
            if n != seen:
                seen, last = n, time.time()
            stalled = seen and time.time() - last > STALL
            if box or stalled or time.time() - start > timeout:
                p.kill()
                p.wait()
                if stalled and not box:
                    return "stall", time.time() - start, None
                break
    code = p.returncode if not box and time.time() - start <= timeout else ("box" if box else "timeout")
    return code, time.time() - start, box or sr.first_box(log)


def actions(log):
    """The action lines of a log, without the prefix."""
    out = []
    try:
        with open(log, encoding="latin-1") as f:
            for line in f:
                if line.startswith(PREFIX):
                    out.append(line[len(PREFIX):].strip())
    except OSError:
        pass
    return out


def kinds(lines):
    """Count of each action kind that acted ("done"), by name."""
    count = {}
    for a in lines:
        parts = a.split()
        if len(parts) >= 3 and a.endswith("-> done"):
            count[parts[2]] = count.get(parts[2], 0) + 1
    return count


def md5(path):
    return hashlib.md5(open(path, "rb").read()).hexdigest() if os.path.exists(path) else "none"


def one_run(o, work):
    os.makedirs(work, exist_ok=False)
    sr.play = play
    sr.LEG_ENV.update(o["env"])
    sr.LEG_ENV["RECOMP_MONKEY"] = str(o["seed"])
    sr.LEG_ENV["RECOMP_MONKEY_ACTIONS"] = str(o["actions"])
    sr.LEG_ENV.setdefault("RECOMP_TEST_NO_PDF_BOX", "1")   # a Print click: the runtime's "PDF is saved" box (print_pdf.c) is no fault
    leg = dict(program=o["program"], game=o["game"], last=o["last"], seed=1, nations=["all"], database=None,
               rules="on", timeout=o["timeout"], extra=[])
    code, took, box = sr.load_leg(leg, work, o["save"], o["days"])
    log = os.path.join(work, "stderr.txt")
    lines = actions(log)
    with open(os.path.join(work, "actions.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    end = md5(os.path.join(work, "user", smoke_run.SAVE_NAME))
    result = "box" if box else ("ok" if code == 0 else f"code {code}")
    drawn = sr.first_failed(os.path.join(work, "stderr.txt"))
    if result == "ok" and drawn:
        result, box = "failed draw", drawn
    k = kinds(lines)
    with open(os.path.join(work, "result.txt"), "w") as f:
        f.write(f"{result}\t{took:.0f} s\t{len(lines)} lines\tend save {end}\n{box or ''}\n")
        f.write("".join(f"{n}\t{c}\n" for n, c in sorted(k.items())))
    print(f"{work}: {result} after {took:.0f} s, {len(lines)} monkey lines, {len(k)} kinds acted, end {end}"
          + (f"\n  {box}" if box else ""), flush=True)
    return result, lines, end


def main(argv):
    if len(argv) < 4 or "--keep" not in argv:
        print(__doc__)
        return 2
    env = {}
    for i, a in enumerate(argv):
        if a == "--env" and i + 1 < len(argv) and "=" in argv[i + 1]:
            k, v = argv[i + 1].split("=", 1)
            env[k] = v
    o = {"program": os.path.abspath(argv[1]), "game": os.path.abspath(argv[2]), "save": os.path.abspath(argv[3]),
         "keep": os.path.abspath(sr.arg(argv, "--keep")), "seed": int(sr.arg(argv, "--seed", 1)),
         "days": int(sr.arg(argv, "--days", 365)), "actions": int(sr.arg(argv, "--actions", 3)),
         "timeout": int(sr.arg(argv, "--timeout", 14400)), "last": int(sr.arg(argv, "--last", 2300)), "env": env}
    sr.wait_for_room()
    if "--replay" not in argv:
        result, _, _ = one_run(o, o["keep"])
        return 0 if result == "ok" else 1
    r1, a1, e1 = one_run(o, os.path.join(o["keep"], "run1"))
    sr.wait_for_room()
    r2, a2, e2 = one_run(o, os.path.join(o["keep"], "run2"))
    same = a1 == a2 and r1 == r2 and (e1 == e2 or r1 != "ok")
    first = next((i for i, (x, y) in enumerate(zip(a1, a2)) if x != y), None)
    print(f"replay: {'same' if same else 'DIFFERENT'}: {len(a1)} and {len(a2)} action lines, end saves {e1} {e2}"
          + (f", first difference at line {first + 1}" if first is not None else ""), flush=True)
    return 0 if same and a1 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
