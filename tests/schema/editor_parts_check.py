#!/usr/bin/env python3
"""The save parts of Bosman Editor in the game (spec slice 2, src/recomp_rt/win/editor_parts.h).

Usage:
    python3 tests/schema/editor_parts_check.py <cm0102_recomp> <game folder> [--old <program>] [--keep <folder>]

The script loads start.sav of the test fixtures folder (a save of a build before 0.8.4, with no schema mark) and a copy
of it with an edited part, as Bosman Editor writes it (app release 0.2.0-test, 2 edits). Four runs play at once:
    plain-save   the save without the mark loads, and the save that the game then writes holds the schema mark. Its
                 schema version, read through the schema file (packaging/schema.json: save.schema_mark and
                 save.own_parts), equals the schema_version of that file. It holds no edited part.
    plain-box    after the load an error box with the title of the original's checks (RECOMP_TEST_EDITOR_BOX=1), and
                 the display report: neither says "edited".
    edited-box   the same with the edited save: the box text and the display report say that the save is edited.
    edited-save  the edited save loads, and the save that the game writes holds the same edited part and the mark.
    off-save     the same with the season code off (RECOMP_SEASON_CODE=off), which has its own save and load paths.
The game release in each mark must be the version of CMakeLists.txt (project VERSION).
--old <program>: one more run, after the others: a game of another build (0.8.3) loads the save of edited-save, which
holds both parts, and saves. It must load and save with no box: 0.8.3 ignores the parts it does not know.
--keep <folder> keeps the user folders of the runs (the picture of the box is edited-box/shots/box.bmp).
Exit code 0 when every check passes, 1 on a failure, 77 (skip) when the program, the game folder or start.sav is
missing.
"""
import concurrent.futures
import json
import os
import shutil
import struct
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "save"))
sys.path.insert(0, os.path.join(REPO, "tests", "fixtures"))
import savfile  # noqa: E402
import fixtures  # noqa: E402  (tests/fixtures/fixtures.py; it puts tests/smoke on the path)
import smoke_run  # noqa: E402

SKIP = 77
SAVE = "start.sav"
APP = "0.2.0-test"
COUNT = 2
BOX_TEXT = "v3.9.68 editor_test.cpp 1"


def arg(argv, name):
    if name in argv:
        k = argv.index(name)
        value = argv[k + 1]
        del argv[k:k + 2]
        return value
    return None


def schema():
    return json.load(open(os.path.join(REPO, "packaging", "schema.json")))


def field(layout, name):
    return next(f for f in layout["fields"] if f["name"] == name)


def edited_part(sch):
    """The bytes of an edited part as the schema file describes it."""
    name = sch["save"]["edited_part"]["part"]
    layout = sch["save"]["own_parts"][name]
    data = bytearray(layout["size"])
    struct.pack_into("<I", data, field(layout, "part_version")["offset"], 1)
    struct.pack_into("<I", data, field(layout, "length")["offset"], layout["size"])
    app = field(layout, "app_release")
    data[app["offset"]:app["offset"] + len(APP)] = APP.encode()
    struct.pack_into("<I", data, field(layout, "edit_count")["offset"], COUNT)
    struct.pack_into("<I", data, field(layout, "schema_version")["offset"], sch["schema_version"])
    return name, bytes(data)


def read_mark(sch, path):
    """(schema version, game release) of the save's schema mark, read through the schema file; None with no mark."""
    name = sch["save"]["schema_mark"]["part"]
    layout = sch["save"]["own_parts"][name]
    sav = savfile.Sav(path)
    if not any(m.name == name for m in sav.real_members()):
        return None
    data = sav.read_member(name)
    if len(data) < layout["size"] or struct.unpack_from("<I", data, field(layout, "length")["offset"])[0] > len(data):
        return ("damaged", "")
    f = field(layout, sch["save"]["schema_mark"]["field"])
    version = struct.unpack_from("<I", data, f["offset"])[0]
    g = field(layout, "game_release")
    release = data[g["offset"]:g["offset"] + g["size"]].split(b"\0")[0].decode("latin-1")
    return version, release


def release():
    """The version of the game build (project VERSION in CMakeLists.txt), which the mark holds."""
    import re
    text = open(os.path.join(REPO, "CMakeLists.txt")).read()
    return re.search(r"^project\([^)]*VERSION\s+([0-9.]+)", text, re.M).group(1)


def play(program, game, work, name, save, env, steps):
    run = os.path.join(work, name)
    user, shots = os.path.join(run, "user"), os.path.join(run, "shots")
    os.makedirs(user)
    os.makedirs(shots)
    shutil.copyfile(save, os.path.join(user, os.path.basename(save)))
    fixtures.write_settings(user, "classic", [])
    steps = smoke_run.scaled_steps("classic", shots, steps)
    r, took = fixtures.run(program, game, "classic", user, steps, dict(env, RECOMP_SCREEN_LOG="1"), 900)
    with open(os.path.join(run, "stderr.txt"), "w", encoding="latin-1", errors="replace") as f:
        f.write(r.stderr)
    report = os.path.join(user, "display-report.txt")
    return {"code": r.returncode, "took": took, "log": r.stderr, "user": user,
            "report": open(report, encoding="latin-1").read() if os.path.exists(report) else None,
            "saved": os.path.join(user, smoke_run.SAVE_NAME)}


def boxes(log):
    return [ln for ln in log.splitlines() if ln.startswith("recomp: message box from")]


def main(argv):
    old = arg(argv, "--old")
    keep = arg(argv, "--keep")
    if len(argv) != 3:
        print(__doc__)
        return 2
    program, game = argv[1], argv[2]
    source = os.path.join(fixtures.DEFAULT_DIR, SAVE)
    for path in (program, game, source) + ((old,) if old else ()):
        if not os.path.exists(path):
            print(f"SKIP  {path} is missing")
            return SKIP
    sch = schema()
    fails = []
    work = keep or tempfile.mkdtemp(prefix="cm0102-editor-parts-")
    os.makedirs(work, exist_ok=True)
    try:
        if read_mark(sch, source) is not None:
            print(f"SKIP  {SAVE} already holds the schema mark: it is no save of 0.8.3")
            return SKIP
        edited = os.path.join(work, "edited", SAVE)
        os.makedirs(os.path.dirname(edited))
        sav = savfile.Sav(source)
        part, part_bytes = edited_part(sch)
        sav.add_member(part, part_bytes)
        sav.save(edited)

        save_steps = fixtures.LOAD_STEPS + ["600000 quit"]
        box_steps = [s for s in fixtures.LOAD_STEPS if s != "wait first-news"] + \
            ["wait box", "1500 dump {d}/box.bmp", "2000 report", "2500 quit"]
        runs = {
            "plain-save": (source, {"RECOMP_SAVE_AFTER_DAYS": "0"}, save_steps),
            "plain-box": (source, {"RECOMP_TEST_EDITOR_BOX": "1"}, box_steps),
            "edited-box": (edited, {"RECOMP_TEST_EDITOR_BOX": "1"}, box_steps),
            "edited-save": (edited, {"RECOMP_SAVE_AFTER_DAYS": "0"}, save_steps),
            "off-save": (edited, {"RECOMP_SAVE_AFTER_DAYS": "0", "RECOMP_SEASON_CODE": "off"}, save_steps),
        }
        with concurrent.futures.ThreadPoolExecutor(len(runs)) as pool:
            jobs = {n: pool.submit(play, program, game, work, n, *v) for n, v in runs.items()}
            got = {n: j.result() for n, j in jobs.items()}
        for n, g in got.items():
            print(f"run   {n}: code {g['code']} in {g['took']:.0f} s")

        # The saves: a save without the mark loads (0.8.3 and before), and each new save holds the mark.
        for n in ("plain-save", "edited-save", "off-save"):
            g = got[n]
            if not os.path.exists(g["saved"]):
                fails.append(f"{n}: the game did not load and save (code {g['code']}): {g['log'][-600:]}")
                continue
            if boxes(g["log"]):
                fails.append(f"{n}: a box showed: {boxes(g['log'])[0]}")
            mark = read_mark(sch, g["saved"])
            if mark is None:
                fails.append(f"{n}: the new save holds no {sch['save']['schema_mark']['part']}")
            elif mark[0] != sch["schema_version"] or mark[1] != release():
                fails.append(f"{n}: the mark gives schema version {mark[0]} and release '{mark[1]}', the schema file "
                             f"{sch['schema_version']} and CMakeLists.txt {release()}")
            else:
                print(f"ok    {n}: the new save holds schema version {mark[0]} (game {mark[1]}), read through the "
                      f"schema file")
        if os.path.exists(got["plain-save"]["saved"]):
            if any(m.name == part for m in savfile.Sav(got["plain-save"]["saved"]).real_members()):
                fails.append(f"plain-save: a save that is not edited got {part}")
            else:
                print(f"ok    plain-save: the save of 0.8.3 loaded, and its new save holds no {part}")
        for n in ("edited-save", "off-save"):
            if not os.path.exists(got[n]["saved"]):
                continue
            s = savfile.Sav(got[n]["saved"])
            have = s.read_member(part) if any(m.name == part for m in s.real_members()) else None
            if have != part_bytes:
                fails.append(f"{n}: the new save does not hold the same {part} ({have!r})")
            else:
                print(f"ok    {n}: the new save holds the same {part}")

        # The reports: the error box and the display report.
        want_box = f"{BOX_TEXT} - edited save (Bosman Editor {APP})"
        want_line = f"Edited save: changed by Bosman Editor {APP}, {COUNT} times"
        for n, edited_run in (("plain-box", False), ("edited-box", True)):
            g = got[n]
            shown = [b for b in boxes(g["log"]) if ": Error: " in b]
            if not shown:
                fails.append(f"{n}: no error box (code {g['code']}): {g['log'][-600:]}")
                continue
            text = shown[0].split(": Error: ", 1)[1]
            if text != (want_box if edited_run else BOX_TEXT):
                fails.append(f"{n}: the error box says '{text}'")
            else:
                print(f"ok    {n}: the error box says '{text}'")
            if not os.path.exists(os.path.join(os.path.dirname(g["user"]), "shots", "box.bmp")):
                fails.append(f"{n}: no picture of the box")
            if g["report"] is None:
                fails.append(f"{n}: no display report")
            elif edited_run != (want_line in g["report"]) or (not edited_run and "Edited save" in g["report"]):
                fails.append(f"{n}: the display report {'lacks' if edited_run else 'has'} the edited line")
            else:
                print(f"ok    {n}: the display report {'says' if edited_run else 'does not say'} that the save is "
                      f"edited")

        # 0.8.3 loads a save with both parts and saves it.
        if old:
            marked = got["edited-save"]["saved"]
            if not os.path.exists(marked):
                fails.append("old: no save of edited-save to load")
            else:
                src = os.path.join(work, "marked", SAVE)
                os.makedirs(os.path.dirname(src))
                shutil.copyfile(marked, src)
                g = play(old, game, work, "old-load", src, {"RECOMP_SAVE_AFTER_DAYS": "0"}, save_steps)
                print(f"run   old-load: code {g['code']} in {g['took']:.0f} s ({old})")
                if not os.path.exists(g["saved"]) or boxes(g["log"]):
                    fails.append(f"old-load: the other build did not load and save the marked save (code "
                                 f"{g['code']}): {(boxes(g['log']) or [g['log'][-600:]])[0]}")
                else:
                    kept = [m.name for m in savfile.Sav(g["saved"]).real_members() if m.name in (part,
                            sch["save"]["schema_mark"]["part"])]
                    print(f"ok    old-load: the other build loaded the save with the schema mark and the edited "
                          f"part and saved it (its save holds {', '.join(kept) or 'neither part'})")
    finally:
        if not keep:
            shutil.rmtree(work, ignore_errors=True)
    for f in fails:
        print(f"FAIL  {f}")
    print("FAIL" if fails else "PASS")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
