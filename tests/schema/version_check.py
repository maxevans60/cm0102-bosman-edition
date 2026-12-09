#!/usr/bin/env python3
"""The schema file keeps every promise of its version (Bosman Editor slice 1, tools/schema/make_schema.c).

Usage:
    python3 tests/schema/version_check.py [<schema.json>]

An app of schema version n reads every file of version n. tests/schema/released/ holds the schema file of each release
that shipped a new version (schema-v1.json: the file of 0.8.3; until 0.8.3 is published, a change to
packaging/schema.json may copy it there). When the checked file (default packaging/schema.json)
has the version of a released file, everything in the released file must be in it unchanged: each key, each record
with all its fields in order, each table, each table id, each part and each section. That is growth within a version:
new keys (a record, a table, a save part, a sectioned part, the save key of a table whose layout became known), table
ids and parts at the end of a list. Free text may change: the keys "note" and "about". A changed or removed promise
is a break and needs SCHEMA_VERSION + 1 in make_schema.c and a new file in tests/schema/released/ when that version
ships. A version below the highest released one fails. The file holds no null: a table or part whose layout is not
known leaves its key out (make_schema.c VERSION_RULE), so that a later layout is growth. Exit code 0 when the file
keeps its promises, else 1.
"""
import glob
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))


# Lists that may gain items at their end: the parts of a table and the table ids of the database. Rows keep their
# numbers when a part comes after the last one.
GROWING = ("parts", "table_ids")
# Free text, which may change within a version.
FREE_TEXT = ("note", "about")


def nulls(value, path, out):
    """The paths of null values: the rule leaves a key out instead."""
    if value is None:
        out.append(path)
    elif isinstance(value, dict):
        for k, v in value.items():
            nulls(v, f"{path}.{k}", out)
    elif isinstance(value, list):
        for i, v in enumerate(value):
            nulls(v, f"{path}[{i}]", out)


def contained(old, new, path, problems):
    """Every part of old is in new, unchanged. A dict may gain keys; a GROWING list may gain items at its end; any
    other list and each value must be equal."""
    if path.rsplit(".", 1)[-1] in FREE_TEXT and isinstance(old, str) and isinstance(new, str):
        return
    if path.rsplit(".", 1)[-1] in GROWING and isinstance(old, list) and isinstance(new, list):
        if new[:len(old)] != old:
            problems.append(f"{path} changed: {json.dumps(old)[:120]} became {json.dumps(new)[:120]}")
    elif isinstance(old, dict) and isinstance(new, dict):
        for k, v in old.items():
            if k not in new:
                problems.append(f"{path}.{k} is missing")
            else:
                contained(v, new[k], f"{path}.{k}", problems)
    elif old != new:
        problems.append(f"{path} changed: {json.dumps(old)[:120]} became {json.dumps(new)[:120]}")


def main(argv):
    path = argv[1] if len(argv) > 1 else os.path.join(REPO, "packaging", "schema.json")
    new = json.load(open(path))
    released = {}
    for f in glob.glob(os.path.join(HERE, "released", "schema-v*.json")):
        old = json.load(open(f))
        released[old["schema_version"]] = (f, old)
    if not released:
        print("FAIL  no released schema file in tests/schema/released")
        return 1
    found = []
    nulls(new, "schema", found)
    if found:
        for p in found[:10]:
            print(f"FAIL  {p} is null: leave the key out (make_schema.c VERSION_RULE)")
        return 1
    version = new.get("schema_version")
    if version < max(released):
        print(f"FAIL  {path} has version {version}, below the released version {max(released)}")
        return 1
    if version not in released:
        print(f"PASS  {path} is version {version}, which no release has shipped yet")
        return 0
    f, old = released[version]
    problems = []
    contained(old, new, "schema", problems)
    for p in problems[:20]:
        print(f"FAIL  {p}")
    if problems:
        print(f"FAIL  {path} breaks version {version} ({os.path.basename(f)}): raise SCHEMA_VERSION in "
              f"tools/schema/make_schema.c, or keep the released fields")
        return 1
    print(f"PASS  {path} keeps every promise of version {version} ({os.path.basename(f)})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
