#!/usr/bin/env python3
"""Saved test games: make them once, then start feature checks from them instead of a new game.

Usage:
    python3 tests/fixtures/fixtures.py make <cm0102_recomp> <game folder> [--dir <fixtures folder>] [--all]
    python3 tests/fixtures/fixtures.py make-prematch <cm0102_recomp> <game folder> [--dir <fixtures folder>] [--seed n]
        [--set key=value]... [--out <save name>]
    python3 tests/fixtures/fixtures.py play <cm0102_recomp> <game folder> <save name> <steps file> <out folder>
        [--dir <fixtures folder>] [--mode classic|widescreen] [--set key=value]... [--days n]

The saves stay outside git, because they hold the original's data. The default folder is
/Users/max/Projects/cm0102/test-fixtures (FIXTURES_DIR in the environment changes it).

make: plays a new game with the steps of the smoke run (tests/smoke/smoke_run.py), -seed 1 and the
test clock, to the first news screen, and saves it there as start.sav: Test Smoke, Arsenal, Saturday
14.7.01. The steps wait for the screens, so the make takes about a minute after the database load.
With --all the new game loads every league (Select All on Select League(s), England 01/02 on Select Start
Season) and is saved as allleagues.sav: Test Smoke, Arsenal, 14.7.01. The load takes about six minutes.

Saves in the folder:
    start.sav     made by "make"
    allleagues.sav  made by "make --all" (tests/smoke/player_search_run.py --big)
    prematch15.sav  made by "make-prematch --set bench_size=15 --out prematch15.sav": Arsenal, Friday 17.8.01,
                  the day before Arsenal v W.B.A., whose fixture names 15 substitutes
    prematch.sav  made by "make-prematch": Test Smoke, Arsenal, Monday 16.7.01, before the friendly at
                  PSV on Friday 20.7.01, with the Barcelona bid for Henry (20.5 million) to answer. The match
                  check (tests/smoke/smoke_run.py --match) plays from it. The first prematch.sav was made by
                  hand in a test session on 2026-10-15: the same day and bid, but the friendly was at Basel.

make-prematch [--seed n]: plays a new game with the steps of "make" and -seed PREMATCH_SEED (107): with -seed 1
Arsenal's first friendly is on 25.7.01 in Korea, and a friendly can be arranged at the earliest 7 days ahead. With
107 the first one is at PSV on Friday 20.7.01. The steps read the news of 14.7.01, take Continue Game to the
Henry bid of 16.7.01, let the assistant pick the team and take four players off the bench (PREMATCH_STEPS says
why), and save with Game Options, Save Game. The save is copied to prematch.sav. It takes about a minute, and
two makes give the same file.
With --set lines (written to settings.txt, for example --set bench_size=15) the new game is another game: the steps
go on holiday, return on Friday 17.8.01 and save there, the day before Arsenal v W.B.A. (LEAGUE_STEPS). --out names the save, for example prematch15.sav (tests/smoke/bench_drag_run.py).

play: copies the save into a new empty user folder, writes settings.txt (the mode and each --set line),
loads the save with wait steps and then runs the steps of the file. Each line of the file is a script
step (src/recomp_rt/win/user32.c and waits.c) with positions for the mode's screen size; "{d}" stands for
the out folder. The times of the first steps count from the moment the loaded game shows its first news
screen. The run uses the test clock and -seed 1, so two runs of the same steps play the same game.
With --days n the runtime saves the game n game days after the load as <out>/samesave.sav and ends
(RECOMP_SAVE_AFTER_DAYS). Screen dumps (.bmp) get a .png copy.

Example, an option must not change the game: play the same steps twice with --set match_columns=on and
--set match_columns=off and --days 6, then compare the two samesave.sav files byte for byte.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "smoke"))
import smoke_run  # noqa: E402

DEFAULT_DIR = os.environ.get("FIXTURES_DIR", "/Users/max/Projects/cm0102/test-fixtures")

# Load a save from the first start, positions for 800x600. The save list of the Load Game screen shows
# the saves of the user folder in name order. With one save, it is the first row.
LOAD_STEPS = [
    "1000 click 400 300",                   # the intro: a click ends the logos
    smoke_run.SETTINGS_WAIT,                # the settings screen: the clicks count from it (item 155)
    "8200 click 522 272",                   # settings: Background Changes Off
    "8500 click 662 524",                   # settings: Ok
    "wait setup",
    "1000 click 277 242",                   # Load Game
    "4000 click 445 257",                   # the first save in the list
    "5000 click 705 573",                   # Ok
    "wait first-news",
]


def run(program, game, mode, user, steps, env_extra, timeout, seed=1):
    home = os.path.join(os.path.dirname(user), "home")
    os.makedirs(home, exist_ok=True)
    env = dict(os.environ, HOME=home, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", RECOMP_NO_BOX="1",
               RECOMP_USER_DIR=user, RECOMP_FIXED_CLOCK="1", RECOMP_SCRIPT="; ".join(steps), **env_extra)
    start = time.time()
    # errors="replace": the game writes Latin-1 names (for example a club name with 0xf3) into its log.
    r = subprocess.run([program, "--game", game, "-seed", str(seed)], env=env, capture_output=True, text=True,
                       errors="replace", timeout=timeout)
    return r, time.time() - start


# The data set of the base game (Q152). The option's default is 3.9.60 since 0.6.1 (item 11), so a test that
# names no data set pins 3.9.68.
BASE_DATABASE = "3.9.68"


def write_settings(user, mode, options):
    with open(os.path.join(user, "settings.txt"), "w") as f:
        f.write(f"display = {mode}\n")
        if not any(key == "database" for key, _ in options):
            f.write(f"database = {BASE_DATABASE}\n")
        for key, value in options:
            f.write(f"{key} = {value}\n")


# make --all: the steps of Select League(s) and Select Team for a game of every league (800x600). The load
# of every league takes minutes, so the waits after it are long.
ALL_LEAGUES = [
    "2500 click 592 155",                   # Select All
    "4500 click 705 572",                   # Next
    "wait screen:0x81e8d0",                 # Select Start Season
    "3000 click 217 285",                   # England 01/02
    "5000 click 705 572",                   # Next: the database load
]
ALL_TEAM = [
    "1000 click 155 190",                   # Select Team: Arsenal, first row (the Nation menu covers the header)
    "wait screen:0x454900",
    "1000 click 722 14",                    # Take Control
]


def make(program, game, folder, all_leagues=False):
    os.makedirs(folder, exist_ok=True)
    steps = [s for s in smoke_run.STEPS if "dump" not in s]
    steps = steps[:steps.index("wait first-news") + 1] + ["600000 quit"]
    name = "start.sav"
    if all_leagues:
        name = "allleagues.sav"
        k = steps.index("2500 click 705 572")
        steps[k:k + 1] = ALL_LEAGUES
        k = steps.index("1000 click 155 163")
        steps[k:k + 3] = ALL_TEAM
        steps = [s + " 1500000" if s in ("wait typing", "wait first-news") else s for s in steps]
    with tempfile.TemporaryDirectory(prefix="cm0102-fixture-") as work:
        user = os.path.join(work, "user")
        os.makedirs(user)
        write_settings(user, "classic", [])
        r, took = run(program, game, "classic", user, smoke_run.scaled_steps("classic", work, steps),
                      {"RECOMP_SAVE_AFTER_DAYS": "0"}, 2400 if all_leagues else 900)
        save = os.path.join(user, smoke_run.SAVE_NAME)
        if r.returncode != 0 or not os.path.exists(save):
            print(r.stderr[-2000:])
            print(f"FAIL: no saved game (code {r.returncode})")
            return 1
        shutil.copyfile(save, os.path.join(folder, name))
    print(f"saved {os.path.join(folder, name)} in {took:.0f} s")
    return 0


# make-prematch: the steps after the first news screen of the new game (Saturday 14.7.01 AM, positions for
# 800x600). A Space with unread news shows the next item; with none left it is Continue Game. The game passes
# Sunday and stops on Monday 16.7.01 at the Barcelona bid for Henry, which blocks Continue Game. A new game has no
# team picked, so the assistant picks it. Its bench changes for the match check, which plays from the save with
# -seed 1: Toure is injured by 20.7.01 and Aliadiere has no squad number (the game would stop at the squad numbers
# screen 0x475520), and without Sidwell and Paulinho the match has the one event that the match steps answer, early
# in the second half (smoke_run.MATCH_EVENT). The bench keeps Taylor, Stepanovs, Spicer, Wiltord and Cygan. The
# positions of the four are those of seed 107.
PREMATCH_SEED = 107
PREMATCH_STEPS = [
    "1500 press space",                     # news of 14.7.01: the second item
    "3500 press space",                     # the third item: no unread news is left
    "wait continue",
    "500 press space",                      # Continue Game: the game stops on 16.7.01 at the bid
    "wait day:16.7.01",
    "wait news",
    "3000 click 45 165",                    # manager menu (the manager's name)
    "wait popup",
    "1000 click 150 156",                   # Arsenal Squad
    "wait screen:0x454900",
    "1500 click 592 135",                   # Assistant
    "wait popup",
    "1000 click 545 159",                   # Pick best team: a new game has no team picked
] + ["%d click 768 482" % (1500 + 500 * i) for i in range(6)] + [      # the scroll bar's down arrow
    "5000 click 128 256",                   # Toure off the bench (SB3): he is injured by 20.7.01
    "6000 click 452 459",                   # Aliadiere off the bench (SB8): he has no squad number. A reserve
    "6300 click 452 324",                   # off the bench leaves the list, so the rows move up: Sidwell (SB6)
    "6600 click 128 391",                   # and Paulinho (SB9) off; with them the match has no MATCH_EVENT
    "7500 click 358 573",                   # Back
    "wait news",
    "1000 click 45 342",                    # Game Options
    "3000 click 140 334",                   # Save Game: the suggested name PREMATCH_NAME
    "5000 click 705 572",                   # Ok
    "9000 quit",
]
PREMATCH_NAME = "Arsenal 2001-07-16.sav"

# make-prematch with --set lines (for example --set bench_size=15, the bench of 15): the rule option changes the new
# game, so it has no Henry bid. Every new fixture of the game names 15 substitutes, friendlies too (season_kind_subs.c).
# The save comes the day before the first league match, Arsenal v W.B.A. (Premier Division, Saturday 18.8.01). Holiday until next match stops at each friendly, so the steps let the assistant pick
# the team, take Go on Holiday (the assistant plays the friendlies), return from the holiday at the first click after
# 16.8.01 and save with Game Options, Save Game. The holiday passes days in its own loop, so the return comes on
# 17.8.01 or on the morning of 18.8.01 (seen both), in each case before the match. A save made on holiday loads on
# holiday, so the runtime's timed save (RECOMP_SAVE_AFTER_DAYS) does not fit here.
LEAGUE_STEPS = [
    "2500 click 45 165",                    # manager menu
    "wait popup",
    "1000 click 150 156",                   # Arsenal Squad
    "wait screen:0x454900",
    "1500 click 592 135",                   # Assistant
    "wait popup",
    "1000 click 545 159",                   # Pick best team
    "3000 click 45 165",                    # manager menu
    "wait popup",
    "1000 click 150 427 | 199 474",         # Go on Holiday
    "wait screen:0x6b2d80",                 # Please Confirm
    "1000 click 705 572",                   # Yes
    "wait day:16.8.01 600000",
    "500 click 45 165",                     # a click on holiday asks: Return from holiday?
    "wait screen:0x591b70",
    "1000 click 705 572",                   # Yes
    "wait continue",                        # the news, or the club's squad screen (0x454900) when the game opens it
    "2000 click 45 342",                    # Game Options
    "4000 click 140 334",                   # Save Game: the suggested name "Arsenal <date>.sav"
    "5000 click 705 572",                   # Ok
    "9000 quit",
]


def make_prematch(program, game, folder, seed=None, options=(), out="prematch.sav"):
    seed = PREMATCH_SEED if seed is None else seed
    os.makedirs(folder, exist_ok=True)
    steps = [s for s in smoke_run.STEPS if "dump" not in s]
    steps = steps[:steps.index("wait first-news") + 1] + (LEAGUE_STEPS if options else PREMATCH_STEPS)
    name = PREMATCH_NAME
    env = {}
    with tempfile.TemporaryDirectory(prefix="cm0102-prematch-") as work:
        user = os.path.join(work, "user")
        os.makedirs(user)
        write_settings(user, "classic", list(options))
        r, took = run(program, game, "classic", user, smoke_run.scaled_steps("classic", work, steps), env, 900, seed)
        if options:     # the one save of the user folder, "Arsenal 2001-08-17.sav" or "Arsenal 2001-08-18.sav"
            name = next((f for f in sorted(os.listdir(user)) if f.startswith("Arsenal 2001-08-1")), "no save")
        save = os.path.join(user, name)
        if r.returncode != 0 or not os.path.exists(save):
            print(r.stderr[-2000:])
            print(f"FAIL: no saved game {name} (code {r.returncode})")
            return 1
        shutil.copyfile(save, os.path.join(folder, out))
    print(f"saved {os.path.join(folder, out)} ({name}) in {took:.0f} s")
    return 0


def play(program, game, folder, name, steps_file, out, mode, options, days):
    save = os.path.join(folder, name)
    if not os.path.exists(save):
        print(f"no saved game {save}: see the docstring")
        return 2
    out = os.path.abspath(out)
    os.makedirs(out, exist_ok=True)
    extra = []
    for line in open(steps_file):
        line = line.strip()
        if line and not line.startswith("#"):
            extra.append(line.format(d=out))
    steps = smoke_run.scaled_steps(mode, out, LOAD_STEPS) + extra
    if not any("quit" in s.split()[:2] for s in extra):
        steps.append("1800000 quit")
    env = {"RECOMP_SAVE_AFTER_DAYS": str(days)} if days is not None else {}
    with tempfile.TemporaryDirectory(prefix="cm0102-play-") as work:
        user = os.path.join(work, "user")
        os.makedirs(user)
        shutil.copyfile(save, os.path.join(user, name))
        write_settings(user, mode, options)
        r, took = run(program, game, mode, user, steps, env, 2400)
        with open(os.path.join(out, "stderr.txt"), "w") as f:
            f.write(r.stderr)
        result = os.path.join(user, smoke_run.SAVE_NAME)
        if os.path.exists(result):
            shutil.copyfile(result, os.path.join(out, smoke_run.SAVE_NAME))
    for f in sorted(os.listdir(out)):
        if f.endswith(".bmp") and shutil.which("sips"):
            subprocess.run(["sips", "-s", "format", "png", os.path.join(out, f), "--out",
                            os.path.join(out, f[:-4] + ".png")], capture_output=True)
    print(f"code {r.returncode} after {took:.0f} s, log in {os.path.join(out, 'stderr.txt')}")
    if days is not None and not os.path.exists(os.path.join(out, smoke_run.SAVE_NAME)):
        print("FAIL: no saved game")
        return 1
    return 0 if r.returncode == 0 else 1


def main(argv):
    if len(argv) < 4 or argv[1] not in ("make", "make-prematch", "play"):
        print(__doc__)
        return 2
    args = argv[2:]
    opts = {"--dir": DEFAULT_DIR, "--mode": "classic", "--days": None, "--seed": None, "--out": "prematch.sav"}
    sets = []
    all_leagues = "--all" in args
    args = [a for a in args if a != "--all"]
    rest = []
    i = 0
    while i < len(args):
        if args[i] == "--set":
            key, _, value = args[i + 1].partition("=")
            sets.append((key.strip(), value.strip()))
            i += 2
        elif args[i] in opts:
            opts[args[i]] = args[i + 1]
            i += 2
        else:
            rest.append(args[i])
            i += 1
    if opts["--mode"] not in smoke_run.SIZES:
        print(f"unknown mode {opts['--mode']}: use classic or widescreen")
        return 2
    if argv[1] in ("make", "make-prematch"):
        if len(rest) != 2:
            print(__doc__)
            return 2
        if argv[1] == "make-prematch":
            seed = int(opts["--seed"]) if opts["--seed"] is not None else None
            return make_prematch(os.path.abspath(rest[0]), os.path.abspath(rest[1]), opts["--dir"], seed, sets,
                                 opts["--out"])
        return make(os.path.abspath(rest[0]), os.path.abspath(rest[1]), opts["--dir"], all_leagues)
    if len(rest) != 5:
        print(__doc__)
        return 2
    days = int(opts["--days"]) if opts["--days"] is not None else None
    return play(os.path.abspath(rest[0]), os.path.abspath(rest[1]), opts["--dir"], rest[2], rest[3], rest[4],
                opts["--mode"], sets, days)


if __name__ == "__main__":
    sys.exit(main(sys.argv))
