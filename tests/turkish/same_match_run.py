#!/usr/bin/env python3
"""A Turkish game plays the same match as an English game (display-only rule, Q152).

Usage:
    python3 tests/turkish/same_match_run.py <cm0102_recomp> <game folder> <out folder> [seeds, default 1,2,3]
        [--dir <fixtures folder>]

Plays the Basel friendly of prematch.sav (tests/fixtures/fixtures.py) once in an English game and once in a Turkish
game with the same seed (-seed) and the same clicks. RECOMP_PROBE_RND=1 (commentary.c) writes a line each time the
pointer of the game's random pool changes at a commentary step, so the lines are the sequence of the match's random
draws. The test needs both sequences to be equal, and the game saved after the match (RECOMP_SAVE_AFTER_DAYS=smoke_run.MATCH_DAYS, as smoke_run.py --match) to be equal. Anything that the
Turkish text changes before it reaches a decision of the engine (the width of a commentary line, 0x6d7b00 with 0x5e5ad0)
shows as a different sequence from the first line that differs.
Exit code 0 when every seed is equal. The logs and the sequences go to <out folder>.
"""
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402
import turkish_run as tr  # noqa: E402

# The labels of the match buttons in Turkish (the button text of the English game, as turkish_run.py "match" clicks them).
TURKISH_LABELS = {"wait label:Kick Off": "wait label:Ma%E7%90%0ABa%A4lat",
                  "wait label:Re-start 600000": "wait label:Ma%E7a%0ADevam 600000",
                  "wait label:Continue 600000": "wait label:Oyuna%0ADevam 600000"}
# Game Settings: the Language list, then Türkçe or English (the same clicks in both games, so the heap blocks of the
# two games are alike and a saved game differs only where the game itself differs)
PICK = {"tr": ["3000 click 593 160", "5000 click 496 369"], "en": ["3000 click 593 160", "5000 click 496 161"]}


def steps_for(program, lang):
    """The steps of smoke_run.py --match (no click ends the intro: with it, runs on a busy machine played other matches),
    in Turkish after a first start that picks Türkçe."""
    load = smoke_run.without_intro_click(smoke_run.load_steps(fixtures))
    at = next(i for i, s in enumerate(load) if s.startswith(smoke_run.SETTINGS_WAIT)) + 1
    load[at:at] = PICK[lang]
    click = smoke_run.speed_click(program, "very-fast")
    match = [click if s == smoke_run.SPEED_CLICKS["very-fast"] else s for s in smoke_run.MATCH_STEPS_ORIGINAL]
    if lang == "tr":
        match = [TURKISH_LABELS.get(s, s) for s in match]
    return load + match


# A part of the saved game holds game memory addresses (0x70000000 to 0x74000000 here), which move with the heap of
# each game, so two games that play alike differ there. The words that are addresses in both games do not count.
UNINIT_PARTS = ("ban_history.tmp", "discipline.dat", "match_stats_matches.tmp", "club records.dat", "staff history.tmp")


def is_address(word):
    return 0x70000000 <= word < 0x74000000


def real_differences(x, y):
    """The number of bytes that differ and are not inside a word that is an address in both games."""
    if len(x) != len(y):
        return max(len(x), len(y))
    covered = set()
    count = 0
    for i in (i for i in range(len(x)) if x[i] != y[i]):
        if i in covered:
            continue
        for start in range(max(0, i - 3), min(i, len(x) - 4) + 1):
            if is_address(struct.unpack_from("<I", x, start)[0]) and is_address(struct.unpack_from("<I", y, start)[0]):
                covered.update(range(start, start + 4))
                break
        else:
            count += 1
    return count


def play(program, game, lang, seed, out, dir_):
    """One match. Returns (exit code, probe lines, hashes of the saved games)."""
    os.makedirs(out, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="cm0102-same-match-") as work:
        user = os.path.join(work, "user")
        os.makedirs(user)
        fixtures.write_settings(user, tr.MODE, [])
        shutil.copyfile(os.path.join(dir_, "prematch.sav"), os.path.join(user, "prematch.sav"))
        cfg = os.path.join(user, "game.cfg")      # no game.cfg: the first start shows Game Settings, as in the clicks below
        if os.path.exists(cfg):
            os.remove(cfg)
        steps = smoke_run.scaled_steps(tr.MODE, out, steps_for(program, lang))
        home = os.path.join(work, "home")
        os.makedirs(home)
        env = dict(os.environ, HOME=home, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", RECOMP_NO_BOX="1",
                   RECOMP_USER_DIR=user, RECOMP_FIXED_CLOCK="1", RECOMP_SCRIPT="; ".join(steps), RECOMP_PROBE_RND="1",
                   RECOMP_SAVE_AFTER_DAYS=str(smoke_run.MATCH_DAYS), RECOMP_IDLE_COUNT="1")   # as --match
        run = subprocess.run([program, "--game", game, "-seed", str(seed)], env=env, capture_output=True, text=True,
                             errors="replace", timeout=900)
        log = os.path.join(out, f"{lang}-s{seed}.txt")
        with open(log, "w", encoding="utf-8", errors="replace") as f:
            f.write(run.stderr)
        probes = re.findall(r"probe: step (\d+) ptr (\d+) off (\d+)", run.stderr)
        saves = {}
        path = os.path.join(user, smoke_run.SAVE_NAME)
        if os.path.exists(path):
            shutil.copyfile(path, os.path.join(out, f"{lang}-s{seed}.sav"))
            saves = {name: data for name, (data, _size) in smoke_run.save_files(path).items()}
        return run.returncode, probes, saves


def main():
    args = [a for a in sys.argv[1:]]
    dir_ = fixtures.DEFAULT_DIR
    if "--dir" in args:
        at = args.index("--dir")
        dir_ = args[at + 1]
        del args[at:at + 2]
    program, game, out = args[:3]
    if not os.path.exists(os.path.join(dir_, "prematch.sav")):
        print("skipped: no prematch.sav in", dir_)
        return 77
    seeds = (args[3] if len(args) > 3 else "1,2,3").split(",")
    # A match takes about ten minutes of real time (the commentary lines wait), so the plays run side by side.
    with ThreadPoolExecutor(max_workers=2 * len(seeds)) as pool:
        jobs = {(seed, lang): pool.submit(play, program, game, lang, seed, out, dir_) for seed in seeds for lang in ("en", "tr")}
        runs = {key: job.result() for key, job in jobs.items()}
    ok = True
    for seed in seeds:
        en, tu = runs[(seed, "en")], runs[(seed, "tr")]
        for name, run in (("en", en), ("tr", tu)):
            with open(os.path.join(out, f"{name}-s{seed}.pool"), "w") as f:
                f.write("\n".join(" ".join(p) for p in run[1]) + "\n")
        same_pool = en[1] == tu[1] and len(en[1]) > 100
        first = next((i for i, (a, b) in enumerate(zip(en[1], tu[1])) if a != b), None)
        names = set(en[2]) | set(tu[2])
        real = {n: real_differences(en[2].get(n, b""), tu[2].get(n, b"")) for n in names}
        differing = sorted(n for n in real if real[n] and n not in UNINIT_PARTS)
        loose = {n: real[n] for n in UNINIT_PARTS if real.get(n)}
        same_saves = len(names) > 0 and not differing
        good = en[0] == 0 and tu[0] == 0 and same_pool and same_saves
        print(f"seed {seed}: exit {en[0]}/{tu[0]}, pool steps {len(en[1])}/{len(tu[1])}, "
              f"{'pool equal' if same_pool else 'pool differs from step ' + str(first)}, "
              f"saves {'equal' if same_saves else 'differ in ' + ', '.join(differing[:6])} ({len(en[2])}/{len(tu[2])} files, "
              f"not counted, bytes of unset memory: {loose}) -> "
              f"{'ok' if good else 'FAIL'}",
              flush=True)
        ok = ok and good
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
