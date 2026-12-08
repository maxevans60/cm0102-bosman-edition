#!/usr/bin/env python3
"""Fork branching run (brief H3, 5 December 2026): one game loads a save, plays --fork-days game days, and becomes
--children games (RECOMP_FORK, src/recomp_rt/win/fork.c). Each child gets its own seed, folder, stderr.txt,
report.tsv and user folder, plays on to --days game days from the load and saves samesave.sav.

Usage:
    python3 tests/seasons/fork_run.py <cm0102_recomp> <game folder> <save> --keep <folder> --fork-days 10
        --children 2 --days 30 [--seed 1] [--step 1 | --keep-seed] [--timeout 7200] [--env NAME=VALUE ...]

The leg folder is <keep> (as a leg of soak_run.py: user/, home/, shots/, stderr.txt, report.tsv). The children
are <keep>/fork/c1, c2, ... with the same layout. The checks of each child are those of a soak leg:
    - no message box of the game in its stderr.txt (the script stops that child by its PID at the first one)
    - no line of the season change net
    - the child ends with code 0 (fork.tsv, written by the parent)
    - samesave.sav in its user folder
It writes <keep>/fork-summary.tsv (child, seed, result, seconds, md5 of the save, box) and prints PASS or FAILED.
--step 0 gives every child the same seed (the check that two children with one seed save the same game);
--keep-seed gives every child the random state of the parent.
"""
import hashlib
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
import soak_run as sr  # noqa: E402
import smoke_run  # noqa: E402


def child_folders(fork_dir):
    if not os.path.isdir(fork_dir):
        return []
    names = [n for n in os.listdir(fork_dir) if n.startswith("c") and n[1:].isdigit()]
    return [os.path.join(fork_dir, n) for n in sorted(names, key=lambda n: int(n[1:]))]


def read_pid(child):
    try:
        with open(os.path.join(child, "pid")) as f:
            return int(f.read().strip())
    except (OSError, ValueError):
        return None


def kill(pid):
    try:
        os.kill(pid, 9)
    except OSError:
        pass


def play_fork(fork_dir, boxes):
    """A replacement of soak_run.play: watches the stderr of every child, stops a child at its first box."""
    def play(args, env, log, timeout):
        start = time.time()
        with open(log, "w") as out:
            p = subprocess.Popen(args, env=env, stdout=subprocess.DEVNULL, stderr=out)
            box = None
            while p.poll() is None:
                time.sleep(5)
                box = sr.first_box(log)
                for child in child_folders(fork_dir):
                    pid = read_pid(child)
                    if child not in boxes:
                        b = sr.first_box(os.path.join(child, "stderr.txt"))
                        if b:
                            boxes[child] = b
                            if pid:
                                kill(pid)
                if box or time.time() - start > timeout:
                    for child in child_folders(fork_dir):
                        pid = read_pid(child)
                        if pid:
                            kill(pid)
                    p.kill()
                    p.wait()
                    break
        code = p.returncode if not box and time.time() - start <= timeout else ("box" if box else "timeout")
        return code, time.time() - start, box or sr.first_box(log)
    return play


def read_tsv(path):
    try:
        with open(path) as f:
            lines = f.read().splitlines()
    except OSError:
        return {}
    head = lines[0].split("\t")
    return {int(r[0]): dict(zip(head, r)) for r in (line.split("\t") for line in lines[1:]) if r and r[0].isdigit()}


def check_children(keep, children):
    """The result of each child: a list of (child, seed, result, seconds, md5, box)."""
    fork_dir = os.path.join(keep, "fork")
    table = read_tsv(os.path.join(fork_dir, "fork.tsv"))
    rows = []
    for k in range(1, children + 1):
        child = os.path.join(fork_dir, f"c{k}")
        log = os.path.join(child, "stderr.txt")
        row = table.get(k, {})
        box = sr.first_box(log)
        net = sr.first_net(log)
        save = os.path.join(child, "user", smoke_run.SAVE_NAME)
        md5 = hashlib.md5(open(save, "rb").read()).hexdigest() if os.path.exists(save) else ""
        result = "ok"
        if box:
            result = "box"
        elif net:
            result, box = "net", net
        elif row.get("result") != "code 0":
            result = row.get("result", "no result")
        elif not md5:
            result = "no save"
        elif sr.first_failed(log):
            result, box = "failed draw", sr.first_failed(log)
        rows.append((k, row.get("seed", ""), result, row.get("seconds", ""), md5, box or ""))
    return rows


def main(argv):
    if len(argv) < 4 or "--keep" not in argv:
        print(__doc__)
        return 2
    keep = os.path.abspath(sr.arg(argv, "--keep"))
    if os.path.exists(keep):
        print(f"fork_run.py: {keep} exists; use a new --keep folder")
        return 2
    children = int(sr.arg(argv, "--children", 2))
    fork_days, days = int(sr.arg(argv, "--fork-days", 10)), int(sr.arg(argv, "--days", 30))
    if fork_days >= days:
        print("fork_run.py: --fork-days must come before --days")
        return 2
    spec = f"{fork_days}:{children}:keep" if "--keep-seed" in argv else \
        f"{fork_days}:{children}:{sr.arg(argv, '--seed', 1)}:{sr.arg(argv, '--step', 1)}"
    for i, a in enumerate(argv):
        if a == "--env" and i + 1 < len(argv) and "=" in argv[i + 1]:
            name, value = argv[i + 1].split("=", 1)
            sr.LEG_ENV[name] = value
    sr.LEG_ENV["RECOMP_FORK"] = spec
    o = dict(program=os.path.abspath(argv[1]), game=os.path.abspath(argv[2]), start=2001, last=2300, seed=1,
             nations=["all"], database=None, rules="on", timeout=int(sr.arg(argv, "--timeout", 7200)), extra=[])
    sr.wait_for_room()
    boxes = {}
    sr.play = play_fork(os.path.join(keep, "fork"), boxes)
    code, took, box = sr.load_leg(o, keep, os.path.abspath(argv[3]), days)
    rows = check_children(keep, children)
    fails = []
    if box:
        fails.append(f"the parent: box {box}")
    if code != 0:
        fails.append(f"the parent: {code}")
    with open(os.path.join(keep, "fork-summary.tsv"), "w") as f:
        f.write("child\tseed\tresult\tseconds\tmd5\tbox\n")
        for r in rows:
            f.write("\t".join(str(x) for x in r) + "\n")
            print(f"child {r[0]} seed {r[1]}: {r[2]} after {r[3]} s, save {r[4] or '-'}{'  ' + r[5] if r[5] else ''}")
            if r[2] != "ok":
                fails.append(f"child {r[0]}: {r[2]} {r[5]}")
    print(f"fork run: {took:.0f} s in all, {children} children from game day {fork_days} to {days}")
    for line in fails:
        print(f"FAIL  {line}")
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
