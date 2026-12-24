#!/usr/bin/env python3
"""Does a game play the same days in Turkish and in English? (0.8.16)

Usage: python3 tests/turkish/lang_diverge.py <cm0102_recomp> <game folder> <out folder> <save> <days> [--new-game <season>] [--env NAME=VALUE ...] [--dir <fixtures>]
Loads <save> (a file of the fixtures folder, for example start.sav) in each language, goes on holiday and takes the
save that the game makes after <days> days (RECOMP_SAVE_AFTER_DAYS). The two saves of the game must be equal except
for the text of the language; the report lists the differing byte ranges with their text. Exit 0: the saves are equal.
--lang N plays the second game in language N (default 13, Turkish); --env sets a variable in both runs, --env2 in the second run only (RECOMP_TURKISH_NAMES=off, RECOMP_TURKISH_SCREEN=off: the Turkish tables off)."""
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import turkish_run as tr  # noqa: E402

fixtures, smoke_run = tr.fixtures, tr.smoke_run
HOLIDAY = ["2500 click 45 165", "wait popup", "1000 click 150 427 | 199 474", "wait screen:0x6b2d80", "500 dump {d}/NAME-d.bmp", "1000 click 705 572", "1300 dump {d}/NAME-e.bmp",
           "3000000 quit"]
SHOTS = ["20000 dump {d}/NAME-1.bmp", "30000 dump {d}/NAME-2.bmp"]


def run_language(program, game, out, folder, save, days, language, env, name, year=None):
    with tempfile.TemporaryDirectory(prefix="cm0102-diverge-") as work:
        user = os.path.join(work, "user")
        os.makedirs(user)
        fixtures.write_settings(user, tr.MODE, [("changing_rules", "on")] if year else [])
        if not (tr.play(program, game, user, out, "pick-" + name, tr.PICK) and tr.language_of(user) == tr.TURKISH):
            return None
        tr.set_language(user, language)
        if year:        # a new game of England in that season instead of a loaded save
            env = dict(env, RECOMP_START_SEASON=str(year),
                       RECOMP_RULES_TABLE=os.path.join(os.path.dirname(program), "seasons", "rules.tsv"))
            # England chosen by the steps: the default league of a new game is that of the language (Turkey for 13)
            sys.path.insert(0, os.path.join(HERE, "..", "seasons"))
            import rules_report_check as rrc
            league = rrc.league_steps(["England"], [])
            begin = tr.LATER + league[league.index("2500 click 277 177"):league.index("wait first-news") + 1]
        else:
            shutil.copyfile(os.path.join(folder, save), os.path.join(user, save))
            begin = tr.LATER + tr.LOAD
        steps = smoke_run.scaled_steps(tr.MODE, out, begin + ["1500 dump {d}/NAME-0.bmp".replace("NAME", name)] + [x.replace("NAME", name) for x in HOLIDAY[:-1]] + [x.replace("NAME", name) for x in SHOTS] + HOLIDAY[-1:])
        run_env = dict(env, RECOMP_SAVE_AFTER_DAYS=str(days))
        r, took = fixtures.run(program, game, tr.MODE, user, steps, run_env, 2400)
        with open(os.path.join(out, "diverge-%s.txt" % name), "w", encoding="utf-8", errors="replace") as f:
            f.write(r.stderr)
        result = os.path.join(user, smoke_run.SAVE_NAME)
        print(f"{name}: code {r.returncode} after {took:.0f} s")
        if not os.path.exists(result):
            return None
        target = os.path.join(out, "diverge-%s.sav" % name)
        shutil.copyfile(result, target)
        return target


def ranges(a, b):
    """The ranges of bytes where two files differ (start, end), close ranges joined."""
    out = []
    for i in range(min(len(a), len(b))):
        if a[i] != b[i]:
            if out and i - out[-1][1] <= 8:
                out[-1][1] = i + 1
            else:
                out.append([i, i + 1])
    return out


def main(argv):
    year = int(argv[argv.index("--new-game") + 1]) if "--new-game" in argv else None
    if len(argv) < 6:
        print(__doc__)
        return 2
    program, game, out, save, days = os.path.abspath(argv[1]), os.path.abspath(argv[2]), os.path.abspath(argv[3]), argv[4], int(argv[5])
    folder = argv[argv.index("--dir") + 1] if "--dir" in argv else fixtures.DEFAULT_DIR
    env = dict(a.split("=", 1) for i, a in enumerate(argv) if i and argv[i - 1] == "--env")
    os.makedirs(out, exist_ok=True)
    second = int(argv[argv.index("--lang") + 1]) if "--lang" in argv else tr.TURKISH
    env2 = dict(env, **dict(a.split("=", 1) for i, a in enumerate(argv) if i and argv[i - 1] == "--env2"))
    saves = [run_language(program, game, out, folder, save, days, lang, e, name, year) for lang, e, name in ((tr.ENGLISH, env, "en"), (second, env2, "tr"))]
    if not all(saves):
        print("FAIL: no save")
        return 1
    a, b = (open(s, "rb").read() for s in saves)
    diff = ranges(a, b)
    print(f"sizes {len(a)} {len(b)}; {len(diff)} differing ranges, {sum(e - s for s, e in diff)} bytes")
    for s, e in diff[:60]:
        print("%8d %5d  EN %r  TR %r" % (s, e - s, a[max(0, s - 6):e + 6][:70], b[max(0, s - 6):e + 6][:70]))
    return 0 if a == b else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
