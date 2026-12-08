#!/usr/bin/env python3
"""Sharded season sweep (speed track H13, issue 76): a sweep of many start years plays most of its seasons with a few
nations loaded (a shard), because a season with all nations costs more than the sum of its parts, and keeps a smaller
set of all-nations seasons for the work that crosses nations. The checks are those of fanout_run.py (no box, no line
of the season change net, exit code 0, the daily checks of RECOMP_CHECKS when the build has them), plus the
format-row check of each leg (rules_report_check.format_main) for the rows that the shard owns.

Usage:
    python3 tests/seasons/sweep.py <cm0102_recomp> <game folder> --plan <plan.tsv> --keep <folder>
        --years 2016-2026 [--shards a,b] [--checkpoints <folder>] [--games 3] [--seed 1] [--timeout 7200]
        [--env NAME=VALUE ...] [--report <file.md>] [--label <text>]
    python3 tests/seasons/sweep.py <cm0102_recomp> <game folder> --plan <plan.tsv> --keep <folder>
        --years 2016-2026 --checkpoints <folder> --make-checkpoints [--shards a,b] [--games 3]
    python3 tests/seasons/sweep.py <cm0102_recomp> <game folder> --measure <name=nations;...> --year 2020
        --keep <folder> [--turbo 0,5] [--games 3] [--report <file.md>]
    python3 tests/seasons/sweep.py --coverage --plan <plan.tsv> --years 2016-2026   (no game: the plan's coverage)

The plan (tests/seasons/sweep_plan.tsv) has one line for each shard: name, nations ("all", or names of the Select
League(s) list; England is always loaded, because the test manager takes Arsenal), years ("each" year of the sweep,
"every:N" from the first year of the sweep, or a list), formats (the row nations of the format table whose rows the
shard's legs check: "*" for every row, else names), est_s (the seconds that one leg takes at turbo 5, for the order
of the legs) and finds (the fault kinds of the shard, text for the report).

A leg of a shard is one game: a new game with the shard's nations that starts in July of its year (the season
database of the year, as fanout_run.py --new-checkpoints) and plays that season to its end report. When the
--checkpoints folder holds the leg's checkpoint, the leg loads it instead: cp-<year>.sav for an all-nations shard (the
checkpoints of fanout_run.py, so those legs are the legs of a fan-out), <shard>/cp-<year>.sav for the others.
--make-checkpoints makes the missing ones (a new game that saves one game day after its first human turn); making a
game costs 40 to 120 CPU seconds, about as much as a turbo 5 season of a small shard, so a sweep that runs more than
once keeps its checkpoints. The legs start longest first, up to --games at
once (3 at most for an agent of the speed brief). Each leg's CPU seconds (user and system, os.wait4) go into
sweep.tsv next to its wall seconds.

Findings of a leg: the first message box, the season change net line, the exit code, the "recomp: check failed:"
lines, the league stalls of its report, and the failed format rows of its report among the rows it owns. findings.tsv
holds one line for each (shard, year, kind, key, text); the key of a format row is "<season> <comp_file> <row>", so
the findings of a sharded sweep and of an all-nations fan-out compare by key (--compare <keep folder> reads a
fan-out's leg reports through the same format check).

--measure plays, for each named nation set, one new game that starts in --year and saves one game day after its
first human turn (the cost of making the game), then one season from that save for each --turbo level, and writes
measure.tsv: set, nations, turbo, CPU and wall seconds, the heap in use at the season start, the league clubs of
the start report.

The script starts no game while /Users/max/Projects/cm0102/run-logs/HOLD exists, while 15 or more games run, while
the load of the last minute is 24 or more, or while less than 100 GB of disk are free (fanout_run.gate). The PID of
every game is in <leg folder>/game.pid.

The ctest sweep runs tests/seasons/sweep_test.py: the plan reader, the legs, the order and the coverage, no game.
"""
import contextlib
import io
import os
import re
import shutil
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import fanout_run as fr  # noqa: E402
import rules_report_check as rrc  # noqa: E402
import smoke_run  # noqa: E402
import soak_run as sr  # noqa: E402

PLAN = os.path.join(HERE, "sweep_plan.tsv")
NATIONS = rrc.NATION_ROWS + rrc.NATION_ROWS_BELOW          # the 27 nations of the Select League(s) list
MAX_GAMES = 3                                              # the speed brief, 5 December 11:40: 3 games an agent
CHECK = "recomp: check failed: "
HEAP = re.compile(r"^recomp: heap at season (\d+)/\d+ start: top \d+ MB of \d+ MB, free below the top \d+ MB, in use (\d+) MB")
FAIL_ROW = re.compile(r"^(\d+)/\d+ (\S+) row (\S+): (.*)$")   # a failed format row of format_main


# ---- planning (tested without a game: sweep_test.py) ----

class Shard:
    def __init__(self, name, nations, years, formats, est_s, finds):
        self.name, self.nations, self.years, self.formats = name, nations, years, formats
        self.est_s, self.finds = est_s, finds

    def all(self):
        return self.nations == ["all"]

    def loaded(self):
        """The nations that a game of this shard loads (England always)."""
        return list(NATIONS) if self.all() else ["England"] + [n for n in self.nations if n != "England"]

    def __repr__(self):
        return f"Shard({self.name})"


def years_of(text):
    """"2016-2026" or "2016,2020" or a mix: the sorted years."""
    out = set()
    for part in text.split(","):
        a, _, b = part.strip().partition("-")
        out |= set(range(int(a), int(b or a) + 1))
    return sorted(out)


def read_plan(path):
    """The shards of a plan file. Stops (ValueError) on a nation that the Select League(s) list does not hold, a bad
    years field or a shard name used twice."""
    shards, seen = [], set()
    with open(path, encoding="utf-8") as f:
        lines = [l.rstrip("\n") for l in f if l.strip() and not l.startswith("#")]
    head = lines[0].split("\t")
    for line in lines[1:]:
        r = dict(zip(head, line.split("\t")))
        nations = [n.strip() for n in r["nations"].split(",") if n.strip()]
        bad = [n for n in nations if n != "all" and n not in NATIONS]
        if bad:
            raise ValueError(f"shard {r['name']}: not in the Select League(s) list: {', '.join(bad)}")
        if r["name"] in seen:
            raise ValueError(f"shard {r['name']} twice")
        seen.add(r["name"])
        y = r["years"].strip()
        if not (y == "each" or re.fullmatch(r"every:\d+(\+\d+)?", y) or re.fullmatch(r"[\d,\-]+", y)):
            raise ValueError(f"shard {r['name']}: years '{y}'")
        formats = ["*"] if r["formats"].strip() == "*" else [x.strip() for x in r["formats"].split(",") if x.strip()]
        shards.append(Shard(r["name"], nations, y, formats, float(r.get("est_s") or 0), r.get("finds", "")))
    return shards


def shard_years(shard, years):
    """The years of the sweep in which a shard plays. "every:N" takes the first year and each N-th after it;
    "every:N+K" starts K years after the first."""
    if shard.years == "each":
        return list(years)
    if shard.years.startswith("every:"):
        step, _, off = shard.years[6:].partition("+")
        return [y for y in years if (y - years[0] - int(off or 0)) % int(step) == 0 and y >= years[0] + int(off or 0)]
    want = set(years_of(shard.years))
    return [y for y in years if y in want]


class SLeg:
    def __init__(self, shard, year, kind, src):
        self.shard, self.year, self.kind, self.src = shard, year, kind, src

    def name(self):
        return f"{self.shard.name}-{self.year}"

    def key(self):
        return (self.shard.name, self.year, self.kind)

    def __repr__(self):
        return "SLeg%r" % (self.key(),)


def cp_path(shard, year):
    """The checkpoint of a shard's leg, relative to the checkpoint folder: cp-<year>.sav for an all-nations shard
    (the checkpoints of fanout_run.py), <shard>/cp-<year>.sav for the others (sweep.py --make-checkpoints)."""
    return fr.cp_name(year) if shard.all() else os.path.join(shard.name, fr.cp_name(year))


def plan_legs(shards, years, checkpoints=None, have=()):
    """The legs of a sweep, longest first (est_s, then the all-nations legs, then year). A leg loads its checkpoint
    (cp_path) when have (paths relative to checkpoints) holds it, else it is a new game that plays the season."""
    legs = []
    for s in shards:
        for y in shard_years(s, years):
            if checkpoints and cp_path(s, y) in have:
                legs.append(SLeg(s, y, "load", os.path.join(checkpoints, cp_path(s, y))))
            else:
                legs.append(SLeg(s, y, "new", None))
    return sorted(legs, key=lambda l: (-l.shard.est_s, not l.shard.all(), l.year, l.shard.name))


def have_checkpoints(folder):
    """The checkpoint paths (relative) under folder: cp-<year>.sav and <shard>/cp-<year>.sav."""
    out = set()
    if folder and os.path.isdir(folder):
        for root, _, files in os.walk(folder):
            rel = os.path.relpath(root, folder)
            for f in files:
                if re.fullmatch(r"cp-\d{4}\.sav", f):
                    out.add(f if rel == "." else os.path.join(rel, f))
    return out


def coverage(shards, years, row_nations=None):
    """The holes of a plan: for each year, the Select League(s) nations that no leg loads, and (row_nations: {year:
    set of the format table's row nations}) the row nations whose rows no leg checks. Also a plan with no
    all-nations leg. Returns a list of texts; empty when the plan covers everything."""
    holes = []
    for y in years:
        legs = [s for s in shards if y in shard_years(s, years)]
        loaded = set(n for s in legs for n in s.loaded())
        missing = [n for n in NATIONS if n not in loaded]
        if missing:
            holes.append(f"{y}: no leg loads {', '.join(missing)}")
        if row_nations is not None:
            owned = set(f for s in legs for f in s.formats)
            if "*" not in owned:
                miss = sorted(n for n in row_nations.get(y, ()) if n not in owned)
                if miss:
                    holes.append(f"{y}: no leg checks the format rows of {', '.join(miss)}")
    if not any(s.all() and shard_years(s, years) for s in shards):
        holes.append("no all-nations leg: the work across nations (transfers, world data, audits) is not played")
    return holes


def format_row_nations(years):
    """{year: the row nations of the format table in that year} (tools/seasons/make_format_table.py)."""
    sys.path.insert(0, os.path.join(HERE, "..", "..", "tools", "seasons"))
    import make_format_table as mft
    out = {}
    for r in mft.format_rows():
        try:
            y = int(r["season"])
        except (TypeError, ValueError):
            continue
        if y in years:
            out.setdefault(y, set()).add(r["nation"])
    return out


def estimate_wall(legs, games):
    """The wall time of the legs (in their order) by est_s with `games` at once (fanout_run.schedule)."""
    return max(fr.schedule([l.shard.est_s for l in legs], games)[1]) if legs else 0


# ---- findings (tested without a game) ----

def format_findings(report, year, formats):
    """The failed format rows of a leg's report among the rows that the leg owns: (key, text) pairs. formats is
    ["*"] for every row. rules_report_check keeps the format lines of the last report in a global, so the caller
    holds a lock."""
    nations = None if formats == ["*"] else formats
    with contextlib.redirect_stdout(io.StringIO()):
        fails = rrc.format_main(report, year, nations)
    out = []
    for f in fails:
        m = FAIL_ROW.match(f)
        out.append((f"{m.group(1)} {m.group(2)} {m.group(3)}", m.group(4)) if m else (f"report {f[:60]}", f))
    return out


def log_findings(log):
    """The box, net and check lines of a leg's log: (kind, key, text) triples. The key of a box is its address."""
    out = []
    try:
        with open(log, encoding="latin-1") as f:
            for line in f:
                line = line.rstrip("\n")
                if line.startswith(sr.BOX):
                    m = re.search(r"0x[0-9a-f]+", line)
                    out.append(("box", m.group(0) if m else line[:60], line))
                elif line.startswith(sr.NET):
                    out.append(("net", line[len(sr.NET):].strip()[:60], line))
                elif sr.rrc.FAILED_LINE.match(line):
                    out.append(("failed", sr.rrc.FAILED_LINE.match(line).group(2)[:60], line))
                elif line.startswith(CHECK):
                    name = line[len(CHECK):].partition(": ")[0]
                    out.append(("check", name, line))
                elif line.startswith("recomp: call to 0") or "heap full" in line or "not a heap block" in line:
                    out.append(("fatal", line[:60], line))
    except OSError:
        pass
    return out


# ---- running ----

RUSAGE = {}          # log path -> CPU seconds of the game (user + system)


def play_cpu(args, env, log, timeout):
    """fanout_run.play_pid with the CPU seconds of the game from os.wait4 (into RUSAGE[log])."""
    start = time.time()
    box, status, ru = None, None, None
    with open(log, "w") as out:
        p = subprocess.Popen(args, env=env, stdout=subprocess.DEVNULL, stderr=out)
        with open(os.path.join(os.path.dirname(log), "game.pid"), "w") as f:
            f.write(str(p.pid))
        while True:
            pid, st, r = os.wait4(p.pid, os.WNOHANG)
            if pid:
                status, ru = st, r
                break
            time.sleep(2)
            box = sr.first_box(log)
            if box or time.time() - start > timeout:
                p.kill()
                _, status, ru = os.wait4(p.pid, 0)
                break
    p.returncode = os.waitstatus_to_exitcode(status)
    RUSAGE[log] = ru.ru_utime + ru.ru_stime
    took = time.time() - start
    code = p.returncode if not box and took <= timeout else ("box" if box else "timeout")
    try:
        os.remove(os.path.join(os.path.dirname(log), "game.pid"))
    except OSError:
        pass
    return code, took, box or sr.first_box(log)


def leg_options(o, nations, year):
    """The dict of soak_run.new_game_leg and load_leg for a leg that starts in year and plays to its end."""
    return dict(program=o["program"], game=o["game"], start=year, last=year, seed=o["seed"], nations=nations,
                rules="on", timeout=o["timeout"], extra=[],
                database=None if year in rrc.BASE_DATA_YEARS else rrc.season_database(year))


def heap_and_clubs(work):
    """(heap in use at the season start in MB, league clubs of the first start report) of a leg folder."""
    heap = None
    try:
        with open(os.path.join(work, "stderr.txt"), encoding="latin-1") as f:
            for line in f:
                m = HEAP.match(line)
                if m:
                    heap = int(m.group(2))
                    break
    except OSError:
        pass
    clubs = None
    rep = os.path.join(work, "report.tsv")
    if os.path.exists(rep):
        seasons, comps = rrc.read_report(rep)
        if seasons:
            first = (seasons[0]["season"], "start")
            clubs = sum(c["clubs"] for c in comps if (c["season"], c["phase"]) == first and c["kind"] == "league"
                        and isinstance(c["clubs"], int))
    return heap, clubs


def run_leg(o, leg, work):
    nations = leg.shard.loaded() if not leg.shard.all() else ["all"]
    oo = leg_options(o, nations, leg.year)
    if leg.kind == "load":
        code, took, box = sr.load_leg(oo, work, leg.src, None)
    else:
        code, took, box = sr.new_game_leg(oo, work, None)
    log = os.path.join(work, "stderr.txt")
    net = sr.first_net(log)
    drawn = sr.first_failed(log)
    result = "box" if box else "net" if net else f"code {code}" if code != 0 else "failed draw" if drawn else "ok"
    return dict(result=result, seconds=took, cpu=RUSAGE.get(log, 0.0), box=box or net or drawn or "")


def make_checkpoints(o, shards):
    """--make-checkpoints: for each leg of the plan with no checkpoint, a new game with the shard's nations that starts
    in its year and saves one game day after its first human turn (fanout_run.py --new-checkpoints, per shard).
    make.tsv in the keep folder holds the CPU seconds of each."""
    ck = o["checkpoints"]
    have = have_checkpoints(ck)
    todo = [l for l in plan_legs(shards, o["years"], ck, have) if l.kind == "new"]
    out = os.path.join(o["keep"], "make.tsv")
    with open(out, "a") as f:
        f.write("shard\tyear\tresult\tseconds\tcpu_s\n")
    lock, bad = threading.Lock(), []

    def job(leg):
        work = os.path.join(o["keep"], "make-" + leg.name())
        nations = ["all"] if leg.shard.all() else leg.shard.loaded()
        fr.gate(o["keep"])
        code, took, box = sr.new_game_leg(leg_options(o, nations, leg.year), work, str(fr.START_DAYS))
        save = os.path.join(work, "user", smoke_run.SAVE_NAME)
        res = "box" if box else "ok" if code == 0 and os.path.exists(save) else f"code {code}"
        cpu = RUSAGE.get(os.path.join(work, "stderr.txt"), 0.0)
        if res == "ok":
            dest = os.path.join(ck, cp_path(leg.shard, leg.year))
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            sr.copy_save(save, dest, move=True)
            shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)
        else:
            bad.append(leg.name())
        with lock, open(out, "a") as f:
            f.write(f"{leg.shard.name}\t{leg.year}\t{res}\t{took:.0f}\t{cpu:.0f}\n")
        print(f"{time.strftime('%H:%M:%S')} checkpoint {leg.name()}: {res} after {took:.0f} s, CPU {cpu:.0f} s", flush=True)

    with ThreadPoolExecutor(max_workers=max(1, o["games"])) as pool:
        for fut in [pool.submit(job, l) for l in todo]:
            fut.result()
    print("PASS" if not bad else f"FAILED: {', '.join(bad)}")
    return 1 if bad else 0


def sweep(o, shards):
    years = o["years"]
    ck = o.get("checkpoints")
    legs = plan_legs(shards, years, ck, have_checkpoints(ck))
    os.makedirs(o["keep"], exist_ok=True)
    for leg in legs:
        if os.path.exists(os.path.join(o["keep"], leg.name())):
            print(f"sweep.py: {leg.name()} exists in {o['keep']}; use a new --keep folder")
            return 2
    summary = os.path.join(o["keep"], "sweep.tsv")
    with open(summary, "w") as f:
        f.write("shard\tyear\tkind\tresult\tseconds\tcpu_s\tstart_s\tend_s\tfindings\tbox\n")
    with open(os.path.join(o["keep"], "findings.tsv"), "w") as f:
        f.write("shard\tyear\tkind\tkey\ttext\n")
    lock, flock, t0, results = threading.Lock(), threading.Lock(), time.time(), {}

    def job(leg):
        work = os.path.join(o["keep"], leg.name())
        fr.gate(o["keep"])
        begin = time.time()
        print(f"{time.strftime('%H:%M:%S')} {leg.name()}: start ({leg.kind})", flush=True)
        r = run_leg(o, leg, work)
        end = time.time()
        found = log_findings(os.path.join(work, "stderr.txt"))
        rep = os.path.join(work, "report.tsv")
        if os.path.exists(rep):
            with flock:
                found += [("format", k, t) for k, t in format_findings(rep, leg.year, leg.shard.formats)]
                found += [("stall", line[:60], line) for line in rrc.league_stalls(rrc.read_report(rep)[1])]
        else:
            found.append(("report", "no report", "the leg wrote no report.tsv"))
        with lock:
            with open(summary, "a") as f:
                f.write(f"{leg.shard.name}\t{leg.year}\t{leg.kind}\t{r['result']}\t{r['seconds']:.0f}\t{r['cpu']:.0f}\t"
                        f"{begin - t0:.0f}\t{end - t0:.0f}\t{len(found)}\t{r['box']}\n")
            with open(os.path.join(o["keep"], "findings.tsv"), "a") as f:
                for kind, key, text in found:
                    f.write(f"{leg.shard.name}\t{leg.year}\t{kind}\t{key}\t{text}\n")
            results[leg.name()] = dict(r, begin=begin - t0, end=end - t0, findings=found, leg=leg)
        print(f"{time.strftime('%H:%M:%S')} {leg.name()}: {r['result']} after {r['seconds']:.0f} s, "
              f"CPU {r['cpu']:.0f} s, {len(found)} findings", flush=True)
        if r["result"] == "ok":
            shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)

    with ThreadPoolExecutor(max_workers=max(1, o["games"])) as pool:
        for fut in [pool.submit(job, leg) for leg in legs]:
            fut.result()
    wall = time.time() - t0
    bad = [n for n, r in results.items() if r["result"] != "ok"]
    print(f"wall time {wall:.0f} s; sum of legs {sum(r['seconds'] for r in results.values()):.0f} s; "
          f"CPU {sum(r['cpu'] for r in results.values()):.0f} s")
    print("PASS" if not bad else f"FAILED: {', '.join(bad)}")
    if o.get("report"):
        write_report(o, shards, legs, results, wall)
    return 1 if bad else 0


def compare_keys(path, shards=None):
    """The (kind, year, key) set of a findings.tsv, for the comparison of two sweeps."""
    out = set()
    with open(path, encoding="latin-1") as f:
        next(f)
        for line in f:
            p = line.rstrip("\n").split("\t")
            if len(p) >= 4 and (shards is None or p[0] in shards):
                out.add((p[2], int(p[1]), p[3]))
    return out


def fanout_findings(keep, out_path):
    """findings.tsv for a finished fanout_run.py keep folder (every leg all nations, every format row)."""
    shard = Shard("fanout", ["all"], "each", ["*"], 0, "")
    with open(out_path, "w") as f:
        f.write("shard\tyear\tkind\tkey\ttext\n")
        for name in sorted(os.listdir(keep)):
            m = re.fullmatch(r"leg(\d{4})", name)
            if not m:
                continue
            year, work = int(m.group(1)), os.path.join(keep, name)
            found = log_findings(os.path.join(work, "stderr.txt"))
            rep = os.path.join(work, "report.tsv")
            if os.path.exists(rep):
                # A fan-out leg's report holds the end of its year (and the start of the next for a leg that saved).
                found += [("format", k, t) for k, t in format_findings(rep, year, shard.formats)
                          if int(k.split(" ")[0]) == year or k.startswith("report")]
            for kind, key, text in found:
                f.write(f"fanout\t{year}\t{kind}\t{key}\t{text}\n")


def write_report(o, shards, legs, results, wall):
    cpu = sum(r["cpu"] for r in results.values())
    lines = [f"# Sharded sweep {o['years'][0]} to {o['years'][-1]}" + (f" ({o['label']})" if o.get("label") else ""), "",
             f"Program: `{o['program']}`. Games at once: {o['games']}. Seed {o['seed']}. Switches: "
             f"{', '.join(f'{k}={v}' for k, v in sorted(sr.LEG_ENV.items())) or 'none'}. Plan: `{o['plan']}`.", "",
             f"Wall time: {wall:.0f} s ({wall / 60:.1f} min). Sum of the legs: "
             f"{sum(r['seconds'] for r in results.values()):.0f} s. CPU: {cpu:.0f} s.",
             f"Result: {'PASS' if all(r['result'] == 'ok' for r in results.values()) else 'FAILED'}.", "",
             "| Shard | Year | Kind | Result | Seconds | CPU s | Findings | Box or net |", "|---|---|---|---|---|---|---|---|"]
    for leg in legs:
        r = results.get(leg.name())
        if r:
            lines.append(f"| {leg.shard.name} | {leg.year} | {leg.kind} | {r['result']} | {r['seconds']:.0f} | "
                         f"{r['cpu']:.0f} | {len(r['findings'])} | {r['box'][:80]} |")
    lines += ["", "| Shard | Nations | Years | Format rows | Finds |", "|---|---|---|---|---|"]
    for s in shards:
        lines.append(f"| {s.name} | {', '.join(s.nations)} | {s.years} | {', '.join(s.formats)} | {s.finds} |")
    with open(o["report"], "w") as f:
        f.write("\n".join(lines) + "\n")


def measure(o, sets, year, turbos):
    """Step 1 of track H13: the cost of making a game and of one season, per nation set and turbo level."""
    out = os.path.join(o["keep"], "measure.tsv")
    if not os.path.exists(out):
        with open(out, "w") as f:
            f.write("set\tnations\tturbo\tphase\tresult\tseconds\tcpu_s\theap_mb\tleague_clubs\n")
    lock = threading.Lock()

    def job(name, nations):
        base = os.path.join(o["keep"], name)
        ck = os.path.join(base, "cp.sav")
        oo = leg_options(o, nations, year)
        rows = []
        if not os.path.exists(ck):
            work = os.path.join(base, "new")
            fr.gate(o["keep"])
            code, took, box = sr.new_game_leg(oo, work, str(fr.START_DAYS))
            save = os.path.join(work, "user", smoke_run.SAVE_NAME)
            res = "box" if box else "ok" if code == 0 and os.path.exists(save) else f"code {code}"
            rows.append((name, nations, "-", "new", res, took, RUSAGE.get(os.path.join(work, "stderr.txt"), 0), None, None))
            if res == "ok":
                sr.copy_save(save, ck, move=True)
                shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)
        for t in turbos:
            work = os.path.join(base, f"t{t}")
            if not os.path.exists(ck) or os.path.exists(work):
                continue
            fr.gate(o["keep"])
            code, took, box = _load_with_turbo(oo, work, ck, t)
            heap, clubs = heap_and_clubs(work)
            res = "box" if box else "net" if sr.first_net(os.path.join(work, "stderr.txt")) else \
                f"code {code}" if code != 0 else \
                "failed draw" if sr.first_failed(os.path.join(work, "stderr.txt")) else "ok"
            rows.append((name, nations, t, "season", res, took, RUSAGE.get(os.path.join(work, "stderr.txt"), 0), heap, clubs))
            if res == "ok":
                shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)
        with lock, open(out, "a") as f:
            for r in rows:
                f.write("\t".join(str(x) if not isinstance(x, float) else f"{x:.0f}" for x in
                                  (r[0], ",".join(r[1]), *r[2:])) + "\n")
        for r in rows:
            print(f"{time.strftime('%H:%M:%S')} {r[0]} turbo {r[2]} {r[3]}: {r[4]} wall {r[5]:.0f} s CPU {r[6]:.0f} s "
                  f"heap {r[7]} MB clubs {r[8]}", flush=True)

    with ThreadPoolExecutor(max_workers=max(1, o["games"])) as pool:
        for fut in [pool.submit(job, n, nat) for n, nat in sets]:
            fut.result()
    return 0


def _load_with_turbo(oo, work, ck, turbo):
    """soak_run.load_leg with RECOMP_TURBO for this leg only (soak_run.leg_env reads LEG_ENV, a module global, so
    each leg passes its level through the extra variables instead)."""
    import fixtures
    user, home, shots = sr.folders(work)
    sr.settings(user, oo["rules"], oo["database"])
    sr.copy_save(ck, os.path.join(user, "soak.sav"))
    load = smoke_run.without_intro_click(fixtures.LOAD_STEPS)
    steps = [x for x in load if x != "wait first-news"] + [f"{oo['timeout'] * 1000} quit"]
    env = sr.leg_env(oo["program"], oo["game"], user, home, shots, steps, oo["last"], os.path.join(work, "report.tsv"),
                     {"RECOMP_TURBO": str(turbo)})
    return sr.play([oo["program"], "--game", oo["game"], "-seed", str(oo["seed"])], env,
                   os.path.join(work, "stderr.txt"), oo["timeout"])


def parse_sets(text):
    """"eng=England;ita=Italy;all=all" -> [(name, nations)]; England is added to every set but all."""
    out = []
    for part in text.split(";"):
        name, _, nat = part.partition("=")
        nations = [n.strip() for n in nat.split(",") if n.strip()]
        if nations != ["all"] and "England" not in nations:
            nations = ["England"] + nations
        out.append((name.strip(), nations))
    return out


def main(argv):
    if "--coverage" in argv:
        shards = read_plan(sr.arg(argv, "--plan", PLAN))
        years = years_of(sr.arg(argv, "--years", "2016-2026"))
        holes = coverage(shards, years, format_row_nations(years))
        legs = plan_legs(shards, years)
        print(f"{len(legs)} legs; estimated wall at {MAX_GAMES} games {estimate_wall(legs, MAX_GAMES):.0f} s, "
              f"sum {sum(l.shard.est_s for l in legs):.0f} s")
        for h in holes:
            print(f"HOLE  {h}")
        print("COVERED" if not holes else f"HOLES: {len(holes)}")
        return 1 if holes else 0
    if "--fanout-findings" in argv:
        fanout_findings(os.path.abspath(sr.arg(argv, "--fanout-findings")), os.path.abspath(sr.arg(argv, "--out")))
        return 0
    if len(argv) < 3 or "--keep" not in argv:
        print(__doc__)
        return 2
    o = {"program": os.path.abspath(argv[1]), "game": os.path.abspath(argv[2]), "keep": os.path.abspath(sr.arg(argv, "--keep")),
         "games": int(sr.arg(argv, "--games", MAX_GAMES)), "seed": int(sr.arg(argv, "--seed", 1)),
         "timeout": int(sr.arg(argv, "--timeout", 7200)), "report": sr.arg(argv, "--report"),
         "label": sr.arg(argv, "--label"), "plan": os.path.abspath(sr.arg(argv, "--plan", PLAN)),
         "checkpoints": os.path.abspath(sr.arg(argv, "--checkpoints")) if "--checkpoints" in argv else None}
    if o["games"] > MAX_GAMES:
        print(f"sweep.py: --games above {MAX_GAMES} is not allowed for an agent (the speed brief, 5 December 11:40)")
        return 2
    for i, a in enumerate(argv):
        if a == "--env" and i + 1 < len(argv) and "=" in argv[i + 1]:
            name, value = argv[i + 1].split("=", 1)
            sr.LEG_ENV[name] = value
    sr.play = play_cpu
    os.makedirs(o["keep"], exist_ok=True)
    if "--measure" in argv:
        return measure(o, parse_sets(sr.arg(argv, "--measure")), int(sr.arg(argv, "--year", 2020)),
                       [int(t) for t in sr.arg(argv, "--turbo", "0,5").split(",")])
    shards = read_plan(o["plan"])
    if "--shards" in argv:
        want = sr.arg(argv, "--shards").split(",")
        shards = [s for s in shards if s.name in want]
    o["years"] = years_of(sr.arg(argv, "--years", "2016-2026"))
    if "--make-checkpoints" in argv:
        if not o["checkpoints"]:
            print("sweep.py: --make-checkpoints needs --checkpoints")
            return 2
        return make_checkpoints(o, shards)
    return sweep(o, shards)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
