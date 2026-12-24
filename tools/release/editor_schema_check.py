#!/usr/bin/env python3
"""Release step: runs the schema tests of Bosman Editor on the schema.json that the release ships.

Usage:
    python3 -I tools/release/editor_schema_check.py --schema <schema.json> --work <folder>
        [--editor <folder>] [--save <save>] [--skip]

The Bosman Editor folder is --editor, else $BOSMAN_EDITOR_DIR, else DEFAULT_EDITOR below. The script
builds the command line program of Bosman Editor out of source into --work (the folder of Bosman Editor stays unchanged), lists
Bosman Editor's ctest tests and runs each test that reads Bosman Editor's own copy of the schema (tests/data/schema-v1.json)
with the given schema in its place. A test with another schema file as argument keeps it: it tests old game releases. A skipped test (no save) counts as passed.
--save (default: $BOSMAN_EDITOR_TEST_SAVE, else the test save in test-fixtures, when it exists) gives the tests of a
save their file.

Exit code 0 when every test passes. Exit 1 when a test fails. Exit 2 when the step cannot run: no folder of Bosman Editor, no
schema, or a build that fails. --skip, or BOSMAN_EDITOR_SKIP=1, skips the step with a warning, whatever the folder holds.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys

DEFAULT_EDITOR = "/Users/max/Projects/cm0102/bosman-editor"
DEFAULT_SAVE = "/Users/max/Projects/cm0102/test-fixtures/schema-cp-2008.sav"
OWN_SCHEMA = os.path.join("tests", "data", "schema-v1.json")
TEST_SECONDS = 600


def run(cmd, **kw):
    return subprocess.run(cmd, stdin=subprocess.DEVNULL, **kw)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--schema", required=True)
    ap.add_argument("--work", required=True)
    ap.add_argument("--editor", default=os.environ.get("BOSMAN_EDITOR_DIR") or DEFAULT_EDITOR)
    ap.add_argument("--save", default=os.environ.get("BOSMAN_EDITOR_TEST_SAVE") or DEFAULT_SAVE)
    ap.add_argument("--skip", action="store_true")
    a = ap.parse_args()

    if a.skip or os.environ.get("BOSMAN_EDITOR_SKIP") == "1":
        print("editor_schema_check: WARNING: the Bosman Editor tests are skipped (--skip or BOSMAN_EDITOR_SKIP=1). "
              "The release was not checked against Bosman Editor.", file=sys.stderr)
        return 0
    if not os.path.isfile(a.schema):
        print(f"editor_schema_check: no schema file {a.schema}.", file=sys.stderr)
        return 2
    if not os.path.isfile(os.path.join(a.editor, "CMakeLists.txt")):
        print(f"editor_schema_check: no editor folder at {a.editor}. Give --editor (make_release.sh: --editor-dir) or set BOSMAN_EDITOR_DIR. "
              "To release without the Bosman Editor tests, give --skip (make_release.sh: --skip-editor-tests) or set BOSMAN_EDITOR_SKIP=1. Stopped.",
              file=sys.stderr)
        return 2
    schema = os.path.abspath(a.schema)
    work = os.path.abspath(a.work)
    os.makedirs(work, exist_ok=True)

    # A work folder made from another editor folder: start again, or cmake refuses the new source.
    cache = os.path.join(work, "CMakeCache.txt")
    if os.path.isfile(cache):
        home = [l.split("=", 1)[1].strip() for l in open(cache, encoding="utf-8", errors="replace")
                if l.startswith("CMAKE_HOME_DIRECTORY:")]
        if home and os.path.realpath(home[0]) != os.path.realpath(a.editor):
            shutil.rmtree(work)
            os.makedirs(work)
    conf = ["cmake", "-S", a.editor, "-B", work, "-DBOSMAN_UI=OFF", "-DCMAKE_BUILD_TYPE=Release"]
    if os.path.isfile(a.save):
        conf.append("-DBOSMAN_TEST_SAVE=" + os.path.abspath(a.save))
    for step in (conf, ["cmake", "--build", work, "-j4", "--target", "bosman-editor-cli"]):
        r = run(step, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if r.returncode != 0:
            print(r.stdout[-3000:], file=sys.stderr)
            print(f"editor_schema_check: the Bosman Editor build failed ({' '.join(step[:2])}, above).", file=sys.stderr)
            return 2

    r = run(["ctest", "--test-dir", work, "--show-only=json-v1"], stdout=subprocess.PIPE, text=True)
    if r.returncode != 0:
        print("editor_schema_check: ctest cannot list the Bosman Editor tests.", file=sys.stderr)
        return 2
    tests = json.loads(r.stdout)["tests"]
    own = os.path.normpath(os.path.join(a.editor, OWN_SCHEMA))
    picked = []
    for t in tests:
        cmd = t.get("command") or []
        schemas = [c for c in cmd if os.path.basename(c).startswith("schema-") and c.endswith(".json")]
        # A test with a second schema file (the edit test) uses its own copy as the schema of an old game: it stays unchanged.
        if len(schemas) == 1 and os.path.normpath(schemas[0]) == own:
            bad = [p["name"] for p in t.get("properties", [])
                   if p["name"] in ("WILL_FAIL", "PASS_REGULAR_EXPRESSION", "FAIL_REGULAR_EXPRESSION", "ENVIRONMENT", "DISABLED")]
            if bad:
                print(f"editor_schema_check: test {t['name']} has the property {bad[0]}, which this step does not apply. "
                      "Stopped.", file=sys.stderr)
                return 2
            skip = next((p["value"] for p in t.get("properties", []) if p["name"] == "SKIP_RETURN_CODE"), None)
            picked.append((t["name"], skip, [schema if os.path.normpath(c) == own else c for c in cmd]))
    if not picked:
        print(f"editor_schema_check: no editor test reads {OWN_SCHEMA}. The step cannot check the schema. Stopped.",
              file=sys.stderr)
        return 2

    failed, skipped = [], []
    for name, skip, cmd in picked:
        print(f"editor_schema_check: test {name}")
        try:
            r = run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=TEST_SECONDS, cwd=work)
            ok, out = r.returncode in (0, skip), r.stdout
            if ok and r.returncode != 0:
                skipped.append(name)
        except subprocess.TimeoutExpired as e:
            ok, out = False, f"timeout after {TEST_SECONDS} s\n{e.stdout or ''}"
        if not ok:
            failed.append(name)
            print(out[-3000:], file=sys.stderr)
    if failed:
        print(f"editor_schema_check: {len(failed)} editor test(s) fail on {schema}: {', '.join(failed)}.", file=sys.stderr)
        return 1
    ran = [n for n, _, _ in picked if n not in skipped]
    print(f"editor_schema_check: {len(ran)} Bosman Editor tests pass on {schema}: {', '.join(ran)}")
    if skipped:
        print(f"editor_schema_check: skipped by the test itself (exit 77, for example no file given): {', '.join(skipped)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
