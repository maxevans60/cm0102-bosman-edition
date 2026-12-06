#!/usr/bin/env python3
"""Runs the rules report check for every expected file (tests/seasons/rules_report_expected), so that the files do
not go stale: from 17 November to 6 December 2026 no run compared them, and the game changed under them.

Usage:
    python3 tests/seasons/rules_report_expected_run.py <cm0102_recomp> <game folder> --out <folder>
        [--games 3] [--max-load 24] [--hold <file>] [--max-seasons n] [--only <substring>] [--update-expected]
    python3 tests/seasons/rules_report_expected_run.py --list [--max-seasons n] [--only <substring>]

Each expected file name gives its run (rules_report_check.py main): "changing-" is --changing-rules on, then the start
year, the nations ("all" and "-no<nation>" for each nation taken out, or a list with England first), the extra
divisions (conference, regional, c2, spain, portugal, sweden) and "-start" for --start-only. A full run plays to the
last season that the file holds. --max-seasons leaves out the files of longer runs (2001-england plays 27 seasons, a
release run). A new game starts only while fewer than --games of these runs play, the 1-minute load is under
--max-load and the --hold file does not exist (the lead's merge hold, run-logs/HOLD).

The result: <out>/<name>.log and the kept report of each run in <out>/<name>/, and <out>/summary.tsv (name, code,
new lines, gone lines, seconds). The exit code is 1 when a run fails: a NEW line (a difference that its file does not
list), a box, or no report. A GONE line does not fail. --list prints the runs and starts none.
"""
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
EXPECTED_DIR = os.path.join(HERE, "rules_report_expected")
EXTRAS = {"conference", "regional", "c2", "spain", "portugal", "sweden"}


def jobs(only=None, max_seasons=None):
    """(weight, name, arguments of rules_report_check.py --run) for each expected file, the longest runs first."""
    out = []
    for f in sorted(os.listdir(EXPECTED_DIR)):
        if not f.endswith(".tsv") or (only and only not in f):
            continue
        name = f[:-4]
        parts = name.split("-")
        args = []
        if parts[0] == "changing":
            args += ["--changing-rules", "on"]
            parts = parts[1:]
        year = int(parts[0])
        parts = parts[1:]
        start = parts[-1] == "start"
        if start:
            parts = parts[:-1]
        extra = [p for p in parts if p in EXTRAS]
        parts = [p for p in parts if p not in EXTRAS]
        nations = "all" + "".join(",-" + p[2:] for p in parts[1:]) if parts[0] == "all" else ",".join(parts)
        with open(os.path.join(EXPECTED_DIR, f), encoding="utf-8") as fh:
            held = {int(line.split("\t")[0]) for line in fh if line[:1].isdigit()}
        args += ["--year", str(year), "--nations", nations]
        if extra:
            args += ["--extra", ",".join(extra)]
        wide = parts[0] == "all" or len(parts) > 8
        if start:
            args.append("--start-only")
            played = 1
        else:
            last = max(held | {year})
            played = last - year + 1
            args += ["--last", str(last), "--timeout", str(max(7200, 3600 + 900 * played * (3 if wide else 1)))]
        if max_seasons and played > max_seasons:
            continue
        out.append((0 if start else played * (6 if wide else 1), name, args))
    return sorted(out, key=lambda j: -j[0])


def arg(argv, name, default=None):
    return argv[argv.index(name) + 1] if name in argv else default


def load():
    try:
        return os.getloadavg()[0]
    except OSError:
        return 0.0


def summarise(out, name, code, seconds):
    new = gone = 0
    try:
        with open(os.path.join(out, name + ".log"), encoding="utf-8", errors="replace") as f:
            for line in f:
                m = re.match(r"against .*: (\d+) new, (\d+) gone", line)
                if m:
                    new, gone = int(m.group(1)), int(m.group(2))
    except OSError:
        pass
    return (name, code, new, gone, int(seconds))


def main(argv):
    only, max_seasons = arg(argv, "--only"), arg(argv, "--max-seasons")
    todo = jobs(only, int(max_seasons) if max_seasons else None)
    if "--list" in argv:
        for _, name, args in todo:
            print(f"{name}\t{' '.join(args)}")
        return 0
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    out = os.path.abspath(arg(argv, "--out", "rules-report-expected-run"))
    games, max_load = int(arg(argv, "--games", 3)), float(arg(argv, "--max-load", 24))
    hold = arg(argv, "--hold", "/Users/max/Projects/cm0102/run-logs/HOLD")
    update = ["--update-expected"] if "--update-expected" in argv else []
    os.makedirs(out, exist_ok=True)
    running, results = {}, []

    def reap():
        """Collects the runs that ended."""
        for name, (p, fh, t0) in list(running.items()):
            if p.poll() is not None:
                fh.close()
                del running[name]
                results.append(summarise(out, name, p.returncode, time.time() - t0))
                print(f"{time.strftime('%H:%M:%S')} done {name} code {p.returncode}", flush=True)

    for _, name, args in todo:
        while len(running) >= games or load() >= max_load or (hold and os.path.exists(hold)):
            reap()
            time.sleep(20)
        fh = open(os.path.join(out, name + ".log"), "w")
        cmd = [sys.executable, os.path.join(HERE, "rules_report_check.py"), "--run", program, game] + args + \
            update + ["--keep", os.path.join(out, name)]
        running[name] = (subprocess.Popen(cmd, stdout=fh, stderr=subprocess.STDOUT, cwd=os.path.dirname(os.path.dirname(HERE))),
                         fh, time.time())
        print(f"{time.strftime('%H:%M:%S')} started {name} (load {load():.0f})", flush=True)
        time.sleep(45)                                              # the load of a new game shows after a while
    while running:
        reap()
        time.sleep(10)
    results.sort()
    with open(os.path.join(out, "summary.tsv"), "w", encoding="utf-8") as f:
        f.write("name\tcode\tnew\tgone\tseconds\n")
        for r in results:
            f.write("\t".join(str(x) for x in r) + "\n")
    bad = [r for r in results if r[1] != 0]
    for r in bad:
        print(f"FAIL  {r[0]}: code {r[1]}, {r[2]} new lines (log {os.path.join(out, r[0] + '.log')})")
    print("PASS" if not bad else f"FAILED: {len(bad)} of {len(results)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
