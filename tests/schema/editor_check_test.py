#!/usr/bin/env python3
"""Test of the release step that runs the editor tests on the schema file (tools/release/editor_schema_check.py,
make_release.sh --check-editor, Q652). It uses a small made-up editor folder, so it needs no real editor.

Usage: python3 -I tests/schema/editor_check_test.py
The made-up editor has a tool target and one test that reads its own schema copy (tests/data/schema-v1.json), like the
real editor. The test fails when the schema it is given has no "tables" key. Checks: the real schema passes, a planted
schema stops the release step, a missing editor folder stops it, the skip switches pass it with a warning.
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RELEASE = os.path.join(REPO, "tools", "release", "make_release.sh")
failures = []


def check(name, ok, detail=""):
    print(("ok    " if ok else "FAIL  ") + name + ("" if ok else f": {detail}"))
    if not ok:
        failures.append(name)


def make_editor(folder):
    os.makedirs(os.path.join(folder, "tests", "data"))
    with open(os.path.join(folder, "tests", "data", "schema-v1.json"), "w") as f:
        json.dump({"tables": {}}, f)
    with open(os.path.join(folder, "tests", "schema_test.py"), "w") as f:
        f.write("import json, sys\nsys.exit(0 if 'tables' in json.load(open(sys.argv[1])) else 1)\n")
    with open(os.path.join(folder, "CMakeLists.txt"), "w") as f:
        f.write('cmake_minimum_required(VERSION 3.16)\nproject(fake NONE)\nenable_testing()\n'
                'add_custom_target(bosman-editor-cli)\n'
                'add_test(NAME schema_read COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tests/schema_test.py '
                '${CMAKE_SOURCE_DIR}/tests/data/schema-v1.json)\n')


WORK = None


def step(args, env_extra=None):
    env = dict(os.environ)
    env.pop("BOSMAN_EDITOR_SKIP", None)
    env.pop("BOSMAN_EDITOR_DIR", None)
    env.update(env_extra or {})
    r = subprocess.run(["bash", RELEASE, "--check-editor", "--editor-work", WORK] + args, capture_output=True, text=True, env=env, timeout=300)
    return r.returncode, r.stdout + r.stderr


def main():
    global WORK
    tmp = tempfile.mkdtemp(prefix="editor-check-")
    WORK = os.path.join(tmp, "work")
    try:
        editor = os.path.join(tmp, "editor")
        make_editor(editor)
        good = os.path.join(tmp, "good.json")
        planted = os.path.join(tmp, "planted.json")
        shutil.copy(os.path.join(REPO, "packaging", "schema.json"), good)
        json.dump({"version": 1, "records": []}, open(planted, "w"))

        rc, out = step(["--editor-dir", editor, "--schema", good])
        check("the shipped schema passes the editor test", rc == 0 and "schema_read" in out, out[-400:])
        rc, out = step(["--editor-dir", editor, "--schema", planted])
        check("a planted schema stops the step with exit 1", rc == 1 and "schema_read" in out, f"{rc} {out[-400:]}")
        rc, out = step(["--editor-dir", os.path.join(tmp, "none"), "--schema", good])
        check("a missing editor folder stops the step with exit 2 and a message",
              rc == 2 and "no editor folder" in out and "--skip-editor-tests" in out, f"{rc} {out[-400:]}")
        rc, out = step(["--editor-dir", os.path.join(tmp, "none"), "--schema", good, "--skip-editor-tests"])
        check("--skip-editor-tests passes a missing folder with a warning", rc == 0 and "WARNING" in out, f"{rc} {out}")
        rc, out = step(["--editor-dir", os.path.join(tmp, "none"), "--schema", good], {"BOSMAN_EDITOR_SKIP": "1"})
        check("BOSMAN_EDITOR_SKIP=1 passes a missing folder with a warning", rc == 0 and "WARNING" in out, f"{rc} {out}")
        rc, out = step(["--schema", planted], {"BOSMAN_EDITOR_DIR": editor})
        check("BOSMAN_EDITOR_DIR names the folder", rc == 1, f"{rc} {out[-300:]}")
        # Skip code 77 passes and is named. A test with two schema files keeps its own. A failing test with an old-game
        # schema is not run with the new one. No test that reads the schema: exit 2.
        with open(os.path.join(editor, "tests", "skipper.py"), "w") as f:
            f.write("import sys\nsys.exit(77)\n")
        with open(os.path.join(editor, "tests", "old_game.py"), "w") as f:
            f.write("import sys\nsys.exit(1)\n")
        with open(os.path.join(editor, "CMakeLists.txt"), "a") as f:
            f.write('add_test(NAME skipper COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tests/skipper.py '
                    '${CMAKE_SOURCE_DIR}/tests/data/schema-v1.json)\n'
                    'set_tests_properties(skipper PROPERTIES SKIP_RETURN_CODE 77)\n'
                    'add_test(NAME old_game COMMAND python3 -I ${CMAKE_SOURCE_DIR}/tests/old_game.py '
                    '${CMAKE_SOURCE_DIR}/tests/data/schema-old.json ${CMAKE_SOURCE_DIR}/tests/data/schema-v1.json)\n')
        rc, out = step(["--editor-dir", editor, "--schema", good])
        check("a skipped test passes and is named, a test with two schema files is left alone",
              rc == 0 and "skipped by the test itself (exit 77, for example no file given): skipper" in out and "old_game" not in out.split("pass on")[1].split("\n")[0],
              f"{rc} {out[-400:]}")
        bare = os.path.join(tmp, "bare")
        os.makedirs(os.path.join(bare, "tests", "data"))
        open(os.path.join(bare, "CMakeLists.txt"), "w").write(
            "cmake_minimum_required(VERSION 3.16)\nproject(fake NONE)\nenable_testing()\nadd_custom_target(bosman-editor-cli)\n")
        rc, out = step(["--editor-dir", bare, "--schema", good])
        check("an editor with no test that reads the schema stops the step with exit 2", rc == 2, f"{rc} {out[-300:]}")
        # The release script itself runs the step: the call sits before the schema file is copied into the downloads.
        text = open(RELEASE).read()
        call = text.find('editor_schema_check "$REPO/packaging/schema.json"')
        check("make_release.sh runs the step before it stages schema.json",
              0 < call < text.find('cp "$REPO/packaging/schema.json" "$STAGE/schema.json"'))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print(f"{len(failures)} failures" if failures else "all ok")
    return 1 if failures else 0


sys.exit(main())
