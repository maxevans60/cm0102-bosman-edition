#!/usr/bin/env python3
"""Update now on the Mac, end to end (game updates spec U3, Testing seam 3, Q654, Q662, Q667, Q668).

  update_mac_run.py build --work <dir> --game <clean files> --sign-test <build/update_sig_test> [--sdl2-arm64 <p>] [--sdl2-x86_64 <p>]
  update_mac_run.py run --work <dir> --out <folder> [--only tampered,good]
  update_mac_run.py quick --work <dir> --out <folder>

build makes two test builds of the Mac app with tools/mac/make_app.sh (one build folder, so the game is compiled
once): the old app, version 0.8.4, and the .dmg of the new one, version 0.9.9. Both trust a test key that
update_sig_test makes in <work> (never the real key, never in a repo), name the local test site
http://127.0.0.1:18574/good/ and the user folder <work>/user (tools/mac/add_sparkle.sh, MAC_UPDATE_TEST_*). With
MAC_SIGN_ID and MAC_NOTARY_PROFILE in the environment they are signed with that identity and notarised, as a release.
The game inside both is the one of this checkout; only the version of Info.plist differs.

run serves <work>/site on 127.0.0.1:18574: update.json (0.9.9, signed with the test key), appcast.xml (signed, its
enclosure the local .dmg) and the .dmg. It starts the old app's program from a copy in <work>/install with a real
window (-windowed), the test site and RECOMP_UPDATE_TEST_CLICK (update_now_mac.m clicks Sparkle's buttons):

  tampered  bad/: appcast.xml names a .dmg with one byte changed after its signature. Sparkle refuses it with an
            alert; the old app stays 0.8.4 and the game goes on (its script quits it).
  good      good/: the notice offers Update now; Sparkle's window shows 0.9.9, downloads it, checks it, installs it
            and starts the app again. The app in <work>/install is 0.9.9, the new game runs from it, Gatekeeper
            accepts it (spctl -a -vv), and the files of the user folder from before the update are unchanged (Q667).
  fullscreen  the same with the game in full screen (window.txt of a full-screen quit): Update now leaves full
            screen first, so that Sparkle's window is not behind the game.

The old app starts through Launch Services (open), as from Finder: a game started from a shell may not replace its
own notarised bundle (macOS App Management), and Sparkle would ask for an administrator password.

quick needs only the .dmg of build and no notarisation: it builds a small app from update_now_harness.m and
src/recomp_rt/win/update_now_mac.m (ad hoc signature, the test keys of build) and runs Sparkle against the same site
in about a minute: good (installed and started again), tampered (refused, 0.8.4 stays) and game-open (a game was made:
the game asks the player to save and quit, Sparkle installs only when the process ends, with no restart).

Pictures (about 800 px wide) and the logs go to <out>. Exit 0 when every check passes.
"""
import argparse
import hashlib
import http.server
import os
import plistlib
import re
import shutil
import socketserver
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, os.path.join(REPO, "tools", "release"))
import update_files  # noqa: E402
import update_site  # noqa: E402
import update_game_run  # noqa: E402
import fixtures  # noqa: E402

PORT = 18574
OLD, NEW = "0.8.4", "0.9.9"
APP_NAME = "CM 01-02 Bosman Edition.app"
DMG = "CM-01-02-Bosman-Edition-%s-mac.dmg" % NEW
# The band with four buttons (update_notice.c): Update now, Download, Later, Skip this version in parts 24, 24, 18 and
# 34 of x 136 to 663 at y 443 (800x600, update_game_run.py has the three-button band).
UPDATE_NOW = "click 199 443"
failures = []


def check(ok, text):
    print("%s: %s" % ("ok" if ok else "FAIL", text), flush=True)
    if not ok:
        failures.append(text)
    return ok


def site_url(case):
    return "http://127.0.0.1:%d/%s/" % (PORT, case)


# ---- build ----

def cmd_build(a):
    work = os.path.abspath(a.work)
    os.makedirs(work, exist_ok=True)
    key = os.path.join(work, "test.key")
    pk = update_site.keygen(os.path.abspath(a.sign_test), key)
    open(os.path.join(work, "test.pub"), "w").write(pk + "\n")
    os.makedirs(os.path.join(work, "user"), exist_ok=True)
    env = dict(os.environ, MAC_UPDATE_TEST_KEY=pk, MAC_UPDATE_TEST_URL=site_url("good"),
               MAC_UPDATE_TEST_USER=os.path.join(work, "user"))
    out = os.path.join(work, "mac")
    base = [os.path.join(REPO, "tools", "mac", "make_app.sh"), "--game", a.game, "--out", out]
    if a.sdl2_arm64:
        base += ["--sdl2-arm64", a.sdl2_arm64]
    if a.sdl2_x86_64:
        base += ["--sdl2-x86_64", a.sdl2_x86_64]
    install = os.path.join(work, "install")
    for version in (OLD, NEW):
        log = os.path.join(work, "make_app-%s.log" % version)
        with open(log, "w") as f:
            r = subprocess.run(base + ["--version", version], env=env, stdout=f, stderr=subprocess.STDOUT)
        if r.returncode:
            print("make_app.sh %s failed, see %s" % (version, log))
            return 1
        if version == OLD:
            os.makedirs(install, exist_ok=True)
            os.rename(os.path.join(out, APP_NAME), os.path.join(install, APP_NAME + ".orig"))
    print("update_mac_run build: old app in %s, new .dmg in %s" % (install, out))
    return 0


# ---- the site ----

class Log:
    lines = []
    lock = threading.Lock()


class Handler(http.server.SimpleHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):
        with Log.lock:
            Log.lines.append((time.time(), self.command, self.path, args[1] if len(args) > 1 else ""))


class Server(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def make_site(work, pk, key):
    site = os.path.join(work, "site")
    shutil.rmtree(site, ignore_errors=True)
    dmg = os.path.join(work, "mac", DMG)
    signer = update_files.Signer(argparse.Namespace(sign_update=None, ed_key_file=key))
    verifier = update_files.Verifier(argparse.Namespace(verify_tool=os.path.join(work, "update_sig_tool"),
                                                        public_key=pk))
    for case in ("good", "bad"):
        d = os.path.join(site, case)
        os.makedirs(d)
        doc = update_site.doc_for(NEW)
        p = os.path.join(d, "update.json")
        open(p, "wb").write(update_files.update_json_bytes(doc))
        open(p + ".sig", "w").write(signer.sign_file(p) + "\n")
        verifier.file(p, p + ".sig")
        local = os.path.join(d, DMG)
        shutil.copyfile(dmg, local)
        sig = signer.sign_file(local)
        game = dict(doc["game"])
        game["downloads"] = dict(game["downloads"], mac={"url": site_url(case) + DMG, "size": os.path.getsize(local)})
        if case == "bad":                       # one byte changed after the signature, the same size
            with open(local, "r+b") as f:
                f.seek(os.path.getsize(local) // 2)
                b = f.read(1)
                f.seek(-1, 1)
                f.write(bytes([b[0] ^ 0xff]))
        ap = os.path.join(d, "appcast.xml")
        open(ap, "wb").write(update_files.appcast_bytes(game, sig))
        signer.sign_feed(ap)
        verifier.feed(ap)
    return site


# ---- runs ----

def tree_hashes(folder, skip=()):
    out = {}
    for root, _, names in os.walk(folder):
        for n in names:
            p = os.path.join(root, n)
            rel = os.path.relpath(p, folder)
            if rel.split(os.sep)[0] in skip or not os.path.isfile(p) or os.path.islink(p):
                continue
            out[rel] = hashlib.sha256(open(p, "rb").read()).hexdigest()
    return out


def app_version(app):
    with open(os.path.join(app, "Contents", "Info.plist"), "rb") as f:
        return plistlib.load(f).get("CFBundleVersion")


def pids_of(program):
    r = subprocess.run(["pgrep", "-f", re.escape(program)], capture_output=True, text=True)
    return [int(x) for x in r.stdout.split()]


def png800(src, dst):
    subprocess.run(["sips", "-s", "format", "png", "--resampleWidth", "800", src, "--out", dst], capture_output=True)


def run_old(work, out, case, served, pk, user, windowed=True):
    app = os.path.join(work, "install", APP_NAME)
    program = os.path.join(app, "Contents", "MacOS", "cm0102_recomp")
    shots = os.path.join(out, case)
    os.makedirs(shots, exist_ok=True)
    # Step times count from the last wait. The good case never reaches the end: Sparkle quits the game first.
    steps = ["wait update 20000", "1500 dump {d}/band.bmp", "2500 " + UPDATE_NOW, "180000 dump {d}/end.bmp",
             "181000 quit"]
    script = update_game_run.scaled("widescreen", shots, steps, 1)
    test_env = dict(RECOMP_USER_DIR=user, RECOMP_UPDATE_URL=site_url(served), RECOMP_UPDATE_KEY=pk, RECOMP_NO_BOX="1",
                    RECOMP_SCRIPT="; ".join(script), RECOMP_UPDATE_TEST_CLICK="1", RECOMP_UPDATE_TEST_SHOTS=shots,
                    RECOMP_SCREEN_LOG="1")
    # Through Launch Services, as Finder starts it: the game is then its own responsible process, so macOS lets it
    # replace its own bundle (App Management). A game started from a shell counts as the shell's host app, which may
    # not write into a notarised app, and Sparkle then asks for an administrator password.
    cmd = ["open", "-n", "-W", "--stdout", os.path.join(shots, "stdout.txt"), "--stderr",
           os.path.join(shots, "stderr.txt")]
    for k, v in test_env.items():
        cmd += ["--env", "%s=%s" % (k, v)]
    cmd += [app, "--args"] + (["-windowed"] if windowed else [])
    start = time.time()
    p = subprocess.Popen(cmd)
    try:
        code = p.wait(timeout=420)
    except subprocess.TimeoutExpired:
        for pid in pids_of(program):
            os.kill(pid, 9)
        p.kill()
        code = "timeout"
    log = open(os.path.join(shots, "stderr.txt"), errors="replace").read()
    for n in os.listdir(shots):
        if n.endswith(".bmp"):
            png800(os.path.join(shots, n), os.path.join(shots, n[:-4] + "-800.png"))
        elif n.startswith("sparkle-") and n.endswith(".png") and "-800" not in n:
            png800(os.path.join(shots, n), os.path.join(shots, n[:-4] + "-800.png"))
    print("%s: the old game ended with code %s after %.0f s" % (case, code, time.time() - start), flush=True)
    return code, log, start, program


def common_checks(case, served, log):
    check("recomp: update: check ok" in log, "%s: the check of the test site passes" % case)
    check("recomp: update: notice opened" in log, "%s: the notice opens on the start screen" % case)
    check("recomp: update: Sparkle 2.10.1 ready" in log, "%s: Sparkle 2.10.1 loads from the app" % case)
    check("recomp: update: Update now hands over to Sparkle" in log, "%s: Update now hands over to Sparkle" % case)
    check("recomp: update: sparkle feed %sappcast.xml (test)" % site_url(served) in log,
          "%s: Sparkle reads the test site's appcast.xml" % case)
    check("sparkle window SUUpdateAlert" in log and "shows Install Update" in log,
          "%s: Sparkle's own window offers the update" % case)


def cmd_run(a):
    work, out = os.path.abspath(a.work), os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    pk, srv = start_site(work)
    install = os.path.join(work, "install")
    app = os.path.join(install, APP_NAME)
    user = os.path.join(work, "user")          # the user folder of LSEnvironment (build)
    cases = [c for c in ("tampered", "good", "fullscreen") if not a.only or c in a.only.split(",")]
    try:
        for case in cases:
            shutil.rmtree(app, ignore_errors=True)
            subprocess.run(["ditto", app + ".orig", app], check=True)
            shutil.rmtree(user, ignore_errors=True)
            os.makedirs(user)
            fixtures.write_settings(user, "widescreen", [])
            open(os.path.join(user, "marker.sav"), "wb").write(os.urandom(4096))   # a save that must not change
            if case == "fullscreen":                # the last quit was in full screen (remember_window, user32.c)
                open(os.path.join(user, "window.txt"), "w").write("100 100 1280 800 1\n")
            check(app_version(app) == OLD, "%s: the old app is %s" % (case, OLD))
            served = "bad" if case == "tampered" else "good"
            code, log, start, program = run_old(work, out, case, served, pk, user, windowed=case != "fullscreen")
            common_checks(case, served, log)
            if case == "tampered":
                check(code == 0 and "recomp: script" in log and " quit " in log,
                      "tampered: the game goes on and its script quits it (code %s)" % code)
                check("recomp: update: sparkle stopped: The update is improperly signed" in log,
                      "tampered: Sparkle refuses the changed .dmg (its ed25519 signature)")
                check("shows Cancel Update | Update Error!" in log, "tampered: Sparkle says so in an alert")
                check(app_version(app) == OLD, "tampered: the app stays %s" % OLD)
                continue
            if case == "fullscreen":
                check(re.search(r"recomp: screen mode at start: .*: full", log) is not None,
                      "fullscreen: the game starts in full screen")
                check("recomp: full screen off for another window" in log,
                      "fullscreen: Update now leaves full screen before Sparkle's window opens")
            before = tree_hashes(user, skip=("update",))
            check(code == 0, case + ": the old game quits for the update (code %s)" % code)
            check("sparkle test click Install and Relaunch" in log, case + ": Install and Relaunch in Sparkle's window")
            check("recomp: update: sparkle starts the new version" in log, case + ": Sparkle starts the new version")
            new_pid = None
            for _ in range(240):                 # Sparkle installs, then starts the app through Launch Services
                if app_version(app) == NEW and pids_of(program):
                    new_pid = pids_of(program)[0]     # the old game has ended (open -W returned): a new start
                    break
                time.sleep(0.5)
            check(app_version(app) == NEW, case + ": the app in place is %s after the update" % NEW)
            check(new_pid is not None, case + ": the new version starts again (pid %s)" % new_pid)
            time.sleep(8)
            check(new_pid is not None and pids_of(program) == [new_pid], case + ": the new version still runs 8 s later")
            r = subprocess.run(["spctl", "-a", "-vv", "-t", "exec", app], capture_output=True, text=True)
            text = (r.stdout + r.stderr).strip()
            open(os.path.join(out, case, "spctl.txt"), "w").write(text + "\n")
            check(r.returncode == 0 and "accepted" in text, case + ": Gatekeeper accepts the updated app: %s" %
                  " ".join(text.split()))
            r = subprocess.run(["codesign", "--verify", "--strict", "--deep", app], capture_output=True, text=True)
            check(r.returncode == 0, case + ": the updated app's signature is valid")
            # Q667: the update leaves the user folder alone. The new game itself rewrites window.txt and
            # display-report.txt at each start and quit, as every start does.
            after = tree_hashes(user, skip=("update",))
            changed = sorted(k for k, v in before.items() if after.get(k) != v
                             and k not in ("window.txt", "display-report.txt"))
            check(not changed and before.get("marker.sav") == after.get("marker.sav"),
                  case + ": the user folder files from before the update are unchanged (%d files%s)" % (
                      len(before), ", changed: " + ", ".join(changed) if changed else ""))
            if new_pid:
                os.kill(new_pid, 15)
    finally:
        srv.shutdown()
        with open(os.path.join(out, "site-log.txt"), "w") as f:
            for t, c, path, status in Log.lines:
                f.write("%.1f %s %s %s\n" % (t, c, path, status))
    print("update_mac_run: %s" % ("FAIL: %d checks" % len(failures) if failures else "all passed"))
    return 1 if failures else 0


def start_site(work):
    pk = open(os.path.join(work, "test.pub")).read().strip()
    tool = os.path.join(REPO, "build", "update_sig_tool")
    shutil.copyfile(tool, os.path.join(work, "update_sig_tool"))
    os.chmod(os.path.join(work, "update_sig_tool"), 0o755)
    site = make_site(work, pk, os.path.join(work, "test.key"))
    handler = lambda *x, **k: Handler(*x, directory=site, **k)  # noqa: E731
    srv = Server(("127.0.0.1", PORT), handler)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return pk, srv


def make_harness(work, pk, app):
    shutil.rmtree(app, ignore_errors=True)
    os.makedirs(os.path.join(app, "Contents", "MacOS"))
    win = os.path.join(REPO, "src", "recomp_rt", "win")
    subprocess.run(["clang", "-fobjc-arc", "-framework", "AppKit", "-I", win, "-I", os.path.dirname(win),
                    os.path.join(HERE, "update_now_harness.m"), os.path.join(win, "update_now_mac.m"), "-o",
                    os.path.join(app, "Contents", "MacOS", "cm0102_recomp")], check=True)
    text = open(os.path.join(REPO, "tools", "mac", "Info.plist.in"), encoding="utf-8").read()
    open(os.path.join(app, "Contents", "Info.plist"), "w", encoding="utf-8").write(text.replace("@VERSION@", OLD))
    env = dict(os.environ, MAC_UPDATE_TEST_KEY=pk, MAC_UPDATE_TEST_URL=site_url("good"),
               MAC_UPDATE_TEST_USER=os.path.join(work, "user"))
    subprocess.run([os.path.join(REPO, "tools", "mac", "add_sparkle.sh"), app, "--sign", "-"], env=env, check=True,
                   capture_output=True)
    subprocess.run(["codesign", "--force", "--sign", "-", app], check=True, capture_output=True)


def cmd_quick(a):
    work, out = os.path.abspath(a.work), os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    pk, srv = start_site(work)
    app = os.path.join(work, "quick", "Harness.app")
    program = os.path.join(app, "Contents", "MacOS", "cm0102_recomp")
    try:
        for case, served, extra in (("good", "good", {}), ("tampered", "bad", {}),
                                    ("game-open", "good", {"H_GAME_SEEN": "1"})):
            make_harness(work, pk, app)
            folder = os.path.join(out, "quick-" + case)
            os.makedirs(folder, exist_ok=True)
            env = {k: v for k, v in os.environ.items() if not k.startswith(("SDL_", "RECOMP_", "H_"))}
            env.update(extra, RECOMP_UPDATE_URL=site_url(served), RECOMP_UPDATE_TEST_CLICK="1",
                       RECOMP_UPDATE_TEST_SHOTS=folder)
            logf = open(os.path.join(folder, "stderr.txt"), "w")
            p = subprocess.Popen([program], env=env, stdout=logf, stderr=subprocess.STDOUT)
            ended = None
            try:
                ended = p.wait(timeout=60)
            except subprocess.TimeoutExpired:
                pass
            log = open(os.path.join(folder, "stderr.txt"), errors="replace").read()
            check("harness: available 1" in log and "harness: start 1" in log, "quick %s: Update now starts" % case)
            check("shows Install Update" in log, "quick %s: Sparkle's window offers 0.9.9" % case)
            if case == "good":
                check(ended is not None, "quick good: the old app quits for the update")
                for _ in range(120):
                    if app_version(app) == NEW and pids_of(program):
                        break
                    time.sleep(0.5)
                check(app_version(app) == NEW, "quick good: the app is %s" % NEW)
                check(bool(pids_of(program)), "quick good: the new version runs")
            elif case == "tampered":
                check("sparkle stopped: The update is improperly signed" in log, "quick tampered: Sparkle refuses it")
                check(app_version(app) == OLD, "quick tampered: the app stays %s" % OLD)
            else:
                check("sparkle waits: a game is open" in log and ended is None,
                      "quick game-open: no restart while a game is open")
                check(app_version(app) == OLD, "quick game-open: nothing installed while the game runs")
                p.terminate()                     # the player quits the game
                p.wait(timeout=30)
                for _ in range(120):
                    if app_version(app) == NEW:
                        break
                    time.sleep(0.5)
                check(app_version(app) == NEW, "quick game-open: installed once the game ended")
                time.sleep(3)
                check(not pids_of(program), "quick game-open: no restart after the quit")
            for pid in pids_of(program):          # the started new version, and a harness left waiting
                os.kill(pid, 15)
            if p.poll() is None:
                p.kill()
            logf.close()
            for n in os.listdir(folder):
                if n.startswith("sparkle-") and n.endswith(".png") and "-800" not in n:
                    png800(os.path.join(folder, n), os.path.join(folder, n[:-4] + "-800.png"))
    finally:
        srv.shutdown()
    print("update_mac_run quick: %s" % ("FAIL: %d checks" % len(failures) if failures else "all passed"))
    return 1 if failures else 0


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build")
    b.add_argument("--work", required=True)
    b.add_argument("--game", required=True)
    b.add_argument("--sign-test", required=True)
    b.add_argument("--sdl2-arm64")
    b.add_argument("--sdl2-x86_64")
    r = sub.add_parser("run")
    r.add_argument("--work", required=True)
    r.add_argument("--out", required=True)
    r.add_argument("--only", default="")
    q = sub.add_parser("quick")
    q.add_argument("--work", required=True)
    q.add_argument("--out", required=True)
    a = ap.parse_args()
    return {"build": cmd_build, "run": cmd_run, "quick": cmd_quick}[a.cmd](a)


if __name__ == "__main__":
    sys.exit(main())
