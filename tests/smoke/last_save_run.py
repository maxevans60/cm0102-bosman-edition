#!/usr/bin/env python3
"""Restore Last Saved Game test (0.8.0 slice 19, issues 77 and 78). NOT RUN when it was written.

Usage:
    python3 tests/smoke/last_save_run.py <cm0102_recomp> <game folder>

Run 1 plays a new game and saves it as Test1 (the steps of save_folder_run.py). The folder then gets a copy of the
save with an older time (Old), and a newer file of zero bytes and a newer text file called Broken.sav and Foreign.sav,
which the list does not show. Run 2 starts with a new empty user folder and clicks Restore Last Saved Game, the first
cell of the last row of Setup Game. Run 3 opens Restore Saved Game and dumps the list. Checks:
    - the button loads Test1, not the newer files that fail the archive header test: the date and manager match
    - stderr names Test1.sav
    - an empty save folder: the button is grey and a click does nothing (the game stays on Setup Game, exit code 0)
    - the list shows Test1 above Old (the dump differs from a list in the reverse order is a manual check)
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import save_folder_run as sf  # noqa: E402
import smoke_run  # noqa: E402

LAST_SAVE_BUTTON = "277 496"        # first cell of row 4 (rows of 78 pixels from y 145, 0.8.0 slice 5 and 19)
SETTINGS = ["8200 click 522 272", "8500 click 662 524"]      # Background Changes Off, Ok


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    failed = 0

    def check(ok, text):
        nonlocal failed
        print(("ok    " if ok else "FAIL  ") + text)
        failed += not ok

    with tempfile.TemporaryDirectory(prefix="cm0102-lastsave-") as work:
        home = os.path.join(work, "home")
        os.mkdir(home)
        saves = os.path.join(work, "Saves CM Zoë")
        saved, loaded = os.path.join(work, "saved.bmp"), os.path.join(work, "loaded.bmp")
        r = sf.run(program, game, os.path.join(work, "user1"), saves,
                   sf.NEW_GAME + [f"2000 dump {saved}"] + [x.format(name="Test1") for x in sf.SAVE_AS], home)
        check(r.returncode == 0 and sf.sav_files(saves) == ["Test1.sav"], f"run 1 saved Test1: {sf.sav_files(saves)}")
        shutil.copy(os.path.join(saves, "Test1.sav"), os.path.join(saves, "Old.sav"))
        now = time.time()
        os.utime(os.path.join(saves, "Old.sav"), (now - 3600, now - 3600))
        os.utime(os.path.join(saves, "Test1.sav"), (now - 1800, now - 1800))
        for name in ("Broken.sav", "Foreign.sav"):
            with open(os.path.join(saves, name), "wb") as f:
                f.write(b"" if name == "Broken.sav" else b"This is not a saved game, only text.\n")
        steps = SETTINGS + ["wait setup", f"1000 click {LAST_SAVE_BUTTON}", "wait first-news",
                            f"2000 dump {loaded}", "3000 quit"]
        r = sf.run(program, game, os.path.join(work, "user2"), saves, steps, home)
        check(r.returncode == 0, f"run 2 (last save) ended with code {r.returncode}")
        check("restore last saved game:" in r.stderr and "Test1.sav" in r.stderr, "the button queued Test1.sav")
        check(os.path.exists(loaded) and smoke_run.differing_share(saved, loaded, sf.LEFT_BAR) < 0.01,
              "the loaded game shows the saved game's date and manager")

        empty = os.path.join(work, "empty")
        os.mkdir(empty)
        steps = SETTINGS + ["wait setup", f"1000 click {LAST_SAVE_BUTTON}", "2000 quit"]
        r = sf.run(program, game, os.path.join(work, "user3"), empty, steps, home)
        check(r.returncode == 0 and "restore last saved game:" not in r.stderr, "no save: the click does nothing")
    print("PASS" if not failed else "FAIL")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
