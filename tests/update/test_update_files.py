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
import re
import shutil
import subprocess
import sys
import tempfile

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOL = os.path.join(REPO, "tools", "release", "update_files.py")
failures = []
BIG_SIZE = 530 << 20    # above the largest download of 0.8.4 (521 MB)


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
    with open(path, "r+b") as f:
        f.seek(at % os.path.getsize(path))
        b = f.read(1)
        f.seek(-1, 1)
        f.write(bytes([b[0] ^ 0x01]))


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
        # Q655: update.json names the game only. The check refuses a file with an editor entry.
        sys.path.insert(0, os.path.dirname(TOOL))
        import update_files
        for extra in ({"editor": None}, {"editor": {"version": "1.1.0", "page": "x"}}):
            try:
                update_files.check_update_json(update_files.update_json_bytes(dict(doc, **extra)))
                failures.append("check_update_json accepted %r" % extra)
            except update_files.Fail as ex:
                print("ok: check refuses %r (%s)" % (list(extra), ex))
        g = doc["game"]
        if len(g["changes"]) != 6 or g["changes"][0] != "One fix." or g["changes"][1] != "Two fixes, on two lines." \
                or set(doc) != {"schema", "game"} or g["summary"] != "This release fixes things & adds <things>.":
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

        # The same version written again (Q655: update.json names the game only).
        expect("write again", 0, write + sign + chk)
        expect("check after the second write", 0, ["check", "--site", site] + chk, "game 0.8.4")
        # No downgrade (Q665).
        old = ["write", "--site", site, "--version", "0.8.3", "--notes", notes] + dl
        expect("an older version is refused", 1, old + sign + chk, "no downgrade")
        # A site whose update.json was changed is not written over without --replace-unverified.
        flip(os.path.join(site, "update.json"), 40)
        expect("write refuses a changed update.json in the site", 1, write + sign + chk, "--replace-unverified")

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
        expect("live site of the same version", 0, ["write", "--site", os.path.join(tmp, "site5"), "--version",
                                                    "0.8.4", "--notes", notes] + dl + sign + chk + ["--live", live_url])
        if set(json.load(open(os.path.join(tmp, "site5", "update.json")))) != {"schema", "game"}:
            failures.append("update.json of site5 names more than the game")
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

        # A download of the real size (0.8.4: 446 to 521 MB). The check tool once read at most 4 MB, so the dry run of
        # 0.8.4 failed on the .dmg (fault F517). A sparse file in the build folder, removed at the end.
        big_out = tempfile.mkdtemp(prefix="update-files-test-big-", dir=os.path.dirname(os.path.abspath(a.verify_tool)))
        try:
            for p, n in names.items():
                shutil.copyfile(os.path.join(out, n), os.path.join(big_out, n))
            with open(os.path.join(big_out, names["mac"]), "r+b") as f:
                f.truncate(BIG_SIZE - 3)
                f.seek(0, 2)
                f.write(b"end")
            big_dl = ["--mac", os.path.join(big_out, names["mac"]), "--windows", os.path.join(big_out, names["windows"]),
                      "--linux", os.path.join(big_out, names["linux"])]
            site7 = os.path.join(tmp, "site7")
            expect("write with a %d MB .dmg" % (BIG_SIZE >> 20), 0,
                   ["write", "--site", site7, "--version", "0.8.4", "--notes", notes] + big_dl + sign + chk)
            expect("check with a %d MB .dmg" % (BIG_SIZE >> 20), 0, ["check", "--site", site7, "--files", big_out] + chk)
            # The game's signature check itself on the big .dmg: good, then one changed byte at its end.
            sig = os.path.join(tmp, "big.sig")
            open(sig, "w").write(re.search(r'sparkle:edSignature="([^"]+)"',
                                           open(os.path.join(site7, "appcast.xml")).read()).group(1) + "\n")
            big = os.path.join(big_out, names["mac"])
            for name, code, want in (("good", 0, "good"), ("changed byte at the end", 1, "does not match")):
                if code:
                    flip(big, BIG_SIZE - 1)
                v = subprocess.run([a.verify_tool, "verify-file", big, sig, "--key", pk], stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, text=True)
                if v.returncode != code or want not in v.stdout:
                    failures.append("verify-file of the big .dmg, %s: exit %d\n%s" % (name, v.returncode, v.stdout))
                else:
                    print("ok   verify-file of the big .dmg, %s" % name)
            expect("check with a changed byte at the end of the big .dmg", 1,
                   ["check", "--site", site7, "--files", big_out] + chk, "SHA-256 differs")
        finally:
            shutil.rmtree(big_out, ignore_errors=True)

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
