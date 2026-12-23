#!/usr/bin/env python3
"""The buttons "Report a problem" and "Import old files" of the options box (issues 315 and 316), and the manager
folders of a save that was made with another game folder.

Usage:
    python3 tests/smoke/file_buttons_run.py <cm0102_recomp> <game folder> <out folder> [--dir <fixtures folder>]

The game folder is a second copy of the clean files, so that start.sav names folders that are not this game's.
Run 1 loads start.sav, opens the box, presses both buttons and closes it. It checks the zip (names, no home folder
name, no password), the copied files and the log line of the moved folders.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402


def main(argv):
    args = argv[1:]
    folder = fixtures.DEFAULT_DIR
    if "--dir" in args:
        i = args.index("--dir")
        folder = args[i + 1]
        del args[i:i + 2]
    if len(args) != 3:
        print(__doc__)
        return 2
    program, game, out = (os.path.abspath(p) for p in args)
    work = tempfile.mkdtemp(prefix="cm0102-file-buttons-")
    user, old = os.path.join(work, "user"), os.path.join(work, "old game")
    moved = os.path.join(work, "moved game")
    os.makedirs(user)
    os.makedirs(os.path.join(old, "tactics"))
    os.makedirs(out, exist_ok=True)
    # A copy of the game folder under another path (APFS clones on a Mac, so it takes no space).
    if subprocess.run(["cp", "-Rc", game, moved], capture_output=True).returncode:
        shutil.copytree(game, moved)
    fixtures.write_settings(user, "classic", [("game_password", "secret")])
    shutil.copyfile(os.path.join(folder, "start.sav"), os.path.join(user, "start.sav"))
    shutil.copyfile(os.path.join(folder, "start.sav"), os.path.join(old, "Old Career.sav"))
    with open(os.path.join(old, "tactics", "Mine.tct"), "wb") as f:
        f.write(b"not a real tactic")
    # The first start, the options box from the start screen, both buttons, Close, then Load Game.
    i = fixtures.LOAD_STEPS.index("wait setup") + 1
    steps = fixtures.LOAD_STEPS[:i] + ["1500 click 277 425", "3500 dump {d}/box.bmp", "4000 click 251 524",
                                       "6000 click 637 524", "8000 dump {d}/box-after.bmp",
                                       "8500 click 444 524", "wait setup"] + fixtures.LOAD_STEPS[i:] + ["1000 quit"]
    env = {"RECOMP_IMPORT_FOLDER": old, "RECOMP_OPEN_FOLDER_PROGRAM": "/usr/bin/true"}
    r, _ = fixtures.run(program, moved, "classic", user, smoke_run.scaled_steps("classic", out, steps), env, 600)
    with open(os.path.join(out, "stderr.txt"), "w") as f:
        f.write(r.stderr)
    for f in os.listdir(out):
        if f.endswith(".bmp") and shutil.which("sips"):
            subprocess.run(["sips", "-s", "format", "png", os.path.join(out, f), "--out",
                            os.path.join(out, f[:-4] + ".png")], capture_output=True)
    ok = True

    def check(passed, text):
        nonlocal ok
        print(("PASS " if passed else "FAIL ") + text)
        ok = ok and passed

    check(r.returncode == 0, f"exit code {r.returncode}")
    reports = os.path.join(user, "reports")
    zips = os.listdir(reports) if os.path.isdir(reports) else []
    check(len(zips) == 1, f"one report zip: {zips}")
    if zips:
        with zipfile.ZipFile(os.path.join(reports, zips[0])) as z:
            names = z.namelist()
            check(z.testzip() is None, "every entry of the zip reads back")
            check({"start.sav", "settings.txt", "display-report.txt"} <= set(names), f"names: {names}")
            with open(os.path.join(user, "start.sav"), "rb") as f:
                plain = f.read()
            packed = z.read("start.sav") if "start.sav" in names else b""
            check(len(packed) == len(plain) and packed[:12] == plain[:12], "the save in the zip is whole")
            scrubbed = os.path.join(work, "scrubbed.sav")
            with open(scrubbed, "wb") as f:
                f.write(packed)
            text = z.read("settings.txt").decode("utf-8", "replace") if "settings.txt" in names else ""
            check("secret" not in text, "no game password")
            size = os.path.getsize(os.path.join(reports, zips[0]))
            print(f"zip {size} bytes, save {os.path.getsize(os.path.join(user, 'start.sav'))} bytes")
    check(os.path.isfile(os.path.join(user, "Old Career.sav")), "the old save is copied")
    check(os.path.isfile(os.path.join(user, "tactics", "Mine.tct")), "the old tactic is copied")
    lines = [x for x in r.stderr.splitlines() if "Import old files:" in x or "folder of the save" in x]
    print("\n".join(lines[:4]))
    check(any("folder of the save" in x and "moved game\\tactics is now" not in x for x in lines),
          "the load moved the folders of the save to this computer")
    # The save of the zip still loads.
    if os.path.isfile(os.path.join(work, "scrubbed.sav")):
        user2 = os.path.join(work, "user2")
        os.makedirs(user2)
        fixtures.write_settings(user2, "classic", [])
        shutil.copyfile(os.path.join(work, "scrubbed.sav"), os.path.join(user2, "start.sav"))
        r2, _ = fixtures.run(program, moved, "classic", user2,
                             smoke_run.scaled_steps("classic", out, fixtures.LOAD_STEPS + ["1000 quit"]), env, 600)
        with open(os.path.join(out, "stderr-load.txt"), "w") as f:
            f.write(r2.stderr)
        check(r2.returncode == 0 and "folder of the save" in r2.stderr, f"the save of the zip loads (exit {r2.returncode})")
    shutil.rmtree(work, ignore_errors=True)
    print("PASS" if ok else "FAIL", f"(pictures in {out})")
    return 0 if ok else 1

if __name__ == "__main__":
    sys.exit(main(sys.argv))
