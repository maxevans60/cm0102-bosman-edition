#!/usr/bin/env python3
"""The update notice in the game (game updates spec U2, Testing seam 1, Q653, Q655, Q659 to Q661, Q668).

  update_game_run.py <cm0102_recomp> <game folder> <out folder> --sign-test <build/update_sig_test>
      [--site <folder made by update_site.py> --key <its public key>] [--slow k] [--modes widescreen,classic]
      [--only name,name]

Serves the test site of update_site.py on 127.0.0.1 (a test key, never the real key) and starts the game with
RECOMP_UPDATE_URL and RECOMP_UPDATE_KEY (Q668). Each run starts a new user folder and goes to the start screen:

  good-<mode>   a newer version: the notice opens on the start screen (picture band.bmp), Later closes it, the
                start screen takes clicks again. The kept copy and editor_seen are written.
  skip          Skip this version: settings.txt gets skip_version = 0.9.9; a second start with the same user folder
                uses the kept copy (no fetch) and shows no notice.
  download      Download logs the release page of 0.9.9 (a scripted run opens no browser) and closes the notice.
  editor        update.json names the version of the game and a new Bosman Editor: the notice has the editor line
                only (picture editor.bmp).
  badsig, changed, nosig, badform, timeout, nonet
                a bad signature, a file changed after the signature, no signature, a signed file in the wrong form,
                a server that never answers and a port where nothing listens: no notice, the start screen as normal.
  off           check_updates = off: no check at all.

Checks: the log line of each check result, "notice opened" only where wanted, the start screen reached within the
normal way while a check runs or times out, and the files above. Pictures (with .png copies
on a Mac) in <out>/<run>/.
Exit 0 when every check passes.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
import update_site  # noqa: E402
import fixtures  # noqa: E402
import smoke_run  # noqa: E402

TO_SETUP = fixtures.LOAD_STEPS[:fixtures.LOAD_STEPS.index("wait setup") + 1]
# The buttons of the band (update_notice.c): y 428 to 458; Download, Later, Skip this version in columns of
# 26, 20 and 34 parts of x 136 to 663; with the editor line, its button at the right of y BOX_Y2 - 42 - 36.
DOWNLOAD, LATER, SKIP = "click 222 443", "click 373 443", "click 551 443"
CLOSE = "click 400 443"
EDITOR_ONLY = "click 579 398"                 # the Bosman Editor button of a band with no game line
NOTICE = [
    "wait update 20000",
    "1500 dump {d}/band.bmp",
]
# Step times count from the last wait.
AFTER = ["wait setup", "1500 dump {d}/setup-after.bmp", "2000 click 277 425",   # Options: the start screen works
         "wait options", "1500 dump {d}/options.bmp", "2000 click 680 155",       # the Network tab
         "3500 dump {d}/network.bmp", "4000 click 444 524", "wait setup", "1000 quit"]
NO_NOTICE = ["9000 dump {d}/setup.bmp", "10000 quit"]          # 9 s: longer than the 5-second limit


def runs(slow):
    """name: (case of the site or None, settings lines, steps, mode)."""
    r = {}
    for mode in ("widescreen", "classic"):
        r["good-" + mode] = ("good", [], NOTICE + ["2500 " + LATER] + AFTER, mode)
    r["skip"] = ("good", [], NOTICE + ["2500 " + SKIP, "wait setup", "1000 quit"], "widescreen")
    r["download"] = ("good", [], NOTICE + ["2500 " + DOWNLOAD, "wait setup", "1000 quit"], "widescreen")
    r["editor"] = ("same", [], ["wait update 20000", "1500 dump {d}/editor.bmp", "2500 " + EDITOR_ONLY, "4000 " + CLOSE, "wait setup",
                                "1000 quit"], "widescreen")
    for case in ("badsig", "changed", "nosig", "badform"):
        r[case] = (case, [], NO_NOTICE, "widescreen")
    r["timeout"] = ("slow", [], NO_NOTICE, "widescreen")
    r["nonet"] = ("nonet", [], NO_NOTICE, "widescreen")
    r["off"] = ("good", [("check_updates", "off")], NO_NOTICE, "widescreen")
    return r


def png(folder):
    for f in sorted(os.listdir(folder)):
        if f.endswith(".bmp") and shutil.which("sips"):
            subprocess.run(["sips", "-s", "format", "png", os.path.join(folder, f), "--out",
                            os.path.join(folder, f[:-4] + ".png")], capture_output=True)


def scaled(mode, out, steps, slow):
    # The notice comes on top of the start screen as soon as it takes input, so a run that waits for the notice
    # does not wait for the start screen first.
    first = TO_SETUP[:-1] if steps and steps[0].startswith("wait update") else TO_SETUP
    if steps and steps[0] == "second start":       # game.cfg is there: no settings screen
        first, steps = ["1000 click 400 300", "wait setup"], steps[1:]
    s = smoke_run.scaled_steps(mode, out, first + steps)
    if slow != 1:
        s = [re.sub(r"^(\d+) ", lambda m: "%d " % (int(m.group(1)) * slow), x) for x in s]
        s = [re.sub(r"^wait (\S+) (\d+)$", lambda m: "wait %s %d" % (m.group(1), int(m.group(2)) * slow), x)
             for x in s]
    return s


def play(program, game, out, user, mode, steps, env, slow):
    os.makedirs(out, exist_ok=True)
    r, took = fixtures.run(program, game, mode, user, scaled(mode, out, steps, slow), env, 600 * slow)
    open(os.path.join(out, "stderr.txt"), "a").write(r.stderr)
    png(out)
    return r.returncode, r.stderr


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("program")
    ap.add_argument("game")
    ap.add_argument("out")
    ap.add_argument("--sign-test")
    ap.add_argument("--site")
    ap.add_argument("--key")
    ap.add_argument("--slow", type=int, default=1)
    ap.add_argument("--only", default="")
    ap.add_argument("--jobs", type=int, default=4)
    a = ap.parse_args()
    program, game, out = (os.path.abspath(p) for p in (a.program, a.game, a.out))
    work = tempfile.mkdtemp(prefix="cm0102-update-game-")
    site = a.site or os.path.join(work, "site")
    pk = a.key or update_site.make_site(a.sign_test, site)
    srv, port = update_site.serve(site)
    dead = update_site.free_port()
    failures = []

    def check(ok, text):
        print("%s: %s" % ("ok" if ok else "FAIL", text), flush=True)
        if not ok:
            failures.append(text)

    all_runs = runs(a.slow)
    names = [n for n in all_runs if not a.only or n in a.only.split(",")]

    def one(name):
        case, settings, steps, mode = all_runs[name]
        user = os.path.join(work, name, "user")
        os.makedirs(user)
        fixtures.write_settings(user, mode, settings)
        url = "http://127.0.0.1:%d/%s/" % (dead if case == "nonet" else port, "good" if case == "nonet" else case)
        env = {"RECOMP_UPDATE_URL": url, "RECOMP_UPDATE_KEY": pk, "RECOMP_SCREEN_LOG": "1"}
        code, log = play(program, game, os.path.join(out, name), user, mode, steps, env, a.slow)
        second = None
        if name == "skip":
            second = play(program, game, os.path.join(out, name + "-second"), user, mode, ["second start"] + NO_NOTICE,
                          env, a.slow)
        return name, code, log, user, second

    with ThreadPoolExecutor(max_workers=a.jobs) as ex:
        results = list(ex.map(one, names))

    want_state = {"good": "ok", "same": "ok", "badsig": "bad signature", "changed": "bad signature",
                  "nosig": "bad signature", "badform": "bad form", "slow": "timeout", "nonet": "no network"}
    for name, code, log, user, second in results:
        case = all_runs[name][0]
        check(code == 0, "%s: the run ends with code 0 (got %s)" % (name, code))
        opened = "recomp: update: notice opened" in log
        if name == "off":
            check("recomp: update: check_updates is off" in log and "recomp: update: check " not in log,
                  "off: no check")
            check(not opened, "off: no notice")
            continue
        m = re.search(r"recomp: update: check (ok|no network|timeout|bad signature|bad form) in (\d+) ms", log)
        check(m and m.group(1) == want_state[case], "%s: check result %s (got %s)" % (
            name, want_state[case], m.group(1) if m else "none"))
        if m:
            check(int(m.group(2)) <= 5000 + 1500 * a.slow, "%s: the check ends within its limit (%s ms)" % (
                name, m.group(2)))
        want_open = name.startswith("good") or name in ("skip", "download", "editor")
        check(opened == want_open, "%s: notice %s" % (name, "opened" if want_open else "not opened"))
        if want_open and name != "editor":
            kept = os.path.join(user, "update", "update.json")
            check(os.path.exists(kept) and os.path.exists(kept + ".sig"), "%s: the kept copy" % name)
            check(re.search(r"(?m)^editor_seen = 1\.1\.0$", open(os.path.join(user, "settings.txt")).read()),
                  "%s: editor_seen = 1.1.0" % name)
        if name.startswith("good"):
            check("recomp: update: Later" in log, "%s: Later closes the notice" % name)
            check(os.path.exists(os.path.join(out, name, "options.bmp")), "%s: the start screen works after" % name)
        if name == "download":
            check("recomp: update: open https://github.com/maxevans60/cm0102-bosman-edition/releases/tag/v0.9.9 "
                  "(not opened)" in log, "download: the release page of 0.9.9")
        if name == "editor":
            check("recomp: update: open https://github.com/maxevans60/bosman-editor/releases/tag/v1.1.0 (not opened)"
                  in log, "editor: the Bosman Editor button names its release page")
            check("game %s" % update_site.game_version() in log and "no notice; editor 1.1.0: notice" in log,
                  "editor: the editor line only")
        if name == "skip":
            s = open(os.path.join(user, "settings.txt")).read()
            check(re.search(r"(?m)^skip_version = 0\.9\.9$", s), "skip: skip_version = 0.9.9")
            code2, log2 = second
            check(code2 == 0 and "the kept copy of today" in log2 and "recomp: update: notice opened" not in log2
                  and "skipped 0.9.9): no notice" in log2, "skip: the second start uses the kept copy, no notice")
    srv.shutdown()
    shutil.rmtree(work, ignore_errors=True)
    print("update_game_run: %s" % ("FAIL: %d checks" % len(failures) if failures else "all passed"))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
