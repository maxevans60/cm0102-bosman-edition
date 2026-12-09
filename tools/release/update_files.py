#!/usr/bin/env python3
"""Writes, signs and checks the update files of the project site (game updates spec U1, Q657 to Q666).

The update files are site/update.json, site/update.json.sig and site/appcast.xml. Every game from 0.8.4 reads
update.json at its start (U2), and the Mac app hands appcast.xml to Sparkle (U3, Q662). Both are signed with the
update key: Sparkle's sign_update signs with the private key in the keychain (account UPDATE_KEY_ACCOUNT of
src/recomp_rt/win/update_key.h), and the check uses the game's own code and its built-in public key
(build/update_sig_tool). This script never reads the private key.

  update_files.py write --site <dir> --version <v> --notes <notes.md> --mac <dmg> --windows <Setup.exe>
      --linux <AppImage> [--date <yyyy-mm-dd>] [--editor-version <v> --editor-page <url>] <signing> <checking>
  update_files.py editor --site <dir> --version <v> --page <url> <signing> <checking>
  update_files.py check --site <dir or https URL> [--files <dir>] [--online] <checking>

  <signing>   [--sign-update <path>] [--ed-key-file <file>]. Default: Sparkle's sign_update of
              tools/release/get_sparkle.sh with the keychain key. --ed-key-file is for tests and must be outside
              the repo.
  <checking>  --verify-tool <build/update_sig_tool> [--public-key <base64>]. Default: the key built into the game.

write: make_release.sh runs it after the GitHub release is live (Q666). It writes the three files into a new folder
in --site, signs them, checks them with the game's key and only then moves them into --site. It keeps the editor
entry of the update.json already in --site when that file's signature is good and no --editor-* is given. It refuses
a version lower than the one in --site (Q665, no downgrade).
editor: a Bosman Editor release changes the editor entry of update.json and signs it again (Q666, Q655).
check: checks the signatures with the game's key, the form of update.json and that appcast.xml names the Mac
download of update.json. --files <dir> also checks the SHA-256, size and Sparkle signature of the downloads in
<dir>. --online also asks GitHub for each download address (status 200 and the size).
Exit 0 when every check passes, 1 when one fails, 2 on a usage error.
"""
import argparse
import datetime
import email.utils
import hashlib
import html
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.error
import urllib.request
import xml.etree.ElementTree as ET

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GH_REPO = "maxevans60/cm0102-bosman-edition"
EDITOR_REPO = "maxevans60/bosman-editor"
SITE_URL = "https://maxevans60.github.io/cm0102-bosman-edition/"
SPARKLE_VERSION = "2.10.1"
SPARKLE_NS = "http://www.andymatuschak.org/xml-namespaces/sparkle"
VERSION_RE = re.compile(r"^(0|[1-9][0-9]{0,3})\.(0|[1-9][0-9]{0,3})\.(0|[1-9][0-9]{0,3})$")
SIG_RE = re.compile(r"^[A-Za-z0-9+/]{86}==$")
MAX_CHANGES = 6
PLATFORMS = ("mac", "windows", "linux")
FILES = ("update.json", "update.json.sig", "appcast.xml")


class Fail(Exception):
    pass


def version_tuple(v):
    m = VERSION_RE.match(v or "")
    if not m:
        raise Fail("version %r is not in the form 0.8.4" % v)
    return tuple(int(x) for x in m.groups())


def key_account():
    text = open(os.path.join(REPO, "src/recomp_rt/win/update_key.h")).read()
    m = re.search(r'#define UPDATE_KEY_ACCOUNT "([^"]+)"', text)
    if not m:
        raise Fail("src/recomp_rt/win/update_key.h names no UPDATE_KEY_ACCOUNT")
    return m.group(1)


def download_url(version, name):
    return "https://github.com/%s/releases/download/v%s/%s" % (GH_REPO, version, name)


def release_page(version):
    return "https://github.com/%s/releases/tag/v%s" % (GH_REPO, version)


def min_macos():
    text = open(os.path.join(REPO, "tools/mac/Info.plist.in")).read()
    m = re.search(r"<key>LSMinimumSystemVersion</key>\s*<string>([0-9.]+)</string>", text)
    if not m:
        raise Fail("tools/mac/Info.plist.in has no LSMinimumSystemVersion")
    return m.group(1)


# ---- signing (Sparkle's sign_update) ----

class Signer:
    def __init__(self, args):
        self.tool = args.sign_update or os.path.join(
            os.environ.get("SPARKLE_DIR") or os.path.join(REPO, "build", "sparkle-" + SPARKLE_VERSION), "bin",
            "sign_update")
        if not os.access(self.tool, os.X_OK):
            raise Fail("no sign_update at %s: run tools/release/get_sparkle.sh" % self.tool)
        if args.ed_key_file:
            key = os.path.realpath(args.ed_key_file)
            inside = subprocess.run(["git", "-C", os.path.dirname(key), "rev-parse", "--show-toplevel"],
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
            if inside or os.path.commonpath([key, os.path.realpath(REPO)]) == os.path.realpath(REPO):
                raise Fail("the key file %s is inside the repo or another git repo: a private key never goes in a "
                           "repo" % key)
            self.key_args = ["--ed-key-file", key]
        else:
            self.key_args = ["--account", key_account()]

    def sign_file(self, path):
        out = subprocess.run([self.tool, "-p"] + self.key_args + [path], stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, text=True)
        sig = out.stdout.strip()
        if out.returncode != 0 or not SIG_RE.match(sig):
            raise Fail("sign_update could not sign %s: %s" % (os.path.basename(path), (out.stdout + out.stderr).strip()))
        return sig

    def sign_feed(self, path):
        out = subprocess.run([self.tool, "--disable-signing-warning"] + self.key_args + [path],
                             stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        if out.returncode != 0:
            raise Fail("sign_update could not sign %s: %s" % (os.path.basename(path), (out.stdout + out.stderr).strip()))


# ---- checking (the game's code, build/update_sig_tool) ----

class Verifier:
    def __init__(self, args):
        self.tool = args.verify_tool
        if not self.tool or not os.access(self.tool, os.X_OK):
            raise Fail("give --verify-tool <build/update_sig_tool> (cmake --build build --target update_sig_tool)")
        self.key = ["--key", args.public_key] if args.public_key else []
        if not args.public_key:
            r = subprocess.run([self.tool, "key"], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            if r.returncode != 0:
                raise Fail("the game has no update key yet (src/recomp_rt/win/update_key.h): run "
                           "tools/release/set_update_key.sh first")

    def _run(self, argv):
        r = subprocess.run([self.tool] + argv + self.key, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        return r.returncode == 0, (r.stdout + r.stderr).strip()

    def file(self, path, sig_path):
        ok, msg = self._run(["verify-file", path, sig_path])
        if not ok:
            raise Fail("signature of %s: %s" % (os.path.basename(path), msg.split(": ")[-1]))

    def feed(self, path):
        ok, msg = self._run(["verify-feed", path])
        if not ok:
            raise Fail("signature of %s: %s" % (os.path.basename(path), msg.split(": ")[-1]))

    def detached(self, path, sig):
        with tempfile.NamedTemporaryFile("w", suffix=".sig", delete=False) as f:
            f.write(sig + "\n")
        try:
            self.file(path, f.name)
        finally:
            os.unlink(f.name)


# ---- the files ----

def read_notes(path):
    """The lead paragraph and the first bullets of a CHANGELOG section (make_release.sh writes notes.md)."""
    summary, changes, para = [], [], True
    for line in open(path, encoding="utf-8").read().splitlines():
        s = line.strip()
        if s.startswith("- "):
            para = False
            changes.append(s[2:].strip())
        elif s and para:
            summary.append(s)
        elif s and changes:
            changes[-1] += " " + s
        elif not s and summary:
            para = False
    clean = lambda t: re.sub(r"[`*]", "", t)
    if not summary and not changes:
        raise Fail("the notes %s are empty" % path)
    return clean(" ".join(summary)), [clean(c) for c in changes[:MAX_CHANGES]]


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def update_json_bytes(data):
    return (json.dumps(data, indent=2, ensure_ascii=True) + "\n").encode("ascii")


def appcast_bytes(game, dmg_sig):
    mac = game["downloads"]["mac"]
    v = game["version"]
    when = datetime.datetime.strptime(game["date"], "%Y-%m-%d").replace(hour=12, tzinfo=datetime.timezone.utc)
    notes = "<p>%s</p>" % html.escape(game["summary"]) if game["summary"] else ""
    if game["changes"]:
        notes += "<ul>%s</ul>" % "".join("<li>%s</li>" % html.escape(c) for c in game["changes"])
    notes += '<p><a href="%s">All changes</a></p>' % html.escape(game["release_page"])
    if "]]>" in notes:
        raise Fail("the notes hold ]]>")
    text = """<?xml version="1.0" encoding="utf-8"?>
<rss version="2.0" xmlns:sparkle="%(ns)s">
  <channel>
    <title>CM 01/02 Bosman Edition</title>
    <link>%(site)s</link>
    <item>
      <title>CM 01/02 Bosman Edition %(v)s</title>
      <pubDate>%(date)s</pubDate>
      <sparkle:version>%(v)s</sparkle:version>
      <sparkle:shortVersionString>%(v)s</sparkle:shortVersionString>
      <sparkle:minimumSystemVersion>%(minos)s</sparkle:minimumSystemVersion>
      <link>%(page)s</link>
      <description><![CDATA[%(notes)s]]></description>
      <enclosure url="%(url)s" length="%(size)d" type="application/octet-stream" sparkle:edSignature="%(sig)s"/>
    </item>
  </channel>
</rss>
""" % {"ns": SPARKLE_NS, "site": SITE_URL, "v": v, "date": email.utils.format_datetime(when),
       "minos": min_macos(), "page": html.escape(game["release_page"]), "notes": notes,
       "url": html.escape(mac["url"]), "size": mac["size"], "sig": dmg_sig}
    return text.encode("utf-8")


def check_update_json(data):
    """The form of update.json, after its signature passed. Returns the parsed file."""
    try:
        doc = json.loads(data.decode("ascii"))
    except (UnicodeDecodeError, ValueError) as e:
        raise Fail("update.json is not ASCII JSON: %s" % e)
    if not isinstance(doc, dict) or doc.get("schema") != 1 or set(doc) != {"schema", "game", "editor"}:
        raise Fail("update.json: needs exactly schema 1, game and editor")
    g = doc["game"]
    keys = {"version", "date", "summary", "changes", "release_page", "downloads"}
    if not isinstance(g, dict) or set(g) != keys:
        raise Fail("update.json: game needs exactly %s" % ", ".join(sorted(keys)))
    v = g["version"]
    version_tuple(v)
    try:
        datetime.datetime.strptime(g["date"], "%Y-%m-%d")
    except (TypeError, ValueError):
        raise Fail("update.json: date %r is not yyyy-mm-dd" % g["date"])
    if not isinstance(g["summary"], str) or not isinstance(g["changes"], list) or len(g["changes"]) > MAX_CHANGES \
            or not all(isinstance(c, str) and c for c in g["changes"]):
        raise Fail("update.json: summary or changes in the wrong form")
    if g["release_page"] != release_page(v):
        raise Fail("update.json: release_page is not %s" % release_page(v))
    d = g["downloads"]
    if not isinstance(d, dict) or set(d) != set(PLATFORMS):
        raise Fail("update.json: downloads needs exactly mac, windows and linux")
    for p in PLATFORMS:
        e = d[p]
        if not isinstance(e, dict) or set(e) != {"name", "url", "sha256", "size"}:
            raise Fail("update.json: downloads.%s needs exactly name, url, sha256 and size" % p)
        if not re.match(r"^[A-Za-z0-9._-]+$", e["name"]) or e["url"] != download_url(v, e["name"]):
            raise Fail("update.json: downloads.%s url is not the download of release %s" % (p, v))
        if not isinstance(e["sha256"], str) or not re.match(r"^[0-9a-f]{64}$", e["sha256"]):
            raise Fail("update.json: downloads.%s sha256 is not 64 hex digits" % p)
        if not isinstance(e["size"], int) or isinstance(e["size"], bool) or e["size"] <= 0:
            raise Fail("update.json: downloads.%s size is not a positive number" % p)
    ed = doc["editor"]
    if ed is not None:
        if not isinstance(ed, dict) or set(ed) != {"version", "page"}:
            raise Fail("update.json: editor needs exactly version and page, or null")
        version_tuple(ed["version"])
        if ed["page"] != "https://github.com/%s/releases/tag/v%s" % (EDITOR_REPO, ed["version"]):
            raise Fail("update.json: editor page is not the release page of Bosman Editor %s" % ed["version"])
    return doc


def check_appcast(content, doc):
    """appcast.xml, after its signature passed: one item, the version and the Mac download of update.json."""
    try:
        root = ET.fromstring(content)
    except ET.ParseError as e:
        raise Fail("appcast.xml is not XML: %s" % e)
    items = root.findall("./channel/item")
    if root.tag != "rss" or len(items) != 1:
        raise Fail("appcast.xml: needs one rss channel with one item")
    item, g = items[0], doc["game"]
    for tag in ("version", "shortVersionString"):
        if item.findtext("{%s}%s" % (SPARKLE_NS, tag)) != g["version"]:
            raise Fail("appcast.xml: sparkle:%s is not %s" % (tag, g["version"]))
    enc = item.findall("enclosure")
    mac = g["downloads"]["mac"]
    if len(enc) != 1 or enc[0].get("url") != mac["url"] or enc[0].get("length") != str(mac["size"]):
        raise Fail("appcast.xml: the enclosure is not the Mac download of update.json")
    sig = enc[0].get("{%s}edSignature" % SPARKLE_NS) or ""
    if not SIG_RE.match(sig):
        raise Fail("appcast.xml: the enclosure has no sparkle:edSignature")
    return sig


def check_folder(folder, verifier, files_dir=None, online=False):
    for f in FILES:
        if not os.path.isfile(os.path.join(folder, f)):
            raise Fail("%s is missing" % f)
    j, s, a = (os.path.join(folder, f) for f in FILES)
    verifier.file(j, s)
    verifier.feed(a)
    doc = check_update_json(open(j, "rb").read())
    raw = open(a, "rb").read()
    content = raw[:raw.rindex(b"<!-- sparkle-signatures:")]
    dmg_sig = check_appcast(content, doc)
    if files_dir:
        for p in PLATFORMS:
            e = doc["game"]["downloads"][p]
            path = os.path.join(files_dir, e["name"])
            if not os.path.isfile(path):
                raise Fail("%s is not in %s" % (e["name"], files_dir))
            if os.path.getsize(path) != e["size"] or sha256(path) != e["sha256"]:
                raise Fail("%s: size or SHA-256 differs from update.json" % e["name"])
        verifier.detached(os.path.join(files_dir, doc["game"]["downloads"]["mac"]["name"]), dmg_sig)
    if online:
        for p in PLATFORMS:
            e = doc["game"]["downloads"][p]
            req = urllib.request.Request(e["url"], method="HEAD")
            try:
                with urllib.request.urlopen(req, timeout=30) as r:
                    size = int(r.headers.get("Content-Length", "-1"))
                    if r.status != 200 or size != e["size"]:
                        raise Fail("%s: status %d, size %d, expected 200 and %d" % (e["url"], r.status, size, e["size"]))
            except OSError as ex:
                raise Fail("%s: %s" % (e["url"], ex))
    return doc


def read_signed_existing(site, verifier, replace_unverified=False):
    """The update.json already in the site, only when its signature is good. With replace_unverified, a file that
    fails (signed with an old key after a key change) counts as absent."""
    j = os.path.join(site, "update.json")
    if not os.path.exists(j):
        return None
    try:
        verifier.file(j, j + ".sig")
        return check_update_json(open(j, "rb").read())
    except Fail as ex:
        if replace_unverified:
            print("update_files: WARNING: ignoring %s (%s)" % (j, ex), file=sys.stderr)
            return None
        raise Fail("%s; after a change of the update key give --replace-unverified" % ex)


def read_live(url, verifier):
    """The update.json on the live site, only when its signature is good. None when the site has none yet."""
    tmp = tempfile.mkdtemp(prefix="update-live-")
    try:
        base = url.rstrip("/") + "/"
        for f in ("update.json", "update.json.sig"):
            try:
                with urllib.request.urlopen(base + f, timeout=30) as r, open(os.path.join(tmp, f), "wb") as out:
                    out.write(r.read(4 << 20))
            except urllib.error.HTTPError as ex:
                if ex.code == 404 and f == "update.json":
                    return None
                raise Fail("%s%s: %s" % (base, f, ex))
            except OSError as ex:
                raise Fail("%s%s: %s" % (base, f, ex))
        return read_signed_existing(tmp, verifier)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def read_sums(path):
    """A SHA256SUMS file of the release (make_release.sh): name to SHA-256."""
    sums = {}
    for line in open(path, encoding="utf-8"):
        m = re.match(r"^([0-9a-f]{64}) [ *]?(\S+)$", line.strip())
        if m:
            sums[m.group(2)] = m.group(1)
    return sums


def install(tmp, site):
    """Moves the checked files into the site: appcast.xml first, update.json and its .sig last."""
    for f in ("appcast.xml", "update.json.sig", "update.json"):
        if os.path.exists(os.path.join(tmp, f)):
            os.replace(os.path.join(tmp, f), os.path.join(site, f))


def cmd_write(args):
    version_tuple(args.version)
    verifier, signer = Verifier(args), Signer(args)
    site = os.path.abspath(args.site)
    os.makedirs(site, exist_ok=True)
    old = read_signed_existing(site, verifier, args.replace_unverified)
    live = read_live(args.live, verifier) if args.live else None
    for name, doc in (("the site", old), ("the live site", live)):
        if doc and version_tuple(doc["game"]["version"]) > version_tuple(args.version):
            raise Fail("%s already offers %s, newer than %s (no downgrade, Q665)" % (name, doc["game"]["version"],
                                                                                       args.version))
    if bool(args.editor_version) != bool(args.editor_page):
        raise Fail("give --editor-version and --editor-page together")
    # The newest editor entry of the local and the live file: a Bosman Editor release may be live only.
    editors = [d["editor"] for d in (old, live) if d and d["editor"]]
    editor = max(editors, key=lambda e: version_tuple(e["version"])) if editors else None
    if args.editor_version:
        if editor and version_tuple(editor["version"]) > version_tuple(args.editor_version):
            raise Fail("update.json already names Bosman Editor %s, newer than %s" % (editor["version"],
                                                                                       args.editor_version))
        editor = {"version": args.editor_version, "page": args.editor_page}
    summary, changes = read_notes(args.notes)
    out_dir = os.path.dirname(os.path.abspath(args.mac))
    if any(os.path.dirname(os.path.abspath(getattr(args, p))) != out_dir for p in PLATFORMS):
        raise Fail("the three downloads must be in one folder (build/release-<version>)")
    downloads = {}
    for p in PLATFORMS:
        path = getattr(args, p)
        name = os.path.basename(path)
        downloads[p] = {"name": name, "url": download_url(args.version, name), "sha256": sha256(path),
                        "size": os.path.getsize(path)}
    if args.release_sums:
        # The SHA256SUMS of the live release: the signed file must name the bytes that GitHub serves.
        sums = read_sums(args.release_sums)
        for p in PLATFORMS:
            if sums.get(downloads[p]["name"]) != downloads[p]["sha256"]:
                raise Fail("%s differs from the SHA256SUMS of the release" % downloads[p]["name"])
    game = {"version": args.version, "date": args.date or datetime.date.today().isoformat(), "summary": summary,
            "changes": changes, "release_page": release_page(args.version), "downloads": downloads}
    doc = {"schema": 1, "game": game, "editor": editor}
    tmp = tempfile.mkdtemp(prefix=".update-new-", dir=site)
    try:
        j = os.path.join(tmp, "update.json")
        with open(j, "wb") as f:
            f.write(update_json_bytes(doc))
        check_update_json(open(j, "rb").read())
        sig = signer.sign_file(j)
        with open(j + ".sig", "w") as f:
            f.write(sig + "\n")
        a = os.path.join(tmp, "appcast.xml")
        with open(a, "wb") as f:
            f.write(appcast_bytes(game, signer.sign_file(args.mac)))
        signer.sign_feed(a)
        check_folder(tmp, verifier, files_dir=out_dir)
        install(tmp, site)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("update_files: wrote and checked update.json, update.json.sig and appcast.xml for %s in %s"
          % (args.version, site))


def cmd_editor(args):
    version_tuple(args.version)
    verifier, signer = Verifier(args), Signer(args)
    site = os.path.abspath(args.site)
    old = read_signed_existing(site, verifier)
    if not old:
        raise Fail("%s has no update.json: a game release writes it first" % site)
    if old["editor"] and version_tuple(old["editor"]["version"]) > version_tuple(args.version):
        raise Fail("update.json already names Bosman Editor %s, newer than %s" % (old["editor"]["version"],
                                                                                   args.version))
    old["editor"] = {"version": args.version, "page": args.page}
    tmp = tempfile.mkdtemp(prefix=".update-new-", dir=site)
    try:
        j = os.path.join(tmp, "update.json")
        with open(j, "wb") as f:
            f.write(update_json_bytes(old))
        check_update_json(open(j, "rb").read())
        with open(j + ".sig", "w") as f:
            f.write(signer.sign_file(j) + "\n")
        shutil.copy2(os.path.join(site, "appcast.xml"), os.path.join(tmp, "appcast.xml"))
        check_folder(tmp, verifier)
        os.unlink(os.path.join(tmp, "appcast.xml"))
        install(tmp, site)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("update_files: update.json names Bosman Editor %s, signed and checked" % args.version)


def cmd_check(args):
    verifier = Verifier(args)
    if re.match(r"^https://", args.site):
        tmp = tempfile.mkdtemp(prefix="update-check-")
        try:
            base = args.site.rstrip("/") + "/"
            for f in FILES:
                with urllib.request.urlopen(base + f, timeout=30) as r, open(os.path.join(tmp, f), "wb") as out:
                    out.write(r.read(4 << 20))
            doc = check_folder(tmp, verifier, args.files, args.online)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    else:
        doc = check_folder(args.site, verifier, args.files, args.online)
    print("update_files: %s passes: game %s, editor %s" % (args.site, doc["game"]["version"],
                                                              doc["editor"]["version"] if doc["editor"] else "none"))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)

    def common(p, signing):
        p.add_argument("--site", required=True)
        p.add_argument("--verify-tool", default=os.path.join(REPO, "build", "update_sig_tool"))
        p.add_argument("--public-key")
        if signing:
            p.add_argument("--sign-update")
            p.add_argument("--ed-key-file")

    w = sub.add_parser("write")
    common(w, True)
    w.add_argument("--version", required=True)
    w.add_argument("--date")
    w.add_argument("--notes", required=True)
    for p in PLATFORMS:
        w.add_argument("--" + p, required=True)
    w.add_argument("--editor-version")
    w.add_argument("--editor-page")
    w.add_argument("--live", help="the live site, e.g. " + SITE_URL + ": no downgrade, and keep its editor entry")
    w.add_argument("--release-sums", help="the SHA256SUMS of the live release")
    w.add_argument("--replace-unverified", action="store_true",
                   help="treat an update.json in --site that fails the check as absent (after a key change)")
    e = sub.add_parser("editor")
    common(e, True)
    e.add_argument("--version", required=True)
    e.add_argument("--page", required=True)
    c = sub.add_parser("check")
    common(c, False)
    c.add_argument("--files")
    c.add_argument("--online", action="store_true")
    args = ap.parse_args()
    try:
        {"write": cmd_write, "editor": cmd_editor, "check": cmd_check}[args.cmd](args)
    except Fail as ex:
        print("update_files: FAILED: %s" % ex, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
