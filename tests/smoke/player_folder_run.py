#!/usr/bin/env python3
"""The player's folder (issue 286).

Usage:
    python3 tests/smoke/player_folder_run.py <cm0102_recomp> <game folder> <out folder> [--dir <fixtures folder>]

RECOMP_DOCUMENTS_DIR stands for the Documents folder, so no run touches the player's own.
    new       an empty user folder: the game makes the folder in Documents and loads a save from it
    existing  a user folder with a save: nothing changes and Documents stays empty
    refused   a Documents folder that cannot be written: a message, and the files stay in the user folder
    change    Change with Copy: saves, tactic and training files are copied, and the old ones stay
    keep      Change with Do not copy: the new folder names where the tactic files stay, and they load
    cancel    Change with Cancel: nothing changes
"""
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402

NAME = "CM 01-02 Bosman Edition"
SETUP = fixtures.LOAD_STEPS[:fixtures.LOAD_STEPS.index("wait setup") + 1]
BOX_CHANGE = ["1500 click 277 425", "3000 click 584 155", "4500 click 380 192", "6000 dump {d}/box.bmp", "7000 quit"]


def put(path, text="x"):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write(text)


def save_folder_of(user):
    with open(os.path.join(user, "settings.txt"), encoding="utf-8") as f:
        lines = [line.split("=", 1)[1].strip() for line in f if line.startswith("save_folder")]
    return lines[0] if lines else ""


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
    start = os.path.join(folder, "start.sav")
    work = tempfile.mkdtemp(prefix="cm0102-player-folder-")
    ok = True

    def check(passed, text):
        nonlocal ok
        print(("PASS " if passed else "FAIL ") + text)
        ok = ok and passed

    def run(name, user, steps, env):
        shots = os.path.join(out, name)
        os.makedirs(shots, exist_ok=True)
        r, _ = fixtures.run(program, game, "classic", user, smoke_run.scaled_steps("classic", shots, steps), env, 600)
        with open(os.path.join(shots, "stderr.txt"), "w") as f:
            f.write(r.stderr)
        check(r.returncode == 0, f"{name}: exit code {r.returncode}")
        return r

    def setup(name):
        user, docs = os.path.join(work, name, "user"), os.path.join(work, name, "Documents")
        os.makedirs(user)
        fixtures.write_settings(user, "classic", [])
        return user, docs

    user, docs = setup("new")
    os.makedirs(docs)
    want = os.path.join(docs, NAME)
    env = {"RECOMP_DOCUMENTS_DIR": docs}
    run("new", user, SETUP + ["1000 quit"], env)
    check(save_folder_of(user) == want, f"new: save_folder is {save_folder_of(user)!r}")
    check(all(os.path.isdir(os.path.join(want, n)) for n in ("tactics", "training")), "new: the folder is made")
    shutil.copyfile(start, os.path.join(want, "start.sav"))
    os.unlink(os.path.join(user, "game.cfg"))   # LOAD_STEPS answer the settings screen of a first start
    run("new-load", user, fixtures.LOAD_STEPS + ["1000 quit"], env)

    user, docs = setup("existing")
    os.makedirs(docs)
    shutil.copyfile(start, os.path.join(user, "start.sav"))
    run("existing", user, fixtures.LOAD_STEPS + ["1000 quit"], {"RECOMP_DOCUMENTS_DIR": docs})
    check(save_folder_of(user) == "" and not os.listdir(docs), "existing: nothing changes")

    user, docs = setup("refused")
    put(docs)                                   # a file where the Documents folder should be
    r = run("refused", user, SETUP + ["1000 quit"], {"RECOMP_DOCUMENTS_DIR": docs})
    check(save_folder_of(user) == "" and "cannot use your Documents folder" in r.stderr, "refused: message")

    user, docs = setup("change")
    picked = os.path.join(work, "change", "Picked")
    os.makedirs(picked)
    shutil.copyfile(start, os.path.join(user, "start.sav"))
    put(os.path.join(user, "tactics", "Mine.tct"))
    put(os.path.join(user, "training", "Hard.tsh"))
    env = {"RECOMP_DOCUMENTS_DIR": docs, "RECOMP_PICK_FOLDER": picked, "RECOMP_COPY_FILES": "1"}
    run("change", user, SETUP + BOX_CHANGE, env)
    check(save_folder_of(user) == picked, f"change: save_folder is {save_folder_of(user)!r}")
    for part in ("start.sav", "tactics/Mine.tct", "training/Hard.tsh"):
        check(os.path.isfile(os.path.join(picked, part)) and os.path.isfile(os.path.join(user, part)),
              f"change: {part} is copied and the old one stays")
    os.unlink(os.path.join(user, "game.cfg"))
    os.unlink(os.path.join(user, "start.sav"))  # the load must find the copy
    run("change-load", user, fixtures.LOAD_STEPS + ["1000 quit"], {})

    for name, answer in (("keep", "0"), ("cancel", "c")):
        user, docs = setup(name)
        picked = os.path.join(work, name, "Picked")
        os.makedirs(picked)
        shutil.copyfile(start, os.path.join(user, "start.sav"))
        put(os.path.join(user, "tactics", "Mine.tct"))
        env = {"RECOMP_DOCUMENTS_DIR": docs, "RECOMP_PICK_FOLDER": picked, "RECOMP_COPY_FILES": answer}
        run(name, user, SETUP + BOX_CHANGE, env)
        link = os.path.join(picked, "Bosman Edition files are in.txt")
        check(not os.path.exists(os.path.join(picked, "tactics")), f"{name}: nothing is copied")
        if name == "cancel":
            check(save_folder_of(user) == "" and not os.path.exists(link), "cancel: the folder did not change")
            continue
        check(save_folder_of(user) == picked, f"keep: save_folder is {save_folder_of(user)!r}")
        check(os.path.isfile(link) and open(link).read().split("\n")[0] == user, "keep: the tactic files stay in use")
        shutil.copyfile(start, os.path.join(picked, "start.sav"))
        os.unlink(os.path.join(user, "game.cfg"))
        run("keep-load", user, fixtures.LOAD_STEPS + ["1000 quit"], {})

    shutil.rmtree(work, ignore_errors=True)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
