#!/usr/bin/env python3
"""Fan-out season run (speed track A, issue 76): a long test plays its seasons at the same time, one game for each
season, each from a July save (a checkpoint) of its year, instead of one game after the other. A season with all
nations takes about 35 minutes on one core, so 12 seasons in a row take 7 hours; three at the same time take about
two. The checks are those of soak_run.py (tests/seasons/soak_run.py).

Usage:
    python3 tests/seasons/fanout_run.py <cm0102_recomp> <game folder> --checkpoints <folder> --keep <folder>
        --make-checkpoints [--first 2016] [--last 2027] [--seed 1] [--timeout 14400] [--env NAME=VALUE ...]
    python3 tests/seasons/fanout_run.py <cm0102_recomp> <game folder> --checkpoints <folder> --keep <folder>
        [--first 2016] [--last 2027] [--games 3] [--seed 1] [--timeout 14400] [--env NAME=VALUE ...]
        [--report <file.md>] [--label <text>]

--make-checkpoints plays one sequential run (one game at a time) and keeps the July save of every year in the
checkpoint folder as cp-<year>.sav. The first checkpoint, cp-<first>.sav, comes from a new game with all nations
that starts in <first> (the season database of that year, as the soak runs of the 0.8.0 joint check) and saves at
its first human turn one game day after the first (RECOMP_SAVE_AFTER_DAYS=1: a save at day 0 is made before the
holiday starts, and a game loaded from it waits for a click on Continue game). Each later checkpoint is the save that a leg of 365 game days
makes from the one before. A checkpoint that exists is not made again, so a run that stopped goes on from there.
made-with.txt in the checkpoint folder names the program and its md5.

The fan-out mode plays one season from each checkpoint cp-<first>.sav to cp-<last>.sav, all at the same time up to
--games games (3 at most on a shared Mac). The leg of year Y loads cp-Y.sav, plays to July of Y+1 and saves, and
the leg of --last has no save: the season jump ends the program after the end report of --last. Every leg gets the
checks of soak_run.py: no message box, no line of the season change net (O288), exit code 0, a save when the leg
must save. Over the reports of all legs, every division's edition moves on from one season to the next
(rules_report_check.league_stalls), and the report of --last ends with the end of --last. After a failed leg no
new leg starts; the legs that run already finish. Each leg's save is compared with the checkpoint of the next year
(md5): the same program with the same switches plays the same game, so they match; with --env RECOMP_TURBO=1 or
another switch that changes play they need not, and the column only says so.

The keep folder holds one folder for each leg (leg<year>, with stderr.txt, report.tsv, game.pid while the game runs),
fanout.tsv with one line for each leg (season, result, seconds, start and end second since the run began, the
first box, whether the save matches the next checkpoint) and, with --report, a Markdown file with the wall time of
the run, the leg times and the speed-up against the sum of the legs. The user folder of a leg that passed is
deleted at its end (300 MB each); a failed leg keeps it.

The script starts no game while /Users/max/Projects/cm0102/run-logs/HOLD exists, while 15 or more games run on
this Mac, while the load of the last minute is 24 or more, or while less than 100 GB of disk are free. The PID of
every game is in <leg folder>/game.pid; stop a run by those PIDs, never by name.

The ctest fanout_run plays no game: tests/seasons/fanout_run_test.py runs the planning functions of this file.
"""
import hashlib
import os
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
import rules_report_check as rrc  # noqa: E402
import smoke_run  # noqa: E402
import soak_run as sr  # noqa: E402

DISK_FLOOR_GB = 100
LEG_DAYS = 365
MAX_GAMES = 3       # the speed brief, 5 December 2026 11:40: at most 3 games at once for each agent
START_DAYS = 1      # the first checkpoint: a day after the first human turn, when the manager is on holiday


# ---- planning (tested without a game: fanout_run_test.py) ----

def cp_name(year):
    """The file name of the July checkpoint of a year."""
    return f"cp-{year}.sav"


class Leg:
    """One game. kind is "new" (a new game that starts in year) or "load" (loads src, the checkpoint of year).
    save_days is the number of game days after which the game saves and ends (LEG_DAYS, or START_DAYS for the checkpoint of
    a new game), or None for the leg that plays to the end of the last season. out is the checkpoint file that
    the save becomes in --make-checkpoints, or None."""

    def __init__(self, year, kind, src, save_days, out):
        self.year, self.kind, self.src, self.save_days, self.out = year, kind, src, save_days, out

    def key(self):
        return (self.year, self.kind, self.src, self.save_days, self.out)

    def __repr__(self):
        return "Leg%r" % (self.key(),)


def plan_make(first, last, folder, have=()):
    """The legs that make the checkpoints cp-first .. cp-last, in the order they must run. have is the set of
    file names that exist in folder; a checkpoint that exists is not made again. The leg of year Y loads cp-Y and
    makes cp-(Y+1), so the last season itself is not played. Stops (ValueError) when a checkpoint is missing in
    the middle of the chain, because a leg needs the one before."""
    if last <= first:
        raise ValueError("--last must be after --first")
    legs = []
    if cp_name(first) not in have:
        legs.append(Leg(first, "new", None, START_DAYS, os.path.join(folder, cp_name(first))))
    for year in range(first, last):
        out = os.path.join(folder, cp_name(year + 1))
        if cp_name(year + 1) in have:
            continue
        legs.append(Leg(year, "load", os.path.join(folder, cp_name(year)), LEG_DAYS, out))
    return legs


def plan_fanout(first, last, folder, have):
    """The legs of the fan-out: one for each year first .. last, each loading its own checkpoint. Every leg but
    the last saves after LEG_DAYS; the last has no save. Stops (ValueError) and names every checkpoint that
    is missing."""
    if last < first:
        raise ValueError("--last is before --first")
    missing = [cp_name(y) for y in range(first, last + 1) if cp_name(y) not in have]
    if missing:
        raise ValueError("missing checkpoints in %s: %s (make them with --make-checkpoints)" % (folder, ", ".join(missing)))
    return [Leg(y, "load", os.path.join(folder, cp_name(y)), LEG_DAYS if y < last else None, None)
            for y in range(first, last + 1)]


def schedule(durations, games):
    """The finish time of each leg when the legs start in the given order and at most `games` run at once
    (every leg takes durations[i] seconds). Returns (starts, ends); the largest end is the wall time. The
    report uses it to say what the same run would take with another --games."""
    games = max(1, games)
    free = [0.0] * min(games, len(durations)) if durations else []
    starts, ends = [], []
    for d in durations:
        i = free.index(min(free))
        starts.append(free[i])
        free[i] += d
        ends.append(free[i])
    return starts, ends


def checkpoint_years(folder):
    """The years that have a checkpoint file in folder."""
    out = []
    for name in os.listdir(folder) if os.path.isdir(folder) else []:
        if name.startswith("cp-") and name.endswith(".sav") and name[3:-4].isdigit():
            out.append(int(name[3:-4]))
    return sorted(out)


# ---- running ----

def md5_of(path):
    h = hashlib.md5()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def free_gb(path):
    s = os.statvfs(path)
    return s.f_bavail * s.f_frsize / 1e9


def gate(keep):
    """Waits until a game may start: no HOLD file, under 15 games, load under 24, disk at 100 GB or more."""
    while True:
        games = subprocess.run(["pgrep", "-x", "cm0102_recomp"], capture_output=True, text=True).stdout.split()
        if free_gb(keep) < DISK_FLOOR_GB:
            raise SystemExit("fanout_run.py: under %d GB of free disk" % DISK_FLOOR_GB)
        if len(games) < 15 and os.getloadavg()[0] < 24 and not os.path.exists(sr.HOLD):
            return
        time.sleep(30)


def play_pid(args, env, log, timeout):
    """sr.play with the PID of the game in game.pid next to the log, so that a run is stopped by PID."""
    start = time.time()
    with open(log, "w") as out:
        p = subprocess.Popen(args, env=env, stdout=subprocess.DEVNULL, stderr=out)
        with open(os.path.join(os.path.dirname(log), "game.pid"), "w") as f:
            f.write(str(p.pid))
        box = None
        while p.poll() is None:
            time.sleep(5)
            box = sr.first_box(log)
            if box or time.time() - start > timeout:
                p.kill()
                p.wait()
                break
    code = p.returncode if not box and time.time() - start <= timeout else ("box" if box else "timeout")
    try:
        os.remove(os.path.join(os.path.dirname(log), "game.pid"))
    except OSError:
        pass
    return code, time.time() - start, box or sr.first_box(log)


def options(o):
    """The dict of soak_run.new_game_leg and load_leg for a run: all nations, changing rules on."""
    return dict(program=o["program"], game=o["game"], start=o["first"], last=o["last"], seed=o["seed"],
                nations=["all"], rules="on", timeout=o["timeout"], extra=[],
                database=None if o["first"] == 2001 else rrc.season_database(o["first"]))


def run_leg(o, leg, work):
    """Plays one leg. Returns a dict: result ("ok", "box", "net", "code N", "no save", "timeout"), seconds, box,
    the md5 of the save (or None)."""
    oo = options(o)
    save = os.path.join(work, "user", smoke_run.SAVE_NAME)
    # soak_run tests `if save_days`, so the days go in as a string ("0" is true).
    days = None if leg.save_days is None else str(leg.save_days)
    if leg.kind == "new":
        code, took, box = sr.new_game_leg(oo, work, days)
    else:
        code, took, box = sr.load_leg(oo, work, leg.src, days)
    net = sr.first_net(os.path.join(work, "stderr.txt"))
    result = "ok"
    if box:
        result = "box"
    elif net:
        result, box = "net", net
    elif code != 0:
        result = f"code {code}"
    elif days is not None and not os.path.exists(save):
        result = "no save"
    return dict(result=result, seconds=took, box=box or "", md5=md5_of(save) if os.path.exists(save) else None,
                save=save)


def read_reports(keep, years):
    """The competition rows of the reports of the legs of years that have a report.tsv."""
    comps = []
    for y in years:
        r = os.path.join(keep, f"leg{y}", "report.tsv")
        if os.path.exists(r):
            comps += rrc.read_report(r)[1]
    return comps


def final_checks(keep, years, last_played):
    """The checks over all legs. last_played is the year whose end report must be the last line of its leg's
    report (fan-out), or None (make: the last season is not played). Returns the list of failure lines."""
    fails = []
    if last_played:
        report = os.path.join(keep, f"leg{last_played}", "report.tsv")
        seasons = rrc.read_report(report)[0] if os.path.exists(report) else None
        if not seasons or seasons[-1]["season"] != last_played or seasons[-1]["phase"] != "end":
            fails.append(f"the last leg's report does not end with the end of {last_played}/{(last_played + 1) % 100:02d}")
    fails += [f"league stall: {line}" for line in rrc.league_stalls(read_reports(keep, years))]
    return fails


def new_summary(path):
    with open(path, "w") as f:
        f.write("leg\tseason\tresult\tseconds\tstart_s\tend_s\tbox\tsave_md5\tmatches_next_checkpoint\n")


def add_summary(path, lock, leg, r, t0, begin, end, match):
    with lock, open(path, "a") as f:
        f.write(f"{leg.year}\t{leg.year}/{(leg.year + 1) % 100:02d}\t{r['result']}\t{r['seconds']:.0f}\t"
                f"{begin - t0:.0f}\t{end - t0:.0f}\t{r['box']}\t{r['md5'] or ''}\t{match}\n")


def drop_user(work):
    shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)


def make_checkpoints(o):
    folder = o["checkpoints"]
    os.makedirs(folder, exist_ok=True)
    have = set(os.listdir(folder))
    legs = plan_make(o["first"], o["last"], folder, have)
    with open(os.path.join(folder, "made-with.txt"), "a") as f:
        f.write(f"{time.strftime('%Y-%m-%d %H:%M')} {o['program']} md5 {md5_of(o['program'])} seed {o['seed']} "
                f"env {sorted(sr.LEG_ENV.items())}\n")
    summary = os.path.join(o["keep"], "make.tsv")
    new_summary(summary)
    lock, t0, years = threading.Lock(), time.time(), []
    for leg in legs:
        work = os.path.join(o["keep"], f"leg{leg.year}" + ("-new" if leg.kind == "new" else ""))
        if os.path.exists(work):
            print(f"fanout_run.py: {work} exists; use a new --keep folder")
            return 2
        gate(o["keep"])
        begin = time.time()
        r = run_leg(o, leg, work)
        end = time.time()
        add_summary(summary, lock, leg, r, t0, begin, end, "")
        print(f"{leg.kind} leg {leg.year} -> {os.path.basename(leg.out)}: {r['result']} after {r['seconds']:.0f} s"
              f"{': ' + r['box'] if r['box'] else ''}", flush=True)
        if r["result"] != "ok":
            print(f"FAIL  {leg.kind} leg {leg.year}: {r['result']} ({work})")
            return 1
        shutil.move(r["save"], leg.out)
        drop_user(work)
        if leg.kind == "load":
            years.append(leg.year)
    # The reports of the loaded legs go through the stall check; the new-game leg has no report of a season.
    fails = final_checks(o["keep"], years, None)
    for f in fails:
        print(f"FAIL  {f}")
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


def fanout(o):
    folder = o["checkpoints"]
    legs = plan_fanout(o["first"], o["last"], folder, set(os.listdir(folder)) if os.path.isdir(folder) else set())
    os.makedirs(o["keep"], exist_ok=True)
    summary = os.path.join(o["keep"], "fanout.tsv")
    new_summary(summary)
    lock, t0, results, stop = threading.Lock(), time.time(), {}, threading.Event()
    for leg in legs:
        if os.path.exists(os.path.join(o["keep"], f"leg{leg.year}")):
            print(f"fanout_run.py: leg{leg.year} exists in {o['keep']}; use a new --keep folder")
            return 2
    begins = {}

    def job(leg):
        if stop.is_set():
            return
        work = os.path.join(o["keep"], f"leg{leg.year}")
        gate(o["keep"])
        if stop.is_set():
            return
        begins[leg.year] = time.time()
        print(f"{time.strftime('%H:%M:%S')} leg {leg.year}: start", flush=True)
        r = run_leg(o, leg, work)
        end = time.time()
        nxt = os.path.join(folder, cp_name(leg.year + 1))
        match = "no save" if leg.save_days is None else (
            "yes" if r["md5"] and os.path.exists(nxt) and md5_of(nxt) == r["md5"] else
            ("no next checkpoint" if not os.path.exists(nxt) else "no"))
        add_summary(summary, lock, leg, r, t0, begins[leg.year], end, match)
        results[leg.year] = dict(r, begin=begins[leg.year] - t0, end=end - t0, match=match)
        print(f"{time.strftime('%H:%M:%S')} leg {leg.year}: {r['result']} after {r['seconds']:.0f} s"
              f"{': ' + r['box'] if r['box'] else ''} (save matches next checkpoint: {match})", flush=True)
        if r["result"] == "ok":
            drop_user(work)
        else:
            stop.set()

    with ThreadPoolExecutor(max_workers=max(1, o["games"])) as pool:
        for fut in [pool.submit(job, leg) for leg in legs]:
            fut.result()
    wall = time.time() - t0
    fails = [f"leg {y}: {r['result']}{': ' + r['box'] if r['box'] else ''} ({os.path.join(o['keep'], f'leg{y}')})"
             for y, r in sorted(results.items()) if r["result"] != "ok"]
    not_run = [leg.year for leg in legs if leg.year not in results]
    fails += [f"leg {y}: not started after a failed leg" for y in not_run]
    if not fails:
        fails += final_checks(o["keep"], [leg.year for leg in legs], o["last"])
    for f in fails:
        print(f"FAIL  {f}")
    print(f"wall time {wall:.0f} s; sum of legs {sum(r['seconds'] for r in results.values()):.0f} s")
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    if o.get("report"):
        write_report(o, legs, results, wall, fails)
    return 1 if fails else 0


def write_report(o, legs, results, wall, fails):
    """The Markdown report: wall time, leg times, speed-up."""
    secs = [results[leg.year]["seconds"] for leg in legs if leg.year in results]
    total = sum(secs)
    lines = [f"# Fan-out run {o['first']} to {o['last']}/{(o['last'] + 1) % 100:02d}" + (f" ({o['label']})" if o.get("label") else ""),
             "",
             f"Program: `{o['program']}`. Games at once: {o['games']}. Seed {o['seed']}. Switches: "
             f"{', '.join(f'{k}={v}' for k, v in sorted(sr.LEG_ENV.items())) or 'none'}. Machine load at the end: "
             f"{os.getloadavg()[0]:.1f}.",
             "",
             f"Wall time: {wall:.0f} s ({wall / 3600:.2f} h). Sum of the legs: {total:.0f} s ({total / 3600:.2f} h). "
             f"The same legs one after the other would take about the sum, so the speed-up is "
             f"{total / wall if wall else 0:.2f} times.",
             f"Result: {'PASS' if not fails else 'FAILED'}.",
             "",
             "| Leg | Season | Result | Seconds | Minutes | Started at (s) | Ended at (s) | Save equals next checkpoint |",
             "|---|---|---|---|---|---|---|---|"]
    for leg in legs:
        r = results.get(leg.year)
        if r:
            lines.append(f"| {leg.year} | {leg.year}/{(leg.year + 1) % 100:02d} | {r['result']} | {r['seconds']:.0f} | "
                         f"{r['seconds'] / 60:.1f} | {r['begin']:.0f} | {r['end']:.0f} | {r['match']} |")
        else:
            lines.append(f"| {leg.year} | {leg.year}/{(leg.year + 1) % 100:02d} | not started | | | | | |")
    if secs:
        lines += ["", "Wall time of the same leg times by the number of games at once (from the schedule function):", ""]
        for n in (1, 2, 4):
            lines.append(f"- {n} at once: {max(schedule(secs, n)[1]) / 3600:.2f} h")
    if fails:
        lines += ["", "Failures:"] + [f"- {f}" for f in fails]
    os.makedirs(os.path.dirname(os.path.abspath(o["report"])), exist_ok=True)
    with open(o["report"], "w") as f:
        f.write("\n".join(lines) + "\n")


def main(argv):
    if len(argv) < 3 or "--keep" not in argv or "--checkpoints" not in argv:
        print(__doc__)
        return 2
    o = {"program": os.path.abspath(argv[1]), "game": os.path.abspath(argv[2]),
         "keep": os.path.abspath(sr.arg(argv, "--keep")), "checkpoints": os.path.abspath(sr.arg(argv, "--checkpoints")),
         "first": int(sr.arg(argv, "--first", 2001 if "--make-checkpoints" in argv else 2016)),
         "last": int(sr.arg(argv, "--last", 2027)), "games": int(sr.arg(argv, "--games", MAX_GAMES)),
         "seed": int(sr.arg(argv, "--seed", 1)), "timeout": int(sr.arg(argv, "--timeout", 14400)),
         "report": sr.arg(argv, "--report"), "label": sr.arg(argv, "--label")}
    for i, a in enumerate(argv):
        if a == "--env" and i + 1 < len(argv) and "=" in argv[i + 1]:
            name, value = argv[i + 1].split("=", 1)
            sr.LEG_ENV[name] = value
    if o["games"] > MAX_GAMES:
        print("fanout_run.py: --games above %d is not allowed on this Mac (the speed brief of 5 December 2026, 11:40)" % MAX_GAMES)
        return 2
    sr.play = play_pid
    os.makedirs(o["keep"], exist_ok=True)
    try:
        return make_checkpoints(o) if "--make-checkpoints" in argv else fanout(o)
    except ValueError as e:
        print(f"fanout_run.py: {e}")
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
