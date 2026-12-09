#!/usr/bin/env python3
"""A local test site for the update check (game updates spec U2, Testing seam 1, Q668).

make_site writes update.json and update.json.sig in the form of tools/release/update_files.py, signed with a test key
that update_sig_test makes (never the real key), in one folder for each case:

  good/      a good file
  badsig/    the signature of another test key
  changed/   one byte of update.json changed after the signature
  nosig/     no update.json.sig (404)
  badform/   a signed file that is not in the form of update_files.py
  same/      a good file that names the version of the game and a new Bosman Editor (the editor line only)
  quiet/     a good file with the version of the game and no Bosman Editor (no notice: the same-save runs)
  slow/      the server takes the connection and never answers (the timeout)
  slowsig/   update.json comes at once, update.json.sig never (the limit covers both files)

serve(root) answers on 127.0.0.1 with a free port, on a thread. Run alone, it makes a site and serves it:

  update_site.py --sign-test <build/update_sig_test> --out <dir> [--version 0.9.9] [--current 0.8.3] [--port N]
"""
import argparse
import http.server
import json
import os
import socketserver
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools", "release"))
import update_files  # noqa: E402

CASES = ("good", "badsig", "changed", "nosig", "badform", "same", "quiet", "slow", "slowsig")
CHANGES = ["Fixes the late Paulista finals.", "A notice on the start screen when a new version is out.",
           "Saves of 0.8.3 load as before.", "Text with an accent: Atlético, and a long line that runs on past "
           "the width of the band so that it wraps onto a second line of its own."]


def doc_for(version, editor):
    names = {"mac": "CM-01-02-Bosman-Edition-%s-mac.dmg" % version,
             "windows": "CM0102-Bosman-Edition-%s-Setup.exe" % version,
             "linux": "CM0102-Bosman-Edition-%s-x86_64.AppImage" % version}
    downloads = {p: {"name": n, "url": update_files.download_url(version, n), "sha256": "ab" * 32, "size": 1000}
                 for p, n in names.items()}
    game = {"version": version, "date": "2026-12-20", "summary": "Bosman Edition %s fixes the faults of the "
            "last release." % version, "changes": CHANGES, "release_page": update_files.release_page(version),
            "downloads": downloads}
    ed = {"version": editor, "page": "https://github.com/%s/releases/tag/v%s" % (update_files.EDITOR_REPO, editor)} \
        if editor else None
    return {"schema": 1, "game": game, "editor": ed}


def sign(sign_test, key, path):
    out = subprocess.run([sign_test, "--ed-key-file", key, path], stdout=subprocess.PIPE, text=True, check=True)
    return out.stdout.strip() + "\n"


def keygen(sign_test, path):
    return subprocess.run([sign_test, "keygen", path], stdout=subprocess.PIPE, text=True, check=True).stdout.strip()


def game_version():
    """The version of this checkout's game (project() of CMakeLists.txt): the game's CM0102_VERSION."""
    import re
    m = re.search(r"project\(cm0102-mac VERSION ([0-9.]+)", open(os.path.join(REPO, "CMakeLists.txt")).read())
    return m.group(1)


def make_site(sign_test, out, version="0.9.9", current=None, editor="1.1.0"):
    """Writes the cases into out. Returns the test public key (base64)."""
    current = current or game_version()
    os.makedirs(out, exist_ok=True)
    key, other = os.path.join(out, "test.key"), os.path.join(out, "other.key")
    pk = keygen(sign_test, key)
    keygen(sign_test, other)
    for case in CASES:
        d = os.path.join(out, case)
        os.makedirs(d, exist_ok=True)
        data = update_files.update_json_bytes(doc_for(current if case in ("same", "quiet") else version,
                                                       None if case == "quiet" else editor))
        if case != "badform":
            update_files.check_update_json(data)     # the same form as the release writes
        else:
            bad = json.loads(data)
            bad["game"]["release_page"] = "https://example.com/elsewhere"
            data = update_files.update_json_bytes(bad)
        p = os.path.join(d, "update.json")
        open(p, "wb").write(data)
        sig = sign(sign_test, other if case == "badsig" else key, p)
        if case == "changed":
            open(p, "wb").write(data.replace(b"fixes the faults", b"fixes the fault!"))
        if case != "nosig":
            open(os.path.join(d, "update.json.sig"), "w").write(sig)
    return pk


class Handler(http.server.SimpleHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):
        pass

    def do_GET(self):
        if self.path.startswith("/slow/") or self.path == "/slowsig/update.json.sig":
            time.sleep(12)                       # longer than the game's 5-second limit
            self.close_connection = True
            return
        super().do_GET()


class Server(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def serve(root, port=0):
    """Serves root on 127.0.0.1 on a thread. Returns (server, port)."""
    handler = lambda *a, **k: Handler(*a, directory=root, **k)  # noqa: E731
    srv = Server(("127.0.0.1", port), handler)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv, srv.server_address[1]


def free_port():
    """A port with nothing listening on it (no network)."""
    import socket
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]
    s.close()
    return p


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sign-test", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--version", default="0.9.9")
    ap.add_argument("--current")
    ap.add_argument("--port", type=int, default=0)
    a = ap.parse_args()
    pk = make_site(a.sign_test, a.out, a.version, a.current)
    srv, port = serve(a.out, a.port)
    print("key %s port %d" % (pk, port), flush=True)
    try:
        while True:
            time.sleep(3600)
    except KeyboardInterrupt:
        srv.shutdown()


if __name__ == "__main__":
    main()
