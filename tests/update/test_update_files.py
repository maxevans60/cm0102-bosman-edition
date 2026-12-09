#!/usr/bin/env python3
"""Test of the update files (tools/release/update_files.py, game updates spec U1) on a test site, with a test key
pair made here (update_sig_test keygen), never the real key.

  test_update_files.py --sign-test <build/update_sig_test> --verify-tool <build/update_sig_tool> [--sparkle <dir>]

update_sig_test signs like Sparkle's sign_update, so the test needs no Sparkle. With Sparkle's tools
(--sparkle <dir with bin/sign_update>, SPARKLE_DIR, or build/sparkle-2.10.1 of this checkout) the write runs
once more with the real sign_update and the same test key. Exit 0 when all pass, 1 on a failure.
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOL = os.path.join(REPO, "tools", "release", "update_files.py")
failures = []


def run(argv):
    r = subprocess.run([sys.executable, "-I", TOOL] + argv, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       text=True)
    return r.returncode, r.stdout


def expect(name, code, argv, want=None):
    c, out = run(argv)
    if c != code or (want and want not in out):
        failures.append("%s: exit %d (expected %d)%s\n%s" % (name, c, code,
                                                             ", no %r" % want if want else "", out.strip()))
    else:
        print("ok   %s" % name)


def flip(path, at):
    data = bytearray(open(path, "rb").read())
    data[at % len(data)] ^= 0x01
    open(path, "wb").write(bytes(data))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sign-test", required=True)
    ap.add_argument("--verify-tool", required=True)
    ap.add_argument("--sparkle")
    ap.add_argument("--sparkle-only", action="store_true",
                    help="exit 77 (skipped) when Sparkle's tools are missing, for the ctest update_sparkle")
    a = ap.parse_args()
    tmp = tempfile.mkdtemp(prefix="update-files-test-")
    try:
        key = os.path.join(tmp, "test.key")
        pk = subprocess.run([a.sign_test, "keygen", key], stdout=subprocess.PIPE, text=True, check=True).stdout.strip()
        key2 = os.path.join(tmp, "other.key")
        pk2 = subprocess.run([a.sign_test, "keygen", key2], stdout=subprocess.PIPE, text=True,
                             check=True).stdout.strip()
        out = os.path.join(tmp, "release-0.8.4")
        os.makedirs(out)
        names = {"mac": "CM-01-02-Bosman-Edition-0.8.4-mac.dmg", "windows": "CM0102-Bosman-Edition-0.8.4-Setup.exe",
                 "linux": "CM0102-Bosman-Edition-0.8.4-x86_64.AppImage"}
        for p, n in names.items():
            open(os.path.join(out, n), "wb").write(os.urandom(5000) + p.encode())
        notes = os.path.join(out, "notes.md")
        open(notes, "w").write("\nThis release fixes things & adds <things>.\n\n- One `fix`.\n- Two **fixes**,\n"
                               "  on two lines.\n- 3\n- 4\n- 5\n- 6\n- 7\n")
        site = os.path.join(tmp, "site")
        sign = ["--sign-update", a.sign_test, "--ed-key-file", key]
        chk = ["--verify-tool", a.verify_tool, "--public-key", pk]
        dl = ["--mac", os.path.join(out, names["mac"]), "--windows", os.path.join(out, names["windows"]),
              "--linux", os.path.join(out, names["linux"])]
        write = ["write", "--site", site, "--version", "0.8.4", "--date", "2026-12-12", "--notes", notes] + dl

        # A write with a key that is not the game's key stops before the files reach the site.
        expect("write checked against another key fails", 1, write + sign + ["--verify-tool", a.verify_tool,
                                                                              "--public-key", pk2])
        if os.path.exists(os.path.join(site, "update.json")) or [f for f in os.listdir(site) if f.startswith(".")]:
            failures.append("a failed write left files in the site: %s" % os.listdir(site))
        # Without --public-key the check uses the built-in key, which is not this test key (or is empty).
        expect("write with the built-in key and a test key fails", 1, write + sign + ["--verify-tool", a.verify_tool])
        # A key file inside the repo is refused.
        inrepo = os.path.join(REPO, "build", "update-test-key-refused.key")
        expect("key file inside the repo refused", 1, write + ["--sign-update", a.sign_test, "--ed-key-file", inrepo]
               + chk, "inside the repo")

        # A good write passes the check.
        expect("write", 0, write + sign + chk)
        expect("check", 0, ["check", "--site", site, "--files", out] + chk)
        doc = json.load(open(os.path.join(site, "update.json")))
        g = doc["game"]
        if len(g["changes"]) != 6 or g["changes"][0] != "One fix." or g["changes"][1] != "Two fixes, on two lines." \
                or doc["editor"] is not None or g["summary"] != "This release fixes things & adds <things>.":
            failures.append("update.json content: %r" % doc)
        appcast = open(os.path.join(site, "appcast.xml")).read()
        if "&lt;things&gt;" not in appcast or "sparkle:edSignature=" not in appcast:
            failures.append("appcast.xml content:\n" + appcast)

        # A changed byte, a missing signature and a changed signature fail.
        for f, at in (("update.json", 30), ("update.json", -2), ("update.json.sig", 5), ("appcast.xml", 100),
                      ("appcast.xml", -40)):
            p = os.path.join(site, f)
            keep = open(p, "rb").read()
            flip(p, at)
            expect("changed byte %d of %s fails" % (at, f), 1, ["check", "--site", site] + chk, "FAILED")
            open(p, "wb").write(keep)
        p = os.path.join(site, "update.json.sig")
        keep = open(p, "rb").read()
        os.unlink(p)
        expect("missing update.json.sig fails", 1, ["check", "--site", site] + chk, "missing")
        open(p, "wb").write(b"")
        expect("empty update.json.sig fails", 1, ["check", "--site", site] + chk, "no signature")
        open(p, "wb").write(keep)
        p = os.path.join(site, "appcast.xml")
        keep = open(p, "rb").read()
        open(p, "wb").write(keep[:keep.rindex(b"<!-- sparkle-signatures:")])
        expect("appcast.xml without its signature fails", 1, ["check", "--site", site] + chk, "no signature")
        open(p, "wb").write(keep)
        expect("check with another key fails", 1, ["check", "--site", site, "--verify-tool", a.verify_tool,
                                                   "--public-key", pk2], "does not match")
        # A download that differs from update.json fails the --files check.
        d = os.path.join(out, names["windows"])
        keep = open(d, "rb").read()
        flip(d, 10)
        expect("changed download fails", 1, ["check", "--site", site, "--files", out] + chk, "SHA-256")
        open(d, "wb").write(keep)
        expect("check after the restores", 0, ["check", "--site", site, "--files", out] + chk)

        # A Bosman Editor release changes only the editor entry, signed again; the next game release keeps it.
        expect("editor", 0, ["editor", "--site", site, "--version", "0.2.0", "--page",
                             "https://github.com/maxevans60/bosman-editor/releases/tag/v0.2.0"] + sign + chk)
        expect("check after editor", 0, ["check", "--site", site] + chk, "editor 0.2.0")
        expect("editor with a wrong page fails", 1, ["editor", "--site", site, "--version", "0.3.0", "--page",
                                                     "https://example.com/x"] + sign + chk)
        expect("check after the failed editor", 0, ["check", "--site", site] + chk, "editor 0.2.0")
        expect("write again keeps the editor", 0, write + sign + chk)
        expect("check after the second write", 0, ["check", "--site", site] + chk, "editor 0.2.0")
        # No downgrade (Q665).
        old = ["write", "--site", site, "--version", "0.8.3", "--notes", notes] + dl
        expect("an older version is refused", 1, old + sign + chk, "no downgrade")
        # A site whose update.json was changed is not signed again by editor.
        flip(os.path.join(site, "update.json"), 40)
        expect("editor refuses a changed update.json", 1, ["editor", "--site", site, "--version", "0.2.1", "--page",
                                                          "https://github.com/maxevans60/bosman-editor/releases/tag/"
                                                          "v0.2.1"] + sign + chk, "signature")

        # Live site and release checks (write_update_files.sh --published), with file:// in place of https://.
        fix = os.path.join(site, "update.json")
        flip(fix, 40)  # undo the change above
        expect("site good again", 0, ["check", "--site", site] + chk)
        live_url = "file://" + site + "/"
        site3 = os.path.join(tmp, "site3")
        newer = ["write", "--site", site3, "--version", "0.8.5", "--notes", notes] + dl
        expect("write 0.8.5 to a second site", 0, newer + sign + chk)
        expect("live site newer is refused", 1, ["write", "--site", os.path.join(tmp, "site4"), "--version", "0.8.3",
                                                 "--notes", notes] + dl + sign + chk + ["--live", "file://" + site3 + "/"],
               "the live site already offers 0.8.5")
        expect("live editor entry is kept", 0, ["write", "--site", os.path.join(tmp, "site5"), "--version", "0.8.4",
                                                "--notes", notes] + dl + sign + chk + ["--live", live_url])
        if json.load(open(os.path.join(tmp, "site5", "update.json")))["editor"]["version"] != "0.2.0":
            failures.append("the live editor entry was not kept")
        expect("older editor version refused", 1, write + sign + chk + ["--editor-version", "0.1.0", "--editor-page",
               "https://github.com/maxevans60/bosman-editor/releases/tag/v0.1.0"], "newer than 0.1.0")
        sums = os.path.join(tmp, "SHA256SUMS")
        with open(sums, "w") as f:
            for n in names.values():
                f.write("%s  %s\n" % (hashlib.sha256(open(os.path.join(out, n), "rb").read()).hexdigest(), n))
        expect("release sums match", 0, write + sign + chk + ["--release-sums", sums])
        lines = open(sums).read().splitlines()
        lines[1] = "0" * 64 + lines[1][64:]
        open(sums, "w").write("\n".join(lines) + "\n")
        expect("release sums differ", 1, write + sign + chk + ["--release-sums", sums], "SHA256SUMS")
        # A site signed with an old key (after a key change) stops a write, unless --replace-unverified.
        old_key = ["--sign-update", a.sign_test, "--ed-key-file", key2]
        site6 = os.path.join(tmp, "site6")
        expect("write with the old key", 0, ["write", "--site", site6, "--version", "0.8.3", "--notes", notes] + dl
               + old_key + ["--verify-tool", a.verify_tool, "--public-key", pk2])
        w6 = ["write", "--site", site6, "--version", "0.8.4", "--notes", notes] + dl + sign + chk
        expect("old-key site stops the write", 1, w6, "--replace-unverified")
        expect("old-key site with --replace-unverified", 0, w6 + ["--replace-unverified"])
        expect("check after the key change", 0, ["check", "--site", site6] + chk)

        # The real sign_update with the test key, when Sparkle's tools are here.
        sp = a.sparkle or os.environ.get("SPARKLE_DIR") or os.path.join(REPO, "build", "sparkle-2.10.1")
        real = os.path.join(sp, "bin", "sign_update")
        if os.access(real, os.X_OK):
            site2 = os.path.join(tmp, "site2")
            write2 = ["write", "--site", site2, "--version", "0.8.4", "--notes", notes] + dl
            expect("write with Sparkle's sign_update", 0, write2 + ["--sign-update", real, "--ed-key-file", key] + chk)
            expect("check of Sparkle's files", 0, ["check", "--site", site2, "--files", out] + chk)
            v = subprocess.run([real, "--verify", "--ed-key-file", key, os.path.join(site2, "appcast.xml")],
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            if v.returncode != 0:
                failures.append("Sparkle's own check of appcast.xml failed: " + v.stdout)
            else:
                print("ok   Sparkle's own check of appcast.xml")
        elif a.sparkle_only:
            print("skip: no Sparkle tools at %s (tools/release/get_sparkle.sh)" % real)
            return 77
        else:
            print("skip the write with Sparkle's sign_update (no %s): see the test update_sparkle" % real)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    for f in failures:
        print("FAIL " + f)
    print("update_files: %s" % ("%d failures" % len(failures) if failures else "all passed"))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
