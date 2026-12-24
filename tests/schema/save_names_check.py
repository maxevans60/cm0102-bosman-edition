#!/usr/bin/env python3
"""Names in a save against the game (editor research GE2, docs/research/2026-12-23-names-in-a-save.md).

Usage:
    python3 tests/schema/save_names_check.py <cm0102_recomp> <game folder> <save> --keep <folder> [--year 2008]

<save> is a path, or a name in the test fixtures folder (FIXTURES_DIR), of a fan-out checkpoint of 1 July of --year (the test fixture schema-cp-2008.sav, with its .shapes file).
tools/save/edit_names.py writes three saves of it:
    names       one person gets the second name of a row that the table holds (a row reused), three get a new first,
                second and common name (rows added at the end of the three tables)
    short       the names save with the count of each changed name table in index.dat one above the rows of its part
    bad_id      the names save with a wrong id (+0x33) in each added row
Then the game:
    - names load: loads the save and saves at day 0. No box, exit 0, no load repair line. The game's save holds the
      added rows with the same bytes at the same rows, the count of index.dat of each name table one higher than the
      input save, and each edited person links to the rows that the edit gave him
    - names season: the names save as the checkpoint of a fan-out leg of one season at RECOMP_TURBO=6 with
      RECOMP_CHECKS=1. No box, exit 0, no daily check line, and the July save holds the same rows and links
    - short load: records what the game does with a part shorter than its count (the load must not go on with a
      half-read table: a box or a refused load passes, a save with the names fails)
    - bad_id load: the game's save gives each person whose name row has a wrong id the wrong id as his link (the save
      writes the row's +0x33, 0x52e434): the proof that an added row needs id = row
Exit code 0 when every check passes, 1 on a failure, 77 when a path is missing. The keep folder holds the saves, the
leg folders and check.txt.
"""
import concurrent.futures
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path[:0] = [os.path.join(REPO, d) for d in ("tools/save", "tests/seasons", "tests/fixtures", "tests/smoke")]
import edit_names  # noqa: E402
import savfile  # noqa: E402

SKIP = 77
# staff row, kind, name: one existing name, three new ones (the 2008 fixture: Arsenal players).
EDITS = [("1297", "second", "Shearer"), ("4830", "second", "Almunianne"), ("23635", "first", "Kylezz"),
         ("34821", "common", "Nacer Bazé")]


def arg(argv, name, default=None):
    if name in argv:
        i = argv.index(name)
        value = argv[i + 1]
        del argv[i:i + 2]
        return value
    return default


def edit(src, out, extra):
    args = [src, out] + [x for e in EDITS for x in ("--set",) + e] + extra
    r = subprocess.run([sys.executable, os.path.join(REPO, "tools/save/edit_names.py")] + args, capture_output=True,
                       text=True)
    if r.returncode:
        raise SystemExit(f"edit_names.py failed: {r.stdout}{r.stderr}")
    return r.stdout


def state(path):
    """{kind: rows}, {staff row: {kind: row}} and {(kind, row): text} of the added rows and edited people."""
    n = edit_names.Names(savfile.Sav(path))
    rows = {k: n.rows(k) for k in edit_names.KINDS}
    people = {int(s): n.person(int(s)) for s, _, _ in EDITS}
    texts = {(k, r): bytes(edit_names.text_of(n.row(k, r))) for s, k, _ in EDITS for r in [people[int(s)][k]]
             if 0 <= r < rows[k]}
    ids = {(k, r): edit_names.s32(n.row(k, r), edit_names.NAME_ID) for (k, r) in texts}
    return rows, people, texts, ids


def game_lines(folder):
    out = []
    for root, _, files in os.walk(folder):
        for f in files:
            if f == "stderr.txt":
                with open(os.path.join(root, f), errors="replace") as h:
                    out += [line.strip() for line in h if "check failed" in line or "load repair" in line]
    return out


def main(argv):
    argv = list(argv)
    keep = arg(argv, "--keep")
    year = int(arg(argv, "--year", "2008"))
    if len(argv) != 4 or not keep:
        print(__doc__)
        return 2
    if not os.path.exists(argv[3]):   # a name in the test fixtures folder (tests/fixtures/fixtures.py, DEFAULT_DIR)
        argv[3] = os.path.join(os.environ.get("FIXTURES_DIR", "/Users/max/Projects/cm0102/test-fixtures"), argv[3])
    program, game, save = (os.path.abspath(p) for p in argv[1:4])
    for p in (program, game, save):
        if not os.path.exists(p):
            print(f"skip: {p} is missing")
            return SKIP
    import fanout_run as fr
    import soak_run as sr
    keep = os.path.abspath(keep)
    os.makedirs(keep, exist_ok=True)
    lines, fails = [], []

    def note(s):
        lines.append(s)
        print(s, flush=True)

    def fail(s):
        fails.append(s)
        note("FAIL  " + s)

    saves = {}
    for name, extra in (("names", []), ("short", ["--short-part"]), ("bad_id", ["--bad-id"])):
        folder = os.path.join(keep, name)
        shutil.rmtree(folder, ignore_errors=True)
        os.makedirs(os.path.join(folder, "ckpt"))
        out = os.path.join(folder, "ckpt", f"cp-{year}.sav")
        note(f"edit  {name}:\n" + edit(save, out, extra).rstrip())
        if os.path.exists(save + ".shapes"):
            shutil.copyfile(save + ".shapes", out + ".shapes")
        saves[name] = out
    before = state(save)[0]
    want_rows, want_people, want_texts, _ = state(saves["names"])
    for k in edit_names.KINDS:
        if want_rows[k] != before[k] + 1:
            fail(f"names: the edit gave {want_rows[k]} {k} rows, the input has {before[k]}")

    o = dict(program=program, game=game, first=year, last=year + 1, seed=1, timeout=3600, keep=keep)
    oo = fr.options(o)

    def load(name):
        work = os.path.join(keep, name, "load")
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work)
        fr.gate(keep)
        code, took, box = sr.load_leg(oo, work, saves[name], "0")
        return code, took, box, os.path.join(work, "user", "samesave.sav")

    def season():
        folder = os.path.join(keep, "names")
        fan = os.path.join(folder, "fan")
        shutil.rmtree(fan, ignore_errors=True)
        r = subprocess.run([sys.executable, os.path.join(REPO, "tests/seasons/fanout_run.py"), program, game,
                            "--checkpoints", os.path.join(folder, "ckpt"), "--keep", fan, "--first", str(year),
                            "--last", str(year + 1), "--available", "--games", "1", "--timeout", "3600",
                            "--env", "RECOMP_TURBO=6", "--env", "RECOMP_CHECKS=1"],
                           capture_output=True, text=True, errors="replace")
        with open(os.path.join(folder, "fanout.out"), "w") as f:
            f.write(r.stdout + r.stderr)
        tsv = os.path.join(fan, "fanout.tsv")
        legs = [line.split("\t") for line in open(tsv).read().splitlines()[1:]] if os.path.exists(tsv) else []
        return r.returncode, legs, os.path.join(folder, "ckpt", f"cp-{year + 1}.sav")

    def same_names(path, what):
        rows, people, texts, ids = state(path)
        wrong = [k for k in edit_names.KINDS if rows[k] != want_rows[k]]
        wrong += [f"staff {s}" for s in want_people if people[s] != want_people[s]]
        wrong += [f"{k} row {r}" for (k, r), t in want_texts.items() if texts.get((k, r)) != t]
        wrong += [f"{k} row {r} id {i}" for (k, r), i in ids.items() if i != r]
        if wrong:
            fail(f"{what}: {len(wrong)} differences, first {wrong[:4]}")
        else:
            note(f"ok    {what}: the save holds {', '.join(f'{want_rows[k]} {k}' for k in edit_names.KINDS)} rows, "
                 f"the added rows with their text and id, and the links of all {len(want_people)} people")

    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        loads = {n: pool.submit(load, n) for n in saves}
        fan = pool.submit(season)
        code, took, box, saved = loads["names"].result()
        said = game_lines(os.path.join(keep, "names", "load"))
        if box or code or not os.path.exists(saved) or said:
            fail(f"names load: code {code}, box {box!r}, save {os.path.exists(saved)}, lines {said[:3]}")
        else:
            note(f"ok    names load: the game loaded the save in {took:.0f} s with no box and no repair line")
            same_names(saved, "names load")
        code, took, box, saved = loads["short"].result()
        if os.path.exists(saved) or not (box or code):
            fail(f"short load: code {code}, box {box!r}, save {os.path.exists(saved)}: expected a box or a failed "
                 f"load and no save")
        else:
            note(f"ok    short load: the game did not go on: code {code}, box {box!r}, save {os.path.exists(saved)}")
        code, took, box, saved = loads["bad_id"].result()
        if box or code or not os.path.exists(saved):
            fail(f"bad_id load: code {code}, box {box!r}, save {os.path.exists(saved)}")
        else:
            people = state(saved)[1]
            moved = [(s, k, people[int(s)][k]) for s, k, t in EDITS if t != "Shearer"
                     and people[int(s)][k] == want_people[int(s)][k] + 1000]
            if len(moved) == 3:
                note(f"ok    bad_id load: the game saved each person with the wrong id of his row as his link: {moved}")
            else:
                fail(f"bad_id load: links {[(s, people[int(s)]) for s, _, _ in EDITS]}, expected ids 1000 higher")
        rc, legs, july = fan.result()
        leg = legs[0] if legs else None
        said = game_lines(os.path.join(keep, "names", "fan"))
        if rc or not leg or leg[2] != "ok" or not os.path.exists(july) or said:
            fail(f"names season: fanout exit {rc}, leg {leg}, July save {os.path.exists(july)}, lines {said[:3]}")
        else:
            note(f"ok    names season: {leg[1]} played at turbo 6 with the daily checks in {leg[3]} s, no box, no "
                 f"check line")
            same_names(july, "names season")
    with open(os.path.join(keep, "check.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"{len(fails)} failures" if fails else "all passed")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
