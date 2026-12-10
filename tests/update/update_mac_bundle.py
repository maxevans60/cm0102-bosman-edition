#!/usr/bin/env python3
"""Sparkle in the Mac app (game updates spec U3, Q654, Q662, Q668): tools/mac/add_sparkle.sh and check 11 of
tools/mac/check_package.py, on a small app made here (a few seconds, no game build).

  update_mac_bundle.py [--sign-id <identity>]

Checks:
  release   add_sparkle.sh puts Sparkle 2.10.1 into the app with the release keys of Info.plist (the site's
            appcast.xml, the built-in update key, a signed feed, no automatic checks); check_package.py --sparkle-only
            passes. With --sign-id the parts are signed with that identity, else ad hoc.
  test      with MAC_UPDATE_TEST_KEY, MAC_UPDATE_TEST_URL and MAC_UPDATE_TEST_USER the app trusts the test key and has
            LSEnvironment; check_package.py fails it (a test build never passes the release check).
  partial   one test variable alone, or a site that is not local: add_sparkle.sh stops with code 2.
  release-guard   make_release.sh stops with code 2 while a test variable is set, before it builds anything.
Exit 0 when every check passes.
"""
import argparse
import os
import plistlib
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
ADD = os.path.join(REPO, "tools", "mac", "add_sparkle.sh")
CHECK = os.path.join(REPO, "tools", "mac", "check_package.py")
TEST_KEY = "AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8="
TEST_ENV = {"MAC_UPDATE_TEST_KEY": TEST_KEY, "MAC_UPDATE_TEST_URL": "http://127.0.0.1:18574/good/",
            "MAC_UPDATE_TEST_USER": "/tmp/cm0102-update-test-user"}
failures = []


def check(ok, text):
    print("%s: %s" % ("ok" if ok else "FAIL", text), flush=True)
    if not ok:
        failures.append(text)


def clean_env(extra=None):
    env = {k: v for k, v in os.environ.items() if not k.startswith("MAC_UPDATE_TEST_")}
    env.update(extra or {})
    return env


def make_app(work, name):
    app = os.path.join(work, name + ".app")
    os.makedirs(os.path.join(app, "Contents", "MacOS"))
    src = os.path.join(work, "main.c")
    open(src, "w").write("int main(void) { return 0; }\n")
    subprocess.run(["cc", "-arch", "arm64", "-arch", "x86_64", "-o", os.path.join(app, "Contents", "MacOS",
                    "cm0102_recomp"), src], check=True)
    text = open(os.path.join(REPO, "tools", "mac", "Info.plist.in")).read().replace("@VERSION@", "0.8.4")
    open(os.path.join(app, "Contents", "Info.plist"), "w").write(text)
    return app


def add(app, sign, env):
    return subprocess.run([ADD, app, "--sign", sign], env=env, capture_output=True, text=True)


def package_check(app, sign_id):
    cmd = [sys.executable, "-I", CHECK, app, "--sparkle-only", "--archs", "arm64,x86_64"]
    if sign_id:
        cmd += ["--sign-id", sign_id]
    return subprocess.run(cmd, capture_output=True, text=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sign-id")
    a = ap.parse_args()
    work = tempfile.mkdtemp(prefix="cm0102-mac-bundle-")
    try:
        sign = a.sign_id or "-"
        app = make_app(work, "release")
        r = add(app, sign, clean_env())
        check(r.returncode == 0, "release: add_sparkle.sh ends with 0 (%s)" % r.stderr.strip()[-300:])
        r = package_check(app, a.sign_id)
        check(r.returncode == 0, "release: check_package.py --sparkle-only passes%s" % (
            "" if r.returncode == 0 else "\n" + "\n".join(x for x in r.stdout.splitlines() if x.startswith("FAIL"))))
        app_sign = ["codesign", "--force", "--sign", sign] + (["--options", "runtime", "--timestamp"] if a.sign_id else [])
        subprocess.run(app_sign + [app], check=True, capture_output=True)
        r = subprocess.run(["codesign", "--verify", "--strict", "--deep", app], capture_output=True, text=True)
        check(r.returncode == 0, "release: the app with Sparkle passes codesign --verify --deep (%s)" % r.stderr.strip())
        r = add(app, sign, clean_env())
        check(r.returncode != 0, "release: a second add_sparkle.sh on the same app stops")

        app = make_app(work, "test")
        r = add(app, sign, clean_env(TEST_ENV))
        check(r.returncode == 0 and "TEST BUILD" in r.stderr, "test: add_sparkle.sh makes a test build")
        info = plistlib.load(open(os.path.join(app, "Contents", "Info.plist"), "rb"))
        check(info.get("SUPublicEDKey") == TEST_KEY, "test: SUPublicEDKey is the test key")
        check(info.get("LSEnvironment") == {"RECOMP_UPDATE_URL": TEST_ENV["MAC_UPDATE_TEST_URL"],
                                            "RECOMP_UPDATE_KEY": TEST_KEY,
                                            "RECOMP_USER_DIR": TEST_ENV["MAC_UPDATE_TEST_USER"]},
              "test: LSEnvironment names the test site, key and user folder")
        check(info.get("CFBundleIdentifier", "").endswith(".updatetest"), "test: its own bundle identifier")
        r = package_check(app, None)
        out = r.stdout
        check(r.returncode == 1 and "SUPublicEDKey is" in out and "a test build" in out,
              "test: check_package.py fails a test build")

        for name, env in (("key alone", {"MAC_UPDATE_TEST_KEY": TEST_KEY}),
                          ("not local", dict(TEST_ENV, MAC_UPDATE_TEST_URL="http://example.com:80/good/")),
                          ("https", dict(TEST_ENV, MAC_UPDATE_TEST_URL="https://127.0.0.1:18574/good/"))):
            app = make_app(work, "partial-" + name.replace(" ", "-"))
            r = add(app, sign, clean_env(env))
            check(r.returncode == 2 and not os.path.exists(os.path.join(app, "Contents", "Frameworks", "Sparkle.framework")),
                  "partial (%s): add_sparkle.sh stops with 2 and adds nothing" % name)

        r = subprocess.run([os.path.join(REPO, "tools", "release", "make_release.sh"), "--game", work],
                           env=clean_env({"MAC_UPDATE_TEST_URL": TEST_ENV["MAC_UPDATE_TEST_URL"]}),
                           capture_output=True, text=True, timeout=60)
        check(r.returncode == 2 and "MAC_UPDATE_TEST_" in r.stderr,
              "release-guard: make_release.sh stops while MAC_UPDATE_TEST_URL is set (code %d)" % r.returncode)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("update_mac_bundle: %s" % ("FAIL: %d checks" % len(failures) if failures else "all passed"))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
