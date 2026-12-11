#!/usr/bin/env python3
"""Star style check (issue 249, 0.8.5): the yellow star or the original's "*" for your own three best players.

Usage:
    python3 tests/smoke/star_style_run.py <cm0102_recomp> <game folder> <out folder> [--dir <fixtures folder>]
        [--mode classic|widescreen]...

Saved test game: start.sav (tests/fixtures/fixtures.py, Arsenal 14.7.01). For each mode (both when no --mode is
given) it runs star_style = star, star_style = asterisk and star_players = off with asterisk, at the same time. Each
run opens the Arsenal squad (dump 1-own), the squad of another club (dump 2-other), goes on holiday and saves 6 game
days after the load.

Checks:
    - asterisk writes a line "recomp: star asterisk staff <staff> <name>" for three players, and the game's text of
      the name has no "*" (a character of its own moves the game's memory). The own squad dump has the pixels of three
      drawn asterisks and no pixel of the yellow star.
    - star writes no asterisk line, and its own squad dump has the yellow pixels of the stars and no asterisk.
    - star_players = off writes no asterisk line and has no asterisk.
    - The saves of the three runs of a mode are equal byte for byte (Q152).
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "fixtures"))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402

TOUR = [
    "2500 click 45 165",                    # the manager's menu
    "4000 click 150 156 | 199 203",         # Arsenal Squad
    "wait screen:0x454900",
    "3000 dump {d}/1-own.bmp",
    "4000 click 45 210",                    # Competitions
    "5500 move 150 282 | 183 345",          # England
    "6500 move 270 285 | 320 345",          # Premier Division
    "7000 click 270 285 | 320 345",
    "10000 click 225 293 | 356 389",        # Birmingham in the table
    "13000 click 169 97",                   # Squad
    "16000 dump {d}/2-other.bmp",
    "17000 click 45 165",                   # the manager's menu
    "19000 click 150 427 | 199 474",        # Go on Holiday
    "21500 click 705 572",                  # Please Confirm: Yes
]
SAVE_DAYS = 6
RUNS = {
    "star": [("star_style", "star")],
    "asterisk": [("star_style", "asterisk")],
    "players-off": [("star_style", "asterisk"), ("star_players", "off")],
}
LINE = re.compile(r"recomp: star asterisk staff (\d+) (.*)")


def run(program, game, folder, mode, name, out):
    os.makedirs(out, exist_ok=True)
    work = tempfile.mkdtemp(prefix="cm0102-star-")
    user = os.path.join(work, "user")
    os.makedirs(user)
    shutil.copyfile(os.path.join(folder, "start.sav"), os.path.join(user, "start.sav"))
    fixtures.write_settings(user, mode, RUNS[name])
    steps = smoke_run.scaled_steps(mode, out, fixtures.LOAD_STEPS) + smoke_run.scaled_steps(mode, out, TOUR)
    env = {"RECOMP_SCREEN_LOG": "1", "RECOMP_STAR_LOG": "1", "RECOMP_SAVE_AFTER_DAYS": str(SAVE_DAYS)}
    r, _ = fixtures.run(program, game, mode, user, steps + ["600000 quit"], env, 1200)
    with open(os.path.join(out, "stderr.txt"), "w") as f:
        f.write(r.stderr)
    result = os.path.join(user, smoke_run.SAVE_NAME)
    if os.path.exists(result):
        shutil.copyfile(result, os.path.join(out, smoke_run.SAVE_NAME))
    shutil.rmtree(work, ignore_errors=True)
    for f in sorted(os.listdir(out)):
        if f.endswith(".bmp") and shutil.which("sips"):
            subprocess.run(["sips", "-s", "format", "png", os.path.join(out, f), "--out",
                            os.path.join(out, f[:-4] + ".png")], capture_output=True)
    return r.returncode, r.stderr


# The full pixels of the drawn "*" are one green step off the white of the name (draw.c draw_asterisk_after).
ASTERISK_RGB = (255, 251, 255)
ASTERISK_PIXELS = 14        # full pixels of one "*"


def pixels(path, wanted):
    if not os.path.exists(path):
        return -1
    w, _, bpp, rows = smoke_run.read_bmp(path)
    return sum(wanted(row[i + 2], row[i + 1], row[i]) for row in rows for i in range(0, w * bpp, bpp))


def yellow_pixels(path):
    """Pixels of the yellow of the star (the original's text yellow, RGB565 0xFFE0)."""
    return pixels(path, lambda r, g, b: r >= 247 and g >= 247 and b <= 8)


def check(mode, results, out):
    problems = []
    for name, (code, _) in results.items():
        if code != 0:
            problems.append(f"{mode} {name}: exit code {code}")
    stars = {n: set(LINE.findall(log)) for n, (_, log) in results.items()}
    if len({s for s, _ in stars["asterisk"]}) != 3:
        problems.append(f"{mode} asterisk: {sorted(stars['asterisk'])}, expected three players")
    if any("*" in text for _, text in stars["asterisk"]):
        problems.append(f"{mode} asterisk: a '*' in the game's text: {sorted(stars['asterisk'])}")
    drawn = {n: pixels(os.path.join(out, n, "1-own.bmp"), lambda *p: p == ASTERISK_RGB) for n in RUNS}
    if drawn != {"star": 0, "asterisk": 3 * ASTERISK_PIXELS, "players-off": 0}:
        problems.append(f"{mode}: asterisk pixels on the own squad {drawn}")
    if stars["star"] or stars["players-off"]:
        problems.append(f"{mode}: an asterisk line in star or players-off")
    yellow = {n: yellow_pixels(os.path.join(out, n, "1-own.bmp")) for n in RUNS}
    if not yellow["star"] > yellow["players-off"] or yellow["asterisk"] != yellow["players-off"]:
        problems.append(f"{mode}: yellow pixels on the own squad {yellow}")
    saves = [os.path.join(out, n, smoke_run.SAVE_NAME) for n in RUNS]
    if not all(os.path.exists(s) for s in saves):
        problems.append(f"{mode}: a run made no save")
    else:
        data = [open(s, "rb").read() for s in saves]
        if data.count(data[0]) != len(data):
            problems.append(f"{mode}: the saves differ")
    return problems


def main(argv):
    args, modes, folder = [], [], fixtures.DEFAULT_DIR
    it = iter(argv[1:])
    for a in it:
        if a == "--mode":
            modes.append(next(it))
        elif a == "--dir":
            folder = next(it)
        else:
            args.append(a)
    if len(args) != 3:
        print(__doc__)
        return 2
    program, game, out = (os.path.abspath(a) for a in args)
    problems = []
    for mode in modes or ["classic", "widescreen"]:
        base = os.path.join(out, mode)
        with ThreadPoolExecutor(2) as pool:         # at most 2 games at a time
            results = dict(zip(RUNS, pool.map(
                lambda n: run(program, game, folder, mode, n, os.path.join(base, n)), RUNS)))
        problems += check(mode, results, base)
    for p in problems:
        print("FAIL:", p)
    print("PASS" if not problems else f"{len(problems)} problems", f"(dumps in {out})")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
