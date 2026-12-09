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
ids and parts at the end of a list; only the top level, save, records, tables, types and sectioned_parts gain keys,
and a table gains only its database or save key. Free text may change: the keys "note", "about" and "*_note". Each
save part and table id belongs to one table. A changed or removed promise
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


import fnmatch

# Lists that may gain items at their end, by path: the parts of a table and the table ids. Rows keep their numbers
# when a part comes after the last one.
GROWING = ("schema.tables.*.save.parts", "schema.tables.*.database.table_ids", "schema.database.table_ids")
# Objects that may gain keys, by path: new records, tables, types, sectioned parts, top-level and save keys, and the
# save or database key of a table whose layout became known. Any other object (a record, a field, a section, a
# sectioned part, the ratings) keeps its keys: a new key there would change how an old app reads what it knows.
GROWING_OBJECTS = ("schema", "schema.records", "schema.tables", "schema.types", "schema.save",
                   "schema.save.sectioned_parts")
TABLE_KEYS = ("note", "database", "save")
# Free text, which may change within a version: the keys "note", "about" and "*_note".


def free_text(key):
    return key in ("note", "about") or key.endswith("_note")


def matches(path, patterns):
    return any(fnmatch.fnmatchcase(path, p) for p in patterns)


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
    """Every part of old is in new, unchanged. Only a GROWING_OBJECTS object may gain keys (a table may gain its
    database or save key); a GROWING list may gain items at its end; free text may change; any other list and each
    value must be equal."""
    if free_text(path.rsplit(".", 1)[-1]) and isinstance(old, str) and isinstance(new, str):
        return
    if matches(path, GROWING) and isinstance(old, list) and isinstance(new, list):
        if new[:len(old)] != old:
            problems.append(f"{path} changed: {json.dumps(old)[:120]} became {json.dumps(new)[:120]}")
    elif isinstance(old, dict) and isinstance(new, dict):
        for k, v in old.items():
            if k not in new:
                problems.append(f"{path}.{k} is missing")
            else:
                contained(v, new[k], f"{path}.{k}", problems)
        table = fnmatch.fnmatchcase(path, "schema.tables.*") and path.count(".") == 2
        for k in new:
            if k not in old and path not in GROWING_OBJECTS and not (table and k in TABLE_KEYS) \
                    and not (free_text(k) and isinstance(new[k], str)):
                problems.append(f"{path}.{k} is new in an object that keeps its keys within a version")
    elif old != new:
        problems.append(f"{path} changed: {json.dumps(old)[:120]} became {json.dumps(new)[:120]}")


def consistent(schema):
    """Rules of any file: each save part belongs to one table or sectioned part, each table id to one table and one
    database entry."""
    problems, owner = [], {}
    for name, t in schema.get("tables", {}).items():
        for part in t.get("save", {}).get("parts", []):
            if part in owner:
                problems.append(f"save part {part} is in {owner[part]} and in table {name}")
            owner[part] = f"table {name}"
    for part in schema.get("save", {}).get("sectioned_parts", {}):
        if part in owner:
            problems.append(f"save part {part} is in {owner[part]} and in the sectioned parts")
        owner[part] = "the sectioned parts"
    # The keys an app knows in a record, a field and a section: a new key there is a new rule, so a new version.
    vocab = {"record": {"size", "fields", "note"},
             "field": {"name", "offset", "size", "type", "count", "target", "note"},
             "section": {"name", "value", "count", "rows", "count_field", "record", "if_field", "if_at_least",
                         "optional", "group", "note"}}
    for name, r in schema.get("records", {}).items():
        for k in set(r) - vocab["record"]:
            problems.append(f"record {name} has the key {k}, which no version knows")
        for f in r.get("fields", []):
            for k in set(f) - vocab["field"]:
                problems.append(f"field {name}.{f.get('name')} has the key {k}, which no version knows")

    def sections(secs, where):
        for sec in secs:
            for k in set(sec) - vocab["section"]:
                problems.append(f"section {where}.{sec.get('name')} has the key {k}, which no version knows")
            sections(sec.get("group", []), f"{where}.{sec.get('name')}")
    for part, d in schema.get("save", {}).get("sectioned_parts", {}).items():
        for k in set(d) - {"note", "sections"}:
            problems.append(f"sectioned part {part} has the key {k}, which no version knows")
        sections(d.get("sections", []), part)
    ids = {}
    for name, t in schema.get("tables", {}).items():
        for tid in t.get("database", {}).get("table_ids", []):
            if tid in ids:
                problems.append(f"table id {tid} is in tables {ids[tid]} and {name}")
            ids[tid] = name
    entries = [e.get("table_id") for e in schema.get("database", {}).get("table_ids", [])]
    for tid in set(entries):
        if entries.count(tid) > 1:
            problems.append(f"table id {tid} has {entries.count(tid)} database entries")
    for e in schema.get("database", {}).get("table_ids", []):
        if ids.get(e.get("table_id")) != e.get("table"):
            problems.append(f"database entry of table id {e.get('table_id')} names table {e.get('table')}, the "
                            f"tables say {ids.get(e.get('table_id'))}")
    return problems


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
    problems = consistent(new)
    for p in problems:
        print(f"FAIL  {p}")
    if problems:
        return 1
    version = new.get("schema_version")
    if not isinstance(version, int) or isinstance(version, bool):
        print(f"FAIL  {path} has no whole schema_version: {version!r}")
        return 1
    if version > max(released) + 1:
        print(f"FAIL  {path} has version {version}; the next version after {max(released)} is {max(released) + 1}")
        return 1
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
