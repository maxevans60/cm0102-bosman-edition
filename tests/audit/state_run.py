#!/usr/bin/env python3
"""New games for the state audit (track H6b): one new game with all nations for each start year, which writes the
state dump (RECOMP_STATE_DUMP, src/recomp_rt/win/state_dump.c) at the load of the data and at its first human turn and
then ends (RECOMP_RULES_REPORT_STOP=start). Then tests/audit/state_audit.py reads each dump.

Usage:
    python3 tests/audit/state_run.py <cm0102_recomp> <game folder> --keep <folder> [--years 2001-2026]
        [--games 3] [--timeout 900] [--audit]

Each year plays the database of rules_report_check.run_database (the season database of the year, our own database
for 2002 to 2006 where there is one, the base data for 2001 and 2002), with changing rules on. The keep folder holds
y<year>/ (stderr.txt, report.tsv, dump/) and runs.tsv. The script starts no game while the 1-minute load is 24 or more,
while /Users/max/Projects/cm0102/run-logs/HOLD exists or while under 100 GB of disk are free. --audit runs the audit on
each finished year (y<year>/audit.md) and writes all.md and checks.txt in the keep folder.
"""
import os
import shutil
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "seasons"))
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, HERE)
import rules_report_check as rrc  # noqa: E402

HOLD = "/Users/max/Projects/cm0102/run-logs/HOLD"
DISK_FLOOR_GB = 100
LOAD_MAX = 24


def years_of(text):
    out = []
    for part in text.split(","):
        a, _, b = part.partition("-")
        out += list(range(int(a), int(b or a) + 1))
    return out


def gate(keep):
    while True:
        s = os.statvfs(keep)
        if s.f_bavail * s.f_frsize / 1e9 < DISK_FLOOR_GB:
            raise SystemExit("state_run.py: under %d GB of free disk" % DISK_FLOOR_GB)
        if os.getloadavg()[0] < LOAD_MAX and not os.path.exists(HOLD):
            return
        time.sleep(30)


def play(o, year, lock):
    work = os.path.join(o["keep"], f"y{year}")
    if os.path.exists(os.path.join(work, "dump", f"start-{year}", "done.txt")):
        return year, "kept", 0
    shutil.rmtree(work, ignore_errors=True)
    unpack = os.path.join(o["keep"], f"db{year}")
    database = rrc.run_database([], year, unpack)
    with lock:
        gate(o["keep"])
        time.sleep(5)                       # the next game starts after this one has raised the load
    t = time.time()
    code, _ = rrc.run(o["program"], o["game"], year, year, database, ["all"], [], work, o["timeout"],
                      options_more={"changing_rules": "on", "sound": "off"},
                      env_more={"RECOMP_STATE_DUMP": os.path.join(work, "dump")}, start_only=True, stop_on_box=True)
    shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)
    shutil.rmtree(unpack, ignore_errors=True)
    return year, code, time.time() - t


def main(argv):
    if len(argv) < 3 or "--keep" not in argv:
        print(__doc__)
        return 2
    o = dict(program=os.path.abspath(argv[1]), game=os.path.abspath(argv[2]),
             keep=os.path.abspath(rrc.arg(argv, "--keep")), timeout=int(rrc.arg(argv, "--timeout", 900)))
    years = years_of(rrc.arg(argv, "--years", "2001-2026"))
    os.makedirs(o["keep"], exist_ok=True)
    lock = threading.Lock()
    with ThreadPoolExecutor(max_workers=min(3, int(rrc.arg(argv, "--games", 3)))) as pool:
        results = [f.result() for f in [pool.submit(play, o, y, lock) for y in years]]
    with open(os.path.join(o["keep"], "runs.tsv"), "a") as f:
        for year, code, took in results:
            f.write(f"{year}\t{code}\t{took:.0f}\n")
            print(f"{year}: {code} after {took:.0f} s")
    if "--audit" in argv:
        args = [sys.executable, os.path.join(HERE, "state_audit.py"), "--runs", o["keep"],
                "--years", ",".join(str(y) for y in years), "--rules", rrc.rules_table(o["program"], o["game"])]
        return subprocess.run(args).returncode
    return 0 if all(c in (0, "kept") for _, c, _ in results) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
