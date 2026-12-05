#!/usr/bin/env python3
"""Turbo triage (speed track H1): replays the leg of a fault from its checkpoint with the turbo off and the same
seed, and marks the fault "real", "turbo only" or "not reproduced".

Usage:
    python3 tests/seasons/box_triage.py <run folder or log>... --program <cm0102_recomp> --game <game folder>
        --keep <folder> [--checkpoints <folder>] [--checkpoint <save>] [--env NAME=VALUE ...] [--drop NAME,...]
        [--first 2016] [--seed 1] [--games 2] [--timeout 3600] [--no-control] [--kinds box,fatal,net,check]

The faults are the events of box_report.py in the given folders. One replay serves one log: the first fault of the
log (a game stops at its first box). The checkpoint of the log is --checkpoint, or cp-<year>.sav in --checkpoints
for the folder leg<year> of a fan-out (fanout_run.py), or the save of the leg before (leg<N-1>/user/samesave.sav)
for the folder leg<N> of a soak (soak_run.py). --env gives the switches of the original run (the run-info.json that
fanout_run.py writes in its keep folder gives them when --env is not used). --first is the start year of the
run: its season database is used as in fanout_run.options (2001 or none: the base data).

Each replay loads the checkpoint with the switches of the original run minus the ones in --drop (RECOMP_TURBO by
default), the same seed, and plays on until the fault's date plus 3 game days (the start date is the first "game
date" line of the log), or to the end of the season when a date is missing. The control replay does the same with all
the switches of the original run, so that a fault that the original run showed but its own replay does not show is
told from a fault that no replay shows.

The mark (decide()):
    real            the replay with the turbo off shows the same fault (kind, address and text)
    turbo only      it does not, and the control replay shows it (or --no-control: nothing else was run)
    not reproduced  neither replay shows it, or the replay with the turbo off did not finish

The result is <keep>/triage.tsv (log, line, kind, address, verdict, note, off folder, control folder, seconds), which
box_report.py reads into its Triage column. The folders of the replays are <keep>/<name>-off and <name>-control.
The script starts no game while the HOLD file exists, while 15 or more games run, while the 1-minute load is 24 or
more or while less than 100 GB are free (fanout_run.gate). At most 3 games at once.

The ctest box_triage plays no game: tests/seasons/box_triage_test.py runs the decisions of this file.
"""
import json
import os
import re
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import box_report as br  # noqa: E402
import fanout_run as fr  # noqa: E402
import rules_report_check as rrc  # noqa: E402
import soak_run as sr  # noqa: E402

MARGIN_DAYS = 3
MAX_GAMES = 3
DEFAULT_DROP = ("RECOMP_TURBO",)
VERDICTS = ("real", "turbo only", "not reproduced")


def same_fault(a, b):
    """Two events are the same fault when their groups are the same: kind, address and text."""
    return a["key"] == b["key"]


def replay_days(start, fault):
    """The game days to replay: from the start date (day, year) to the fault's date plus the margin, or None (play to
    the end of the season) when a date is missing or the fault lies before the start."""
    if not start or fault["day"] is None:
        return None
    days = (fault["year"] - start[1]) * 365 + fault["day"] - start[0]
    return days + MARGIN_DAYS if days >= 0 else None


def decide(fault, off, control=None):
    """The mark of a fault. off and control are replays: dicts with events (the faults of the replay's log) and
    finished (the game reached its day or stopped at a fault); control is None when it was not run. Returns
    (verdict, note)."""
    if any(same_fault(fault, e) for e in off["events"]):
        return "real", ""
    note = ""
    if off["events"]:
        e = off["events"][0]
        note = f"the replay with the turbo off showed another fault: {e['kind']} {e['addr']} {e['text'][:60]}"
    if not off["finished"]:
        return "not reproduced", (note + "; " if note else "") + "the replay with the turbo off did not finish"
    if control is None:
        return "turbo only", (note + "; " if note else "") + "no control replay"
    if any(same_fault(fault, e) for e in control["events"]):
        return "turbo only", note
    return "not reproduced", (note + "; " if note else "") + "the control replay did not show it either"


def checkpoint_of(log, checkpoints=None, explicit=None):
    """The checkpoint save of the leg that wrote a log: explicit, cp-<year>.sav of a fan-out leg folder, or the
    save of the soak leg before. Returns a path or None."""
    if explicit:
        return explicit
    folder = os.path.basename(os.path.dirname(os.path.abspath(log)))
    m = re.fullmatch(r"leg(\d+)(?:-new)?", folder)
    if not m:
        return None
    n = int(m.group(1))
    if n >= 1000 and checkpoints:
        path = os.path.join(checkpoints, fr.cp_name(n))
        return path if os.path.exists(path) else None
    prev = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(log))), f"leg{n - 1:02d}", "user", "samesave.sav")
    return prev if n >= 1 and os.path.exists(prev) else None


def start_date(log):
    """The (day, year) of the first "game date ... at a human turn" line of a log, or None."""
    try:
        with open(log, encoding="latin-1") as f:
            for line in f:
                m = br.GAME_DATE.match(line)
                if m:
                    return int(m.group(1)), int(m.group(2))
    except OSError:
        pass
    return None


def run_info(log):
    """run-info.json of fanout_run.py in the folders above a log (three levels), or {}."""
    d = os.path.dirname(os.path.abspath(log))
    for _ in range(3):
        p = os.path.join(d, "run-info.json")
        if os.path.exists(p):
            with open(p) as f:
                return json.load(f)
        d = os.path.dirname(d)
    return {}


# ---- the replays (they need a game) ----

_local = threading.local()


def install():
    """Makes the switches of one thread's replay part of the game's environment, so that two replays with different
    switches can run at once (soak_run.LEG_ENV is global). Also stops a game by its PID, as fanout_run does."""
    orig = sr.leg_env

    def leg_env(*a, **k):
        env = orig(*a, **k)
        for name in getattr(_local, "drop", ()):
            env.pop(name, None)
        env.update(getattr(_local, "env", {}))
        return env

    sr.leg_env = leg_env
    sr.play = fr.play_pid


def replay(o, name, save, days, env, drop, last):
    """Plays one replay in <keep>/<name>. Returns dict(events, finished, folder, seconds, code)."""
    _local.env, _local.drop = {k: v for k, v in env.items() if k not in drop}, tuple(drop)
    work = os.path.join(o["keep"], name)
    oo = dict(program=o["program"], game=o["game"], start=o["first"], last=last, seed=o["seed"], nations=["all"],
              rules="on", timeout=o["timeout"], extra=[],
              database=None if o["first"] == 2001 else rrc.season_database(o["first"]))
    fr.gate(o["keep"])
    t0 = time.time()
    code, took, box = sr.load_leg(oo, work, save, None if days is None else str(days))
    events = br.parse_log(os.path.join(work, "stderr.txt"), name)
    finished = code == 0 or bool(events)
    return dict(events=events, finished=finished, folder=work, seconds=time.time() - t0, code=code)


def triage_log(o, log, fault):
    save = checkpoint_of(log, o["checkpoints"], o["checkpoint"])
    if not save or not os.path.exists(save):
        return "not reproduced", "no checkpoint found for this log", "", "", 0
    days = replay_days(start_date(log), fault)
    last = fault["season_year"] if fault["season_year"] else 2300
    name = re.sub(r"[^A-Za-z0-9_.-]+", "_", fault["run"])
    off = replay(o, name + "-off", save, days, o["env"], o["drop"], last)
    control = None if o["no_control"] else replay(o, name + "-control", save, days, o["env"], (), last)
    verdict, note = decide(fault, off, control)
    return verdict, note, off["folder"], control["folder"] if control else "", off["seconds"] + (control["seconds"] if control else 0)


def triage(o, roots):
    events, _ = br.scan(roots)
    kinds = set(o["kinds"])
    first = {}
    for e in events:
        if e["kind"] in kinds and e["log"] not in first:
            first[e["log"]] = e
    os.makedirs(o["keep"], exist_ok=True)
    out = os.path.join(o["keep"], "triage.tsv")
    lock = threading.Lock()
    with open(out, "w") as f:
        f.write("log\tline\tkind\taddress\tverdict\tnote\toff folder\tcontrol folder\tseconds\n")

    def job(item):
        log, e = item
        v, note, off, control, secs = triage_log(o, log, e)
        with lock, open(out, "a") as f:
            f.write("\t".join([log, str(e["line"]), e["kind"], e["addr"], v, note.replace("\t", " "), off, control,
                               f"{secs:.0f}"]) + "\n")
        print(f"{v}: {e['kind']} {e['addr']} {e['text'][:60]} ({log})", flush=True)

    with ThreadPoolExecutor(max_workers=max(1, o["games"])) as pool:
        list(pool.map(job, first.items()))
    return out


def main(argv):
    skip = {argv.index(f) + 1 for f in ("--program", "--game", "--keep", "--checkpoints", "--checkpoint", "--drop",
                                          "--first", "--seed", "--games", "--timeout", "--kinds") if f in argv}
    skip |= {i + 1 for i, a in enumerate(argv) if a == "--env"}
    roots = [os.path.abspath(a) for i, a in enumerate(argv[1:], 1) if not a.startswith("--") and i not in skip]
    if not roots or not all(sr.arg(argv, f) for f in ("--program", "--game", "--keep")):
        print(__doc__)
        return 2
    env = {}
    for i, a in enumerate(argv):
        if a == "--env" and i + 1 < len(argv) and "=" in argv[i + 1]:
            k, v = argv[i + 1].split("=", 1)
            env[k] = v
    if not env:
        for r in roots:
            env = run_info(r).get("env", {}) or env
    o = dict(program=os.path.abspath(sr.arg(argv, "--program")), game=os.path.abspath(sr.arg(argv, "--game")),
             keep=os.path.abspath(sr.arg(argv, "--keep")),
             checkpoints=os.path.abspath(sr.arg(argv, "--checkpoints")) if "--checkpoints" in argv else None,
             checkpoint=os.path.abspath(sr.arg(argv, "--checkpoint")) if "--checkpoint" in argv else None,
             env=env, drop=sr.arg(argv, "--drop", ",".join(DEFAULT_DROP)).split(","),
             first=int(sr.arg(argv, "--first", 2001)), seed=int(sr.arg(argv, "--seed", 1)),
             games=min(MAX_GAMES, int(sr.arg(argv, "--games", 2))), timeout=int(sr.arg(argv, "--timeout", 3600)),
             no_control="--no-control" in argv, kinds=sr.arg(argv, "--kinds", "box,fatal,net,check").split(","))
    install()
    print("triage:", triage(o, roots))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
