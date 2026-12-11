#!/usr/bin/env python3
"""The update check against a local test site (game updates spec U2, Testing seam 1).

  update_check_run.py --sign-test <build/update_sig_test> --check-test <build/update_check_test>
      [--runner "wine64"] [--site <folder of update_site.py> --key <its public key>]

Makes the test site of update_site.py (signed with a test key), serves it on 127.0.0.1 and runs
update_check_test fetch for each case: a good file (ok, and a kept copy that a second check uses with no fetch),
a bad signature, a file changed after the signature, no signature file, a signed file in the wrong form, a server
that never answers (timeout, within the 5-second limit) and a port where nothing listens (no network). --runner
runs the test program through another program (the Windows build under wine).
Exit 0 when every case passes.
"""
import argparse
import os
import shlex
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import update_site  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sign-test")
    ap.add_argument("--check-test", required=True)
    ap.add_argument("--runner", default="")
    ap.add_argument("--site", help="a site made by update_site.py (with --key), when this machine cannot sign")
    ap.add_argument("--key")
    a = ap.parse_args()
    tmp = tempfile.mkdtemp(prefix="update-check-run-")
    failures = []
    try:
        root = a.site or os.path.join(tmp, "site")
        pk = a.key or update_site.make_site(a.sign_test, root)
        srv, port = update_site.serve(root)
        site = "http://127.0.0.1:%d/" % port
        runner = shlex.split(a.runner)

        def run(name, args):
            r = subprocess.run(runner + [a.check_test] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               text=True, timeout=60)
            ok = r.returncode == 0
            print("%s: %s" % ("ok" if ok else "FAIL", name))
            if not ok:
                failures.append(name)
                print(r.stdout)
            return r

        kept = os.path.join(tmp, "kept")
        cases = [("good file", "good", "ok", kept), ("bad signature", "badsig", "bad-signature", None),
                 ("file changed after the signature", "changed", "bad-signature", None),
                 ("no signature file", "nosig", "bad-signature", None),
                 ("signed file in the wrong form", "badform", "bad-form", None),
                 ("timeout", "slow", "timeout", None), ("timeout on the signature file", "slowsig", "timeout", None)]
        for name, case, want, folder in cases:
            run(name, ["fetch", site + case + "/", pk, want, folder or os.path.join(tmp, "kept-" + case)])
        run("no network", ["fetch", "http://127.0.0.1:%d/good/" % update_site.free_port(), pk, "no-network",
                           os.path.join(tmp, "kept-nonet")])
        run("the kept copy", ["cached", site + "good/", pk, kept])
        # The second start of the day uses the kept copy: no fetch from a server that is gone.
        srv.shutdown()
        srv.server_close()
        kept2 = os.path.join(tmp, "kept2")
        srv2, port2 = update_site.serve(root)
        site2 = "http://127.0.0.1:%d/good/" % port2
        run("first start of the day", ["fetch", site2, pk, "ok", kept2])
        srv2.shutdown()
        srv2.server_close()
        run("second start uses the kept copy", ["fetch", site2, pk, "ok", kept2])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("update_check_run: %s" % ("FAIL: " + ", ".join(failures) if failures else "all passed"))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
