#!/usr/bin/env python3
"""The files of the Windows Update now test (game updates spec U4, Testing seam 3), made on the Mac.

  update_now_files.py --exe <build-win/cm0102_recomp.exe> --game <clean files> --sign-test <build/update_sig_test>
      --out <folder> [--zlib]

Writes into <out>:
  old/Setup.exe          the installer of this build (the version of CMakeLists.txt, for example 0.8.3)
  new/cm0102_recomp.exe  the same program with its version texts changed to 0.9.9 (a test copy, never released)
  site/good/             update.json and update.json.sig for 0.9.9, signed with a test key (never the real key);
                         its Windows download names the new installer with its real SHA-256 and size
  site/files/            CM0102-Bosman-Edition-0.9.9-Setup.exe, the new installer
  site/changed/          the same installer with one byte changed (its SHA-256 differs from update.json)
  site/long/             the same installer with 4096 bytes more than update.json says
  site/key.txt           the test public key (test.key, the private test key, sits beside site/)
--zlib packs the installers with zlib in place of lzma (makensis -X), so that a test build takes minutes, not
half an hour. The installer script is the same.
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(REPO, "tools", "release"))
import update_files  # noqa: E402
import update_site  # noqa: E402

NEW = "0.9.9"


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def makensis(version, exe, game, out, zlib):
    cmd = ["makensis", "-V2", "-INPUTCHARSET", "UTF8"]
    if zlib:
        cmd.append("-XSetCompressor /FINAL zlib")
    cmd += ["-DVERSION=" + version, "-DEXE=" + exe, "-DGAME_DIR=" + game, "-DOUT_FILE=" + out,
            "-DLICENCES=" + os.path.join(REPO, "packaging", "licences"),
            os.path.join(REPO, "packaging", "windows", "installer.nsi")]
    subprocess.run(cmd, check=True, env=dict(os.environ, LC_ALL="en_US.UTF-8"))


def patch_version(src, dst, old, new):
    """The program with each version text (UTF-8 and UTF-16) old changed to new: a test copy that says it is new."""
    assert len(old) == len(new)
    data = open(src, "rb").read()
    n = data.count(old.encode()) + data.count(old.encode("utf-16-le"))
    data = data.replace(old.encode(), new.encode()).replace(old.encode("utf-16-le"), new.encode("utf-16-le"))
    if n < 3:
        raise SystemExit("update_now_files: %s holds %s only %d times" % (src, old, n))
    open(dst, "wb").write(data)
    return n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", required=True)
    ap.add_argument("--game", required=True)
    ap.add_argument("--sign-test", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--zlib", action="store_true")
    a = ap.parse_args()
    current = update_site.game_version()
    out = os.path.abspath(a.out)
    for d in ("old", "new", "site/good", "site/files", "site/changed", "site/long"):
        os.makedirs(os.path.join(out, d), exist_ok=True)
    makensis(current, os.path.abspath(a.exe), a.game, os.path.join(out, "old", "Setup.exe"), a.zlib)
    new_exe = os.path.join(out, "new", "cm0102_recomp.exe")
    print("version texts changed: %d" % patch_version(a.exe, new_exe, current, NEW))
    name = "CM0102-Bosman-Edition-%s-Setup.exe" % NEW
    setup = os.path.join(out, "site", "files", name)
    makensis(NEW, new_exe, a.game, setup, a.zlib)
    changed = os.path.join(out, "site", "changed", name)
    shutil.copyfile(setup, changed)
    with open(changed, "r+b") as f:                       # one byte in the middle of the packed files
        f.seek(os.path.getsize(changed) // 2)
        b = f.read(1)
        f.seek(-1, 1)
        f.write(bytes([b[0] ^ 0x40]))
    with open(os.path.join(out, "site", "long", name), "wb") as f:   # the installer and 4096 more bytes
        f.write(open(setup, "rb").read() + b"\0" * 4096)
    doc = update_site.doc_for(NEW)
    doc["game"]["downloads"]["windows"] = {"name": name, "url": update_files.download_url(NEW, name),
                                           "sha256": sha256(setup), "size": os.path.getsize(setup)}
    data = update_files.update_json_bytes(doc)
    update_files.check_update_json(data)                  # the form that the release writes
    key = os.path.join(out, "test.key")                   # the private test key stays outside the served site
    pk = update_site.keygen(a.sign_test, key)
    p = os.path.join(out, "site", "good", "update.json")
    open(p, "wb").write(data)
    open(p + ".sig", "w").write(update_site.sign(a.sign_test, key, p))
    open(os.path.join(out, "site", "key.txt"), "w").write(pk + "\n")
    print("old %s, new %s (%d bytes, %s)" % (current, NEW, os.path.getsize(setup), sha256(setup)))


if __name__ == "__main__":
    main()
