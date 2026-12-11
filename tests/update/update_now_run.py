#!/usr/bin/env python3
r"""Update now on Windows, end to end under wine (game updates spec U4, Testing seam 3, Q663, Q668): the parts of
update_now_wine.sh that are Python. The shell starts every wine program itself: in the emulated linux/amd64
container a 32-bit wine program (the NSIS installer) fails with "failed to map the shared user data" in any process
below a Python process.

  update_now_run.py serve <site folder> <port file>     serves the site on 127.0.0.1, downloads at about 40 MB/s
  update_now_run.py script <case> <out folder> [slow]   the RECOMP_SCRIPT of a case
  update_now_run.py user-hashes <user folder>           the SHA-256 of settings.txt and keep-me.sav
  update_now_run.py check <case> <out folder> <user folder> <install folder> <files> <build-win>
                                                         the checks of a case after its run: ok and FAIL lines,
                                                         exit 1 when one fails

The cases (update_now_wine.sh runs them in this order in one wine prefix):
  install   the old installer with /S: this build in Program Files, its version in the registry
  portable  this build's program from its build folder: the notice shows Download only
  changed   the download differs by one byte: refused (SHA-256), the message, the old version stays, no file left
  long      the download is longer than update.json says: refused at once, the message, the old version stays
  deny      RECOMP_UPDATE_TEST_DENY=1, the "No" of the permission prompt: the message, no mark, the old version stays
  notdone   a mark of 0.9.9 from the last start: the message at start, the mark goes
  update    Update now: download, check, the installer with /S /UPDATE, the game quits; the installer installs
            0.9.9 into the same folder and starts the game; the saves and settings stay. This case uses the default
            user folder (%APPDATA%\cm0102), where the installer looks for the mark before it starts the game.
"""
import hashlib
import os
import re
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
import update_site  # noqa: E402
import update_game_run  # noqa: E402

NEW = "0.9.9"
PROGRAM = "CM 01-02 Bosman Edition.exe"
UNINSTALL = r"HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102BosmanEdition"
# The band with four buttons (update_notice.c): Update now, Download, Later, Skip this version in columns of 24, 24,
# 18 and 34 parts of x 136 to 663, y 428 to 458.
UPDATE_NOW, LATER4 = "click 199 443", "click 436 443"
RATE = 40 << 20
USER_FILES = ("settings.txt", "keep-me.sav")


class Slow(update_site.Handler):
    def copyfile(self, source, outputfile):
        while True:
            b = source.read(1 << 20)
            if not b:
                return
            outputfile.write(b)
            time.sleep(len(b) / RATE)


def serve(root, port_file):
    srv = update_site.Server(("127.0.0.1", 0), lambda *a, **k: Slow(*a, directory=root, **k))
    open(port_file + ".tmp", "w").write(str(srv.server_address[1]))
    os.rename(port_file + ".tmp", port_file)
    srv.serve_forever()


def steps(case):
    # A move before Later, as a real mouse sends: after the long Update now step, a scripted click with no move
    # lands on the widget under the old pointer place. The click of Update now holds the game thread for the
    # download and its check (win_work_pump, no script step runs), so the wait for the notice puts the move and
    # the click after it: with fixed times from the click, a download over about 6 s (a loaded machine, wine in
    # an emulated container) sent the move and the click in one poll, and the click hit Update now again. Step
    # times count from the last wait.
    to_later = update_game_run.NOTICE + ["2500 " + UPDATE_NOW, "wait update", "1000 " + LATER4.replace("click", "move"),
                                         "2000 " + LATER4, "wait setup", "1000 quit"]
    return {
        "portable": update_game_run.NOTICE + ["2500 " + update_game_run.LATER, "wait setup", "1000 quit"],
        "changed": to_later,
        "long": to_later,
        "deny": to_later,
        "notdone": ["wait setup", "1000 quit"],
        "update": update_game_run.NOTICE + ["2500 " + UPDATE_NOW, "60000 quit"],
    }[case]


def sha256(path):
    if not os.path.exists(path):
        return None
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def user_hashes(user):
    return "".join("%s %s\n" % (f, sha256(os.path.join(user, f))) for f in USER_FILES)


def wine_reg(key, value):
    """A string value of HKLM from the prefix's system.reg (wine 6's "reg query" has no /reg:64)."""
    text = read(os.path.join(os.environ["WINEPREFIX"], "system.reg"))
    head = "[" + key.split("\\", 1)[1].replace("\\", "\\\\") + "]"
    at = text.lower().find(head.lower())
    if at < 0:
        return None
    section = text[at:].split("\n\n", 1)[0]
    m = re.search(r'(?m)^"%s"="([^"]*)"' % re.escape(value), section)
    return m.group(1) if m else None


def read(path):
    return open(path, errors="replace").read() if os.path.exists(path) else ""


def check(case, out, user, install, files, win):
    failures = []

    def ok(cond, text):
        print("%s: %s: %s" % ("ok" if cond else "FAIL", case, text), flush=True)
        if not cond:
            failures.append(text)

    log = read(os.path.join(out, "stderr.txt"))
    code = read(os.path.join(out, "code.txt")).strip()
    exe = os.path.join(install, PROGRAM)
    old_sha = sha256(os.path.join(win, "cm0102_recomp.exe"))
    temp = os.path.join(os.environ["WINEPREFIX"], "drive_c", "users")
    left = [os.path.join(d, f) for d, _, fs in os.walk(temp) for f in fs if f.endswith("-Setup.exe")]
    if case == "install":
        ok(sha256(exe) == old_sha, "the old installer installs this build (exit %s)" % code)
        v = wine_reg(UNINSTALL, "DisplayVersion")
        ok(v == update_site.game_version(), "the registry says %s (got %s)" % (update_site.game_version(), v))
    elif case == "portable":
        ok(code == "0" and "notice opened" in log and "Download only" in log and "Update now" not in log,
           "a program outside the install shows Download only")
    elif case in ("changed", "long", "deny"):
        ok(code == "0" and ": Update now" in log, "the notice shows Update now (installed program)")
        if case == "changed":
            ok(re.search(r"SHA-256 [0-9a-f]{64}, update.json says [0-9a-f]{64}: refused", log) is not None,
               "the changed download is refused")
            ok("say: The download of Bosman Edition 0.9.9 is not the file" in log, "the game says so")
        elif case == "long":
            ok("download failed" in log and "SHA-256" not in log, "the longer download stops before its check")
            ok("say: The download of Bosman Edition 0.9.9 is not the file" in log, "the game says so")
        else:
            ok("SHA-256 and size" in log and "the permission prompt answers No" in log,
               "the download passes, the permission prompt says No")
            ok("say: Windows did not get permission to install Bosman Edition 0.9.9" in log, "the game says so")
            ok(not os.path.exists(os.path.join(user, "update", "pending.txt")), "no mark is left")
        ok("the installer of" not in log and sha256(exe) == old_sha, "the old version stays")
        ok(not left, "the download is deleted (%s)" % left)
        ok("recomp: update: Later" in log, "the notice stays open, Later closes it")
    elif case == "notdone":
        ok(code == "0" and "the mark of the update to 0.9.9: not done" in log and
           "say: The update to Bosman Edition 0.9.9 did not finish. You still have version" in log,
           "the next start says the update did not finish")
        ok(not os.path.exists(os.path.join(user, "update", "pending.txt")), "the mark goes")
    elif case == "update":
        ok(code == "0" and "SHA-256 and size" in log and "the installer of 0.9.9 runs: the game quits" in log,
           "download, check, the installer runs, the game quits (exit %s)" % code)
        started = read(os.path.join(out, "started.txt")).strip()
        ok(bool(started), "the installer starts the game again (%s)" % (started or "no process"))
        v = wine_reg(UNINSTALL, "DisplayVersion")
        ok(v == NEW, "the registry says %s (got %s)" % (NEW, v))
        ok(sha256(exe) == sha256(os.path.join(files, "new", "cm0102_recomp.exe")),
           "the program in the same folder is the new one")
        ok(os.path.exists(os.path.join(user, "update", "update.json")),
           "the game used this user folder (its kept copy of update.json is there)")
        # The save stays byte for byte. The game writes settings.txt at each start (new options get their line), so
        # every line from before the update must still be there.
        save = "keep-me.sav %s\n" % sha256(os.path.join(user, "keep-me.sav"))
        ok(save in read(os.path.join(out, "user-before.txt")), "the save stays as it was (Q667)")
        before = set(read(os.path.join(out, "settings-before.txt")).splitlines())
        after = set(read(os.path.join(user, "settings.txt")).splitlines())
        ok(before and before <= after, "settings.txt keeps every line it had (Q667; lost: %s)" % sorted(before - after))
        ok(not os.path.exists(os.path.join(user, "update", "pending.txt")),
           "the new game took the mark at its first start")
    return 1 if failures else 0


def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else ""
    if cmd == "serve":
        serve(sys.argv[2], sys.argv[3])
    elif cmd == "script":
        slow = int(sys.argv[4]) if len(sys.argv) > 4 else 4
        print("; ".join(update_game_run.scaled("widescreen", sys.argv[3], steps(sys.argv[2]), slow)))
    elif cmd == "user-hashes":
        sys.stdout.write(user_hashes(sys.argv[2]))
    elif cmd == "check" and len(sys.argv) == 8:
        return check(*sys.argv[2:8])
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
