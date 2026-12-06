#!/usr/bin/env python3
"""A match played on loan is not a missed game for the work permit (fault F350, issue 203). Original-faults group
permit_loans, src/recomp_rt/win/original_faults.c (rt_permit_loan_played), tools/recomp/original_faults.py (0x8c3ba6).

Usage:
    python3 tests/seasons/permit_loans_run.py <cm0102_recomp> <game folder> [--save <file.sav>] [--days n]
        [--keep <folder>]

The default save is yeovil.sav of the test fixtures (19 August 2002), where a player of Manchester United with a work
permit record plays on loan at Royal Antwerp to June 2003 (contract.dat: main contract type 2, loan contract type 6).
The test plays the save twice for --days game days (default 35) on holiday with RECOMP_PERMIT_LOG=1, which logs each
match that a loanee with a permit record played for his loan club: once with the fix and once with
RECOMP_ORIGINAL_FAULTS=keep:permit_loans. It reads the permit records of both end saves (transfer.dat: a count, then
rows of 0xe bytes: staff id, games played u16 +4, games missed u16 +6; the rows that TRANSFER_MANAGER::
update_appearance_clauses_after_match 0x8c39f0 counts). The checks:
    - both runs log the same loan matches, at least one (the state is reached)
    - the original run counts each such match as missed: for each logged player, missed games in the original run
      minus missed games in the fixed run equal his logged matches, and his played games are the same in both runs
    - no message box, and both programs end with code 0
"""
import collections
import os
import re
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..")
sys.path.insert(0, os.path.join(ROOT, "tools", "save"))
import savfile  # noqa: E402

FIXTURES = os.environ.get("FIXTURES_DIR", "/Users/max/Projects/cm0102/test-fixtures")
HOLIDAY_STEPS = ["2500 click 45 165", "4500 click 150 427 | 199 474", "7000 click 705 572"]
LOG = re.compile(r"recomp: permit loans: staff (\d+) played on loan for club (\d+) '[^']*': (.*) \(F350\)")
ROW = 14


def arg(argv, name, default=None):
    return argv[argv.index(name) + 1] if name in argv else default


def permit_rows(path):
    """{staff id: (played, missed)} of the permit array of transfer.dat: a count, then sorted rows of 14 bytes. The
    array is found by its form: a count, ids rising, years 1990 to 2300 at +8."""
    t = savfile.Sav(path).read_member("transfer.dat")
    for o in range(0, len(t) - 4):
        n = struct.unpack_from("<i", t, o)[0]
        if not 20 <= n <= 50000 or o + 4 + n * ROW > len(t):
            continue
        head = [struct.unpack_from("<ih", t, o + 4 + i * ROW)[0:1] + struct.unpack_from("<h", t, o + 12 + i * ROW)
                for i in range(min(n, 50))]
        if all(0 <= a[0] < b[0] for a, b in zip(head, head[1:])) and all(1990 <= y <= 2300 for _, y in head):
            return {struct.unpack_from("<i", t, o + 4 + i * ROW)[0]: struct.unpack_from("<HH", t, o + 8 + i * ROW)
                    for i in range(n)}
    return {}


def play(program, game, save, days, out, keep_fault):
    env = dict(os.environ, RECOMP_PERMIT_LOG="1")
    if keep_fault:
        env["RECOMP_ORIGINAL_FAULTS"] = "keep:permit_loans"
    else:
        env.pop("RECOMP_ORIGINAL_FAULTS", None)
    os.makedirs(out, exist_ok=True)
    steps = os.path.join(out, "steps.txt")
    with open(steps, "w") as f:
        f.write("\n".join(HOLIDAY_STEPS) + "\n")
    folder, name = os.path.dirname(os.path.abspath(save)), os.path.basename(save)
    return subprocess.Popen([sys.executable, os.path.join(ROOT, "tests", "fixtures", "fixtures.py"), "play", program,
                             game, name, steps, out, "--dir", folder, "--days", str(days)],
                            env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    save = arg(argv, "--save", os.path.join(FIXTURES, "yeovil.sav"))
    days = int(arg(argv, "--days", 35))
    keep = arg(argv, "--keep") or tempfile.mkdtemp(prefix="permit-loans-")
    runs = {"fixed": False, "original": True}
    procs = {k: play(program, game, save, days, os.path.join(keep, k), v) for k, v in runs.items()}
    fails, logs, rows = [], {}, {}
    for k, p in procs.items():
        text = p.communicate()[0]
        log = open(os.path.join(keep, k, "stderr.txt"), errors="replace").read() \
            if os.path.exists(os.path.join(keep, k, "stderr.txt")) else ""
        if p.returncode:
            fails.append(f"{k}: the run failed: {text.strip()[-300:]}")
        if "message box" in log:
            fails.append(f"{k}: a message box: {[x for x in log.splitlines() if 'message box' in x][:1]}")
        logs[k] = collections.Counter(int(m.group(1)) for m in LOG.finditer(log))
        end = os.path.join(keep, k, "samesave.sav")
        rows[k] = permit_rows(end) if os.path.exists(end) else {}
    if fails:
        print("\n".join("FAIL  " + f for f in fails))
        return 1
    if not logs["fixed"]:
        fails.append("no loanee with a permit record played for his loan club: the state was not reached")
    if logs["fixed"] != logs["original"]:
        fails.append(f"the runs logged other loan matches: fixed {dict(logs['fixed'])}, "
                     f"original {dict(logs['original'])}")
    for staff, hits in sorted(logs["fixed"].items()):
        f, o = rows["fixed"].get(staff), rows["original"].get(staff)
        if f is None or o is None:
            fails.append(f"staff {staff}: no permit record in an end save")
            continue
        line = (f"staff {staff}: {hits} loan matches played; played {o[0]} / {f[0]}, missed {o[1]} / {f[1]} "
                f"(original / fixed)")
        if f[0] != o[0] or o[1] - f[1] != hits:
            fails.append(line)
        else:
            print("ok    " + line)
    print("\n".join("FAIL  " + f for f in fails) if fails else f"PASS  evidence in {keep}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
