#!/usr/bin/env python3
"""Fan-out season run (speed track A, issue 76): a long test plays its seasons at the same time, one game for each
season, each from a July save (a checkpoint) of its year, instead of one game after the other. A season with all
nations takes about 35 minutes on one core, so 12 seasons in a row take 7 hours; three at the same time take about
two. The checks are those of soak_run.py (tests/seasons/soak_run.py).

Usage:
    python3 tests/seasons/fanout_run.py <cm0102_recomp> <game folder> --checkpoints <folder> --keep <folder>
        --make-checkpoints [--first 2016] [--last 2027] [--seed 1] [--timeout 14400] [--env NAME=VALUE ...]
    python3 tests/seasons/fanout_run.py <cm0102_recomp> <game folder> --checkpoints <folder> --keep <folder>
        [--first 2016] [--last 2027] [--games 3|auto] [--max-games 6] [--qos off|split] [--times-from <fanout.tsv>]
        [--seed 1] [--timeout 14400] [--env NAME=VALUE ...] [--report <file.md>] [--label <text>] [--available]
    python3 tests/seasons/fanout_run.py --report-from <keep folder> --report <file.md> [--program ..] [--games N]
        [--label ..]      (writes the report of a finished run from its fanout.tsv)
    python3 tests/seasons/fanout_run.py --import-checkpoints <run folder>... --checkpoints <folder>
        [--first 2016] [--last 2027] [--all-options]

--make-checkpoints plays one sequential run (one game at a time) and keeps the July save of every year in the
checkpoint folder as cp-<year>.sav. The first checkpoint, cp-<first>.sav, comes from a new game with all nations
that starts in <first> (the season database of that year, as the soak runs of the 0.8.0 joint check) and saves at
its first human turn one game day after the first (RECOMP_SAVE_AFTER_DAYS=1: a save at day 0 is made before the
holiday starts, and a game loaded from it waits for a click on Continue game). Each later checkpoint is the save that a leg of 365 game days
makes from the one before. A checkpoint that exists is not made again, so a run that stopped goes on from there.
made-with.txt in the checkpoint folder names the program and its md5.

--new-checkpoints 2020,2021,... makes the listed checkpoints as new games that start in those years (the season
database of each year), up to --games at once, 2 to 3 minutes each. They are starts, not the state after years of play.

--import-checkpoints <run folder>... fills the checkpoint folder from the finished legs of older runs, so that a
fan-out need not wait for the chain. It looks in each folder for <leg>/user/samesave.sav whose <leg>/stderr.txt
says that the save came after 365 game days (350 to 370) and that the last rules report line was the end of
a season Y/Y+1 (1 June): the save is July of Y+1, so it becomes cp-<Y+1>.sav. It takes only years from --first to
--last that have no checkpoint yet, and only games whose settings.txt starts with no rule option besides
database, changing_rules and display (that is, the default options), unless --all-options is given. Every copy is
a line of sources.tsv in the checkpoint folder: year, source, the options that were on, the date of the file. Say in
the report which checkpoints came from older builds: the script cannot know the build of a save, only its folder.

The fan-out mode plays one season from each checkpoint cp-<first>.sav to cp-<last>.sav, all at the same time up to
--games games (6 at most on a shared Mac, 3 by default). The leg of year Y loads cp-Y.sav, plays to July of Y+1 and saves, and
the leg of --last has no save: the season jump ends the program after the end report of --last. Every leg gets the
checks of soak_run.py: no message box, no line of the season change net (O288), exit code 0, a save when the leg
must save. Over the reports of all legs, every division's edition moves on from one season to the next
(rules_report_check.league_stalls), and the report of --last ends with the end of --last. --handoff lets a checkpoint be missing when the leg of the year before is in the run: that leg's save becomes the
checkpoint and the leg that needs it waits (and starts after all the others). --available plays only the years
that have a checkpoint (a partial run, while the chain still makes the others). After a failed leg no
new leg starts; the legs that run already finish. Each leg's save is compared with the checkpoint of the next year
(md5): the same program with the same switches plays the same game, so they match; with --env RECOMP_TURBO=1 or
another switch that changes play they need not, and the column only says so.

The legs start longest first: the legs that have a checkpoint by their expected time (from --times-from, the
fanout.tsv of an earlier run, or else later years longer), then the legs that wait for a handed-on checkpoint.
--games auto plays AUTO_GAMES games at once (the best total speed measured on this Mac by track H12), less the
games of others that run at the start, and never more than --max-games (MAX_GAMES unless the lead gives the Mac to
one run); with more legs than that, the legs are spread evenly over the rounds. --qos split starts the first
SUPER_CORES legs that run at a time with the default class and every other leg under taskpolicy -c utility; it was
measured slower (the utility games starve), so --qos off, the default, changes nothing.

The keep folder holds one folder for each leg (leg<year>, with stderr.txt, report.tsv, game.pid while the game runs),
fanout.tsv with one line for each leg (season, result, seconds, start and end second since the run began, the
first box, whether the save matches the next checkpoint) and, with --report, a Markdown file with the wall time of
the run, the leg times and the speed-up against the sum of the legs. The user folder of a leg that passed is
deleted at its end (300 MB each); a failed leg keeps it.

The script starts no game while /Users/max/Projects/cm0102/run-logs/HOLD exists, while 15 or more games run on
this Mac, while the load of the last minute is 24 or more, or while less than 100 GB of disk are free. The PID of
every game is in <leg folder>/game.pid; stop a run by those PIDs, never by name.

run-info.json in the keep folder names the program, the switches, the seed and the checkpoint folder of the run.
tests/seasons/box_triage.py reads it to replay a leg that showed a fault with the turbo off (box_report.py lists
the faults of any run folders).

The ctest fanout_run plays no game: tests/seasons/fanout_run_test.py runs the planning functions of this file.
"""
import hashlib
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
import rules_report_check as rrc  # noqa: E402
import smoke_run  # noqa: E402
import soak_run as sr  # noqa: E402

DISK_FLOOR_GB = 100
LEG_DAYS = 365
MAX_GAMES = 6       # the speed brief, 5 December 2026: at most 6 games at once for each agent (3 until tracks C and E ended)
DEFAULT_GAMES = 3
START_DAYS = 1      # the first checkpoint: a day after the first human turn, when the manager is on holiday

# Track H12 (cores and scheduling), measured on this Mac on 6 December 02:27 to 05:00 with no other game running
# (run-logs/speed-cores/measurements.md). Cores 0-11 are "Performance" (8 MB L2), 12-17 "Super" (16 MB L2). One
# season (365 days from July 2001, PGO build, turbo 6) of each game, games at once -> wall seconds, seasons an hour:
# 1 -> 153 (23.5), 6 -> 192 (113), 9 -> 224 (145), 12 -> 318 (136), 13 -> 360 (130), 15 -> 395 (137),
# 18 -> 460 (141). From 9 games on the total stays at 130 to 145 seasons an hour: the games wait on memory, so
# more games only make each slower. AUTO_GAMES is the best measured count. Turbo off: 1 -> 896 s, 13 -> 2008 s
# (23 seasons an hour); in that 33-minute run macOS kept only 2.6 of the 6 Super cores in use on average.
# QoS: one game alone runs on a Super core with the default, utility or user-interactive class (42 s for 60 days
# with each); under taskpolicy -c background it runs on Performance cores at low clock (105 s). With 18 games, 6
# default and 12 under taskpolicy -c utility took 120 s against 66 s for 18 default games (60 days): the utility
# games starve. So --qos split stays off; the scheduler already spreads the games over all 18 cores.
# Under a long full load (5 December, other agents' games) macOS often takes 4 or 5 of the 6 Super cores out of
# use (kern.sched_recommended_cores); on the quiet Mac it kept 5.1 to 6 of them in use.
SUPER_CORES = 6
AUTO_GAMES = 9
AUTO_DEFAULT_QOS = "off"
# Seconds of one season alone on the quiet Mac (PGO build of claude/night-all, 6 December): turbo 6 153 s, turbo off
# 896 s; lower turbo levels take longer. For the order of the legs and the estimate of a sweep only. Later years
# take a little longer (more players, more history).
LEG_SECONDS = {"turbo": 153.0, "off": 896.0}
YEAR_GROWTH = 0.01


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


def plan_fanout(first, last, folder, have, available=False, handoff=False):
    """The legs of the fan-out: one for each year first .. last, each loading its own checkpoint. Every leg but
    the last saves after LEG_DAYS; the last has no save. Stops (ValueError) and names every checkpoint that
    is missing. With available, only the years that have a checkpoint play (a partial run while the chain still
    makes the rest); the leg of year `last` has no save only when it is among them. With handoff, a checkpoint may
    be missing when the leg of the year before is in the plan: that leg's save becomes the checkpoint (the leg of the
    next year waits for it), and such legs come last in the list."""
    if last < first:
        raise ValueError("--last is before --first")
    if available:
        years = [y for y in range(first, last + 1) if cp_name(y) in have]
        if not years:
            raise ValueError("no checkpoint from %d to %d in %s" % (first, last, folder))
        return [Leg(y, "load", os.path.join(folder, cp_name(y)), LEG_DAYS if y < last else None, None) for y in years]
    missing = [cp_name(y) for y in range(first, last + 1) if cp_name(y) not in have
               and not (handoff and y > first)]
    if missing:
        raise ValueError("missing checkpoints in %s: %s (make them with --make-checkpoints)" % (folder, ", ".join(missing)))
    legs = [Leg(y, "load", os.path.join(folder, cp_name(y)), LEG_DAYS if y < last else None, None)
            for y in range(first, last + 1)]
    return [l for l in legs if cp_name(l.year) in have] + [l for l in legs if cp_name(l.year) not in have]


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


def leg_seconds(leg, env, times=None):
    """The expected seconds of a leg: its time in an earlier run (times: {year: seconds}, from --times-from) if
    there is one, else LEG_SECONDS for the turbo of env (RECOMP_TURBO set and not 0, or off), a little more for each
    year after 2001. The leg that plays to the end of the last season plays about as long as one that saves."""
    if times and leg.year in times:
        return float(times[leg.year])
    turbo = str(env.get("RECOMP_TURBO", "0")).strip() not in ("", "0")
    return LEG_SECONDS["turbo" if turbo else "off"] * (1 + YEAR_GROWTH * max(0, leg.year - 2001))


def longest_first(legs, have, env, times=None):
    """The order in which the legs start: the legs whose checkpoint exists, longest first (the last legs of a run
    then do not start alone near its end), then the legs that wait for a handed-on checkpoint, in year order
    (each waits for the leg before it). Equal times keep year order."""
    ready = [l for l in legs if cp_name(l.year) in have]
    wait = [l for l in legs if cp_name(l.year) not in have]
    return sorted(ready, key=lambda l: (-leg_seconds(l, env, times), l.year)) + wait


def auto_games(n_legs, others, cap, best=AUTO_GAMES):
    """--games auto: the measured best number of games at once, less the games of others that run now, no more
    than the cap, at least 1; then spread evenly over the rounds that count needs, so that the last round is not a
    few legs alone (25 legs at 18: two rounds of 13, not 18 and 7)."""
    g = max(1, min(best - others, cap))
    rounds = -(-n_legs // g) if n_legs else 1
    return max(1, -(-n_legs // rounds)) if n_legs else 1


def qos_prefix(mode, long_running, super_cores=SUPER_CORES):
    """The command prefix of a leg that starts while long_running legs run with the long class. mode "off": none.
    mode "split": the first super_cores legs to run at a time keep the default class (the scheduler gives them the
    Super cores), the others start under taskpolicy -c utility, which keeps them on the Performance cores. With
    the legs longest first, the long legs hold the Super cores. Returns (prefix, is_long)."""
    if mode == "split" and long_running >= super_cores:
        return ["taskpolicy", "-c", "utility"], False
    return [], True


def read_times(tsv):
    """{year: seconds} of the legs that passed in an earlier run's fanout.tsv (for --times-from)."""
    out = {}
    with open(tsv) as f:
        for line in f.read().splitlines()[1:]:
            c = line.split("\t")
            if len(c) > 3 and c[2] == "ok" and c[0].isdigit():
                out[int(c[0])] = float(c[3])
    return out


def checkpoint_years(folder):
    """The years that have a checkpoint file in folder."""
    out = []
    for name in os.listdir(folder) if os.path.isdir(folder) else []:
        if name.startswith("cp-") and name.endswith(".sav") and name[3:-4].isdigit():
            out.append(int(name[3:-4]))
    return sorted(out)


# ---- import of checkpoints from older runs (tested without a game) ----

BASE_KEYS = ("display", "changing_rules", "faster_days", "database")
SAVED = re.compile(r"^recomp: saved .* after (\d+) game days")
REPORT = re.compile(r"^recomp: rules report: season (\d+)/\d+ (start|end) on (\d+)\.(\d+)\.(\d+)")


def saved_checkpoint_year(lines):
    """The year of the July checkpoint that a leg's save is, from the lines of the leg's stderr: Y+1 when the leg
    saved after 350 to 370 game days and its last rules report line is the end of season Y/Y+1 in May to July.
    None for any other save (a short leg, or one that stopped in the autumn)."""
    days, report = None, None
    for line in lines:
        m = SAVED.match(line)
        if m:
            days = int(m.group(1))
        m = REPORT.match(line)
        if m:
            report = (int(m.group(1)), m.group(2), int(m.group(4)))
    if days is None or report is None or not 350 <= days <= 370:
        return None
    year, phase, month = report
    return year + 1 if phase == "end" and 5 <= month <= 7 else None


def extra_options(settings_text):
    """The lines (key = value) of the first block of a settings.txt, before its first comment line, whose key is not one
    of BASE_KEYS: the rule options that the run switched on. The game writes the rest of the file after them."""
    out = []
    for line in settings_text.splitlines():
        if line.startswith("#"):
            break
        key = line.split("=", 1)[0].strip()
        if line.strip() and key not in BASE_KEYS:
            out.append(line.strip())
    return out


def import_checkpoints(folders, ckpt, first, last, all_options=False):
    """Copies the July saves of finished legs in folders (searched below each) into ckpt as cp-<year>.sav, for the
    years first .. last that have none. Returns the list of (year, source, options) copied."""
    os.makedirs(ckpt, exist_ok=True)
    have = set(os.listdir(ckpt))
    found = []
    for folder in folders:
        for root, _, files in sorted(os.walk(folder)):
            if smoke_run.SAVE_NAME not in files or os.path.basename(root) != "user":
                continue
            leg = os.path.dirname(root)
            try:
                with open(os.path.join(leg, "stderr.txt"), encoding="latin-1") as f:
                    year = saved_checkpoint_year(f)
                with open(os.path.join(root, "settings.txt"), encoding="latin-1") as f:
                    opts = extra_options(f.read())
            except OSError:
                continue
            if year is not None and first <= year <= last:
                found.append((year, os.path.join(root, smoke_run.SAVE_NAME), opts))
    copied = []
    for year, src, opts in sorted(found, key=lambda x: x[0]):
        if cp_name(year) in have or (opts and not all_options):
            continue
        sr.copy_save(src, os.path.join(ckpt, cp_name(year)))
        have.add(cp_name(year))
        with open(os.path.join(ckpt, "sources.tsv"), "a") as f:
            f.write(f"{year}\t{src}\t{';'.join(opts) or 'default options'}\t"
                    f"{time.strftime('%Y-%m-%d %H:%M', time.localtime(os.path.getmtime(src)))}\n")
        copied.append((year, src, opts))
    return copied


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


_LEG = threading.local()      # the QoS prefix of the leg that this thread plays (--qos)


def play_pid(args, env, log, timeout):
    """sr.play with the PID of the game in game.pid next to the log, so that a run is stopped by PID. taskpolicy
    execs the game, so the PID is the game's."""
    args = list(getattr(_LEG, "prefix", [])) + list(args)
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
                database=start_database(o["first"], o))


def start_database(year, o):
    """The database of a new game that starts in year: none for 2001 (the base data), our own Summer database for the
    years of rrc.OWN_DATABASES (unpacked once into the keep folder), else the season database."""
    if year == 2001:
        return None
    if year in rrc.OWN_DATABASES:
        return rrc.own_database(year, rrc.OWN_DBS, os.path.join(o.get("keep") or o.get("checkpoints"), "own-dbs"))
    return rrc.season_database(year)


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
    elif sr.first_failed(os.path.join(work, "stderr.txt")):          # F387
        result, box = "failed draw", sr.first_failed(os.path.join(work, "stderr.txt"))
    return dict(result=result, seconds=took, box=box or "", md5=md5_of(save) if os.path.exists(save) else None,
                save=save)


def hands_on(result, keep_going):
    """True when a leg's save becomes the next checkpoint (--handoff). A failed draw (F387) ends one cup and the game
    runs on, so a --keep-going sweep plays the later years from its save. The leg and the run still fail."""
    return result == "ok" or (result == "failed draw" and bool(keep_going))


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
    write_run_info(o)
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
        sr.copy_save(r["save"], leg.out, move=True)
        drop_user(work)
        if leg.kind == "load":
            years.append(leg.year)
    # The reports of the loaded legs go through the stall check; the new-game leg has no report of a season.
    fails = final_checks(o["keep"], years, None)
    for f in fails:
        print(f"FAIL  {f}")
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


def new_checkpoints(o, years):
    """Makes cp-<year>.sav for each year of years that has none: a new game with all nations that starts in that
    year (its season database) and saves one game day after its first human turn, like the first checkpoint of
    --make-checkpoints. It is a start of that year, not a game that has played the years before, so a fan-out
    from these checkpoints does not test the long-run state; but each takes 2 to 3 minutes. Up to --games at once."""
    folder = o["checkpoints"]
    os.makedirs(folder, exist_ok=True)
    todo = [y for y in years if cp_name(y) not in os.listdir(folder)]
    summary = os.path.join(o["keep"], "new.tsv")
    new_summary(summary)
    lock, t0, bad = threading.Lock(), time.time(), []

    def job(year):
        oy = dict(o, first=year)
        leg = Leg(year, "new", None, START_DAYS, os.path.join(folder, cp_name(year)))
        work = os.path.join(o["keep"], f"leg{year}-new")
        gate(o["keep"])
        begin = time.time()
        r = run_leg(oy, leg, work)
        add_summary(summary, lock, leg, r, t0, begin, time.time(), "")
        print(f"new game {year} -> {cp_name(year)}: {r['result']} after {r['seconds']:.0f} s"
              f"{': ' + r['box'] if r['box'] else ''}", flush=True)
        if r["result"] == "ok":
            sr.copy_save(r["save"], leg.out, move=True)
            drop_user(work)
            with lock, open(os.path.join(folder, "sources.tsv"), "a") as f:
                f.write(f"{year}\tnew game that starts in {year} ({os.path.basename(o['program'])})\tdefault options\t"
                        f"{time.strftime('%Y-%m-%d %H:%M')}\n")
        else:
            bad.append(year)

    with ThreadPoolExecutor(max_workers=max(1, o["games"])) as pool:
        for fut in [pool.submit(job, y) for y in todo]:
            fut.result()
    print("PASS" if not bad else f"FAILED: {bad}")
    return 1 if bad else 0


def write_run_info(o):
    """run-info.json in the keep folder: what box_triage.py needs to replay a leg (the program, the switches, the
    seed, the start year of the database and the checkpoint folder)."""
    import json
    os.makedirs(o["keep"], exist_ok=True)
    with open(os.path.join(o["keep"], "run-info.json"), "w") as f:
        json.dump(dict(program=o["program"], game=o["game"], env=dict(sr.LEG_ENV), seed=o["seed"], first=o["first"],
                       last=o["last"], checkpoints=o["checkpoints"]), f, indent=1)


def fanout(o):
    write_run_info(o)
    folder = o["checkpoints"]
    have = set(os.listdir(folder)) if os.path.isdir(folder) else set()
    legs = plan_fanout(o["first"], o["last"], folder, have, o["available"], o["handoff"])
    times = read_times(o["times_from"]) if o.get("times_from") else None
    order = longest_first(legs, have, sr.LEG_ENV, times)
    if o["games"] == "auto":
        others = len(subprocess.run(["pgrep", "-x", "cm0102_recomp"], capture_output=True, text=True).stdout.split())
        o["games"] = auto_games(len(legs), others, o["max_games"])
        print(f"fanout_run.py: --games auto: {o['games']} at once ({others} other games run; measured best "
              f"{AUTO_GAMES}, limit {o['max_games']})", flush=True)
    est = schedule([leg_seconds(l, sr.LEG_ENV, times) for l in order], o["games"])[1]
    print(f"fanout_run.py: {len(legs)} legs, longest first ({', '.join(str(l.year) for l in order)}); "
          f"QoS {o['qos']}; estimate {max(est) / 60 if est else 0:.0f} min at {o['games']} games", flush=True)
    long_running = [0]
    os.makedirs(o["keep"], exist_ok=True)
    summary = os.path.join(o["keep"], "fanout.tsv")
    new_summary(summary)
    lock, t0, results, stop = threading.Lock(), time.time(), {}, threading.Event()
    for leg in legs:
        if os.path.exists(os.path.join(o["keep"], f"leg{leg.year}")):
            print(f"fanout_run.py: leg{leg.year} exists in {o['keep']}; use a new --keep folder")
            return 2
    begins, ready, handed = {}, {}, set()

    def job(leg):
        """One leg. Whatever way it ends (a box, no checkpoint, a stop, an exception), the leg of the next year that
        waits for its handed-on checkpoint is released: an unset event left that leg, and the pool, waiting for ever."""
        try:
            play(leg)
        finally:
            ready.setdefault(leg.year + 1, threading.Event()).set()

    def play(leg):
        if stop.is_set():
            return
        work = os.path.join(o["keep"], f"leg{leg.year}")
        gate(o["keep"])
        if stop.is_set():
            return
        if cp_name(leg.year) not in os.listdir(folder):          # --handoff: the leg of the year before makes it
            ready.setdefault(leg.year, threading.Event()).wait()
            if stop.is_set():
                return
            if cp_name(leg.year) not in os.listdir(folder):
                results[leg.year] = dict(result="no checkpoint", seconds=0, box="", md5=None, begin=0, end=0, match="")
                print(f"{time.strftime('%H:%M:%S')} leg {leg.year}: no checkpoint (the leg of {leg.year - 1} handed "
                      f"none on)", flush=True)
                if not o.get("keep_going"):
                    stop.set()
                return
        with lock:
            _LEG.prefix, is_long = qos_prefix(o["qos"], long_running[0])
            long_running[0] += is_long
        begins[leg.year] = time.time()
        print(f"{time.strftime('%H:%M:%S')} leg {leg.year}: start{' ' + ' '.join(_LEG.prefix) if _LEG.prefix else ''}",
              flush=True)
        try:
            r = run_leg(o, leg, work)
        finally:
            with lock:
                long_running[0] -= is_long
        end = time.time()
        nxt = os.path.join(folder, cp_name(leg.year + 1))
        match = "no save" if leg.save_days is None else (
            "yes" if r["md5"] and os.path.exists(nxt) and md5_of(nxt) == r["md5"] else
            (("handed on" if o["handoff"] else "no next checkpoint") if not os.path.exists(nxt) else "no"))
        add_summary(summary, lock, leg, r, t0, begins[leg.year], end, match)
        results[leg.year] = dict(r, begin=begins[leg.year] - t0, end=end - t0, match=match)
        print(f"{time.strftime('%H:%M:%S')} leg {leg.year}: {r['result']} after {r['seconds']:.0f} s"
              f"{': ' + r['box'] if r['box'] else ''} (save matches next checkpoint: {match})", flush=True)
        if hands_on(r["result"], o.get("keep_going")) and cp_name(leg.year + 1) not in os.listdir(folder) \
                and leg.save_days is not None:
            sr.copy_save(r["save"], nxt)                       # --handoff: this save is the next checkpoint
            with open(os.path.join(folder, "sources.tsv"), "a") as f:
                f.write(f"{leg.year + 1}\tsave of the fan-out leg {leg.year} ({os.path.basename(o['program'])})\t"
                        f"default options\t{time.strftime('%Y-%m-%d %H:%M')}\n")
            handed.add(leg.year + 1)
        if r["result"] == "ok":
            drop_user(work)
        elif not o.get("keep_going"):
            stop.set()                                            # --keep-going: a sweep plays every leg

    with ThreadPoolExecutor(max_workers=max(1, o["games"])) as pool:
        for fut in [pool.submit(job, leg) for leg in order]:
            fut.result()
    wall = time.time() - t0
    fails = [f"leg {y}: {r['result']}{': ' + r['box'] if r['box'] else ''} ({os.path.join(o['keep'], f'leg{y}')})"
             for y, r in sorted(results.items()) if r["result"] != "ok"]
    not_run = [leg.year for leg in legs if leg.year not in results]
    fails += [f"leg {y}: not started after a failed leg" for y in not_run]
    if not fails:
        fails += final_checks(o["keep"], [leg.year for leg in legs],
                              o["last"] if legs[-1].year == o["last"] else None)
    for f in fails:
        print(f"FAIL  {f}")
    print(f"wall time {wall:.0f} s; sum of legs {sum(r['seconds'] for r in results.values()):.0f} s")
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    if o.get("report"):
        write_report(o, legs, results, wall, fails)
    return 1 if fails else 0


def overlap(rows):
    """For each leg (start, end) in rows: how many legs, itself included, run at its start. The games of one round
    start together, so the number says how many games ran in that round."""
    return [sum(1 for (b, e) in rows if b <= start < e or (b == start)) for (start, _) in rows]


def report_from_tsv(keep, report, program, games, label, seed=1, env=""):
    """Writes the Markdown report of a finished run from its fanout.tsv (a run that the old code of this file
    started, or any run): wall time, leg times, the games at each leg's start, the speed-up."""
    rows = [line.rstrip("\n").split("\t") for line in open(os.path.join(keep, "fanout.tsv"))][1:]
    rows.sort(key=lambda r: int(r[0]))
    secs = [float(r[3]) for r in rows]
    spans = [(float(r[4]), float(r[5])) for r in rows]
    wall = max(e for _, e in spans)
    run = overlap(spans)
    peak = max(run)
    bad = [r for r in rows if r[2] != "ok"]
    lines = [f"# Fan-out run {rows[0][0]} to {int(rows[-1][0])}/{(int(rows[-1][0]) + 1) % 100:02d}" + (f" ({label})" if label else ""), "",
             f"Program: `{program}`. Limit of games at once: {games}. Most games of the run at one leg start: {peak}. Seed {seed}. "
             f"Switches: {env or 'none'}.", "",
             f"Wall time: {wall:.0f} s ({wall / 3600:.2f} h) from the first start to the last end. Sum of the legs: "
             f"{sum(secs):.0f} s ({sum(secs) / 3600:.2f} h). One game at a time would take about the sum, so the "
             f"speed-up is {sum(secs) / wall:.2f} times.",
             f"Result: {'PASS' if not bad else 'FAILED'}.", "",
             "| Leg | Season | Result | Seconds | Minutes | Started at (s) | Ended at (s) | Games at its start | Save equals next checkpoint |",
             "|---|---|---|---|---|---|---|---|---|"]
    for r, n in zip(rows, run):
        lines.append(f"| {r[0]} | {r[1]} | {r[2]} | {r[3]} | {float(r[3]) / 60:.1f} | {r[4]} | {r[5]} | {n} | {r[8]} |")
    lines += ["", "Wall time of the same leg times by the number of games at once (from the schedule function):", ""]
    for n in (1, 2, 3, 6):
        lines.append(f"- {n} at once: {max(schedule(secs, n)[1]) / 3600:.2f} h")
    open(report, "w").write("\n".join(lines) + "\n")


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


def games_arg(text):
    """--games: a number, or auto (the measured best, see AUTO_GAMES)."""
    return "auto" if str(text) == "auto" else int(text)


def main(argv):
    if "--report-from" in argv:
        report_from_tsv(os.path.abspath(sr.arg(argv, "--report-from")), os.path.abspath(sr.arg(argv, "--report")),
                        sr.arg(argv, "--program", ""), int(sr.arg(argv, "--games", DEFAULT_GAMES)),
                        sr.arg(argv, "--label"), env=sr.arg(argv, "--env-text", ""))
        return 0
    if "--import-checkpoints" in argv:
        i = argv.index("--import-checkpoints") + 1
        folders = []
        while i < len(argv) and not argv[i].startswith("--"):
            folders.append(os.path.abspath(argv[i]))
            i += 1
        if not folders or "--checkpoints" not in argv:
            print(__doc__)
            return 2
        copied = import_checkpoints(folders, os.path.abspath(sr.arg(argv, "--checkpoints")),
                                    int(sr.arg(argv, "--first", 2016)), int(sr.arg(argv, "--last", 2027)),
                                    "--all-options" in argv)
        for year, src, opts in copied:
            print(f"cp-{year}.sav from {src}" + (f" (options: {'; '.join(opts)})" if opts else ""))
        print(f"{len(copied)} checkpoints imported")
        return 0
    if len(argv) < 3 or "--keep" not in argv or "--checkpoints" not in argv:
        print(__doc__)
        return 2
    o = {"program": os.path.abspath(argv[1]), "game": os.path.abspath(argv[2]),
         "keep": os.path.abspath(sr.arg(argv, "--keep")), "checkpoints": os.path.abspath(sr.arg(argv, "--checkpoints")),
         "first": int(sr.arg(argv, "--first", 2001 if "--make-checkpoints" in argv else 2016)),
         "last": int(sr.arg(argv, "--last", 2027)), "games": games_arg(sr.arg(argv, "--games", DEFAULT_GAMES)),
         "max_games": int(sr.arg(argv, "--max-games", MAX_GAMES)), "qos": sr.arg(argv, "--qos", AUTO_DEFAULT_QOS),
         "times_from": sr.arg(argv, "--times-from"),
         "seed": int(sr.arg(argv, "--seed", 1)), "timeout": int(sr.arg(argv, "--timeout", 14400)),
         "report": sr.arg(argv, "--report"), "available": "--available" in argv, "handoff": "--handoff" in argv, "label": sr.arg(argv, "--label"),
         "keep_going": "--keep-going" in argv}
    for i, a in enumerate(argv):
        if a == "--env" and i + 1 < len(argv) and "=" in argv[i + 1]:
            name, value = argv[i + 1].split("=", 1)
            sr.LEG_ENV[name] = value
    if o["qos"] not in ("off", "split"):
        print("fanout_run.py: --qos is off or split")
        return 2
    if o["games"] == "auto" and ("--make-checkpoints" in argv or "--new-checkpoints" in argv):
        o["games"] = min(AUTO_GAMES, o["max_games"])
    if o["games"] != "auto" and o["games"] > o["max_games"]:
        print("fanout_run.py: --games above %d is not allowed on this Mac (the speed brief of 5 December 2026, 11:40); "
              "--max-games raises the limit when the lead gives the Mac to one run" % o["max_games"])
        return 2
    sr.play = play_pid
    os.makedirs(o["keep"], exist_ok=True)
    try:
        if "--new-checkpoints" in argv:
            return new_checkpoints(o, [int(y) for y in sr.arg(argv, "--new-checkpoints").split(",")])
        return make_checkpoints(o) if "--make-checkpoints" in argv else fanout(o)
    except ValueError as e:
        print(f"fanout_run.py: {e}")
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
