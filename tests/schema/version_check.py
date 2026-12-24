#!/usr/bin/env python3
"""The schema file keeps every promise of its version (Bosman Editor slice 1, tools/schema/make_schema.c).

Usage:
    python3 tests/schema/version_check.py [<schema.json>]

An app of schema version n reads every file of version n. tests/schema/released/ holds the schema file of each release
that shipped a new version (schema-v1.json: the file of 0.8.3; until 0.8.3 is published, a change to
packaging/schema.json may copy it there), and the file of each release that grew a version, named
schema-v<version>-<release>.json (a release that ships growth adds its file, so that the growth is a promise too:
schema-v1-0.8.8.json for the named records of slice G1). The checked file must keep the promises of every released
file of its version. When the checked file (default packaging/schema.json)
has the version of a released file, everything in the released file must be in it unchanged: each key, each record
with all its fields in order, each table, each table id, each part and each section. That is growth within a version:
new keys (a record, a table, a save part, a sectioned part, the save key of a table whose layout became known), table
ids and parts at the end of a list, a named record at the end of a list of named_records, an entry at the end of
database_formats, an entry at the end of a table's list in needed_names; only the top level, save, records, tables,
types, sectioned_parts, walked_parts (slice GE4), named_records, text_files, player_setup.cfg and its line_types, needed_names, its tables and
its reasons gain keys (and its injury lists gain items), and a table gains only its database or save key. Free text may change: the keys "note", "about" and "*_note". Each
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
GROWING = ("schema.tables.*.save.parts", "schema.tables.*.database.table_ids", "schema.database.table_ids",
           "schema.named_records.*",
           "schema.text_files.player_setup.cfg.injuries", "schema.text_files.player_setup.cfg.injury_aliases")
# Objects that may gain keys, by path: new records, tables, types, sectioned parts, top-level and save keys, and the
# save or database key of a table whose layout became known. Any other object (a record, a field, a section, a
# sectioned part, the ratings) keeps its keys: a new key there would change how an old app reads what it knows.
GROWING_OBJECTS = ("schema", "schema.records", "schema.tables", "schema.types", "schema.save",
                   "schema.save.sectioned_parts", "schema.save.walked_parts", "schema.named_records",
                   "schema.text_files",
                   "schema.text_files.player_setup.cfg", "schema.text_files.player_setup.cfg.line_types")
# text_files (editor slice G2): a text file of a database, its line types and its injury names may grow. A line type
# and a field of a line keep their keys (consistent below). The paths are exact: fnmatch's * would also match the
# objects inside.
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


def named(schema):
    """named_records (make_schema.c, slice G1): each named record is a record of the size of its record, its fields
    cover it once in order with unique names, each field's size is its type's size times its count and a link names a
    table, every field of the record whose name does not start with unknown_ is in it unchanged (a note may be added),
    and every other field lies inside an unknown_ field of it. A later named record of a list keeps every field of
    the one before that is not unknown_, unchanged. So an app that reads a table with the last named record reads
    the same bytes with more names, and a name once shipped keeps its bytes."""
    problems, records = [], schema.get("records", {})
    nr = schema.get("named_records", {})
    if not isinstance(nr, dict):
        return ["named_records is not an object"]
    for base, names in nr.items():
        if base not in records:
            problems.append(f"named_records names {base}, which is not a record")
            continue
        if not isinstance(names, list) or not names:
            problems.append(f"named_records.{base} is not a list of records")
            continue
        r = records[base]
        known = {f["name"]: f for f in r["fields"] if not f["name"].startswith("unknown_")}
        unknown = [(f["offset"], f["offset"] + f["size"]) for f in r["fields"] if f["name"].startswith("unknown_")]
        before = {}
        for name in names:
            n = records.get(name)
            if n is None:
                problems.append(f"named_records.{base} lists {name}, which is not a record")
                continue
            if n.get("size") != r.get("size"):
                problems.append(f"record {name} has size {n.get('size')}, its record {base} {r.get('size')}")
            end, seen = 0, set()
            for f in n.get("fields", []):
                if f["offset"] != end:
                    problems.append(f"record {name}: field {f['name']} at {f['offset']}, expected {end}")
                    break
                end += f["size"]
                if f["name"] in seen:
                    problems.append(f"record {name}: two fields named {f['name']}")
                seen.add(f["name"])
                size = schema.get("types", {}).get(f.get("type"), {}).get("size")
                if size is None or (f["type"] != "text" and f["size"] != size * f.get("count", 0)):
                    problems.append(f"record {name}: field {f['name']} has size {f['size']} for {f.get('count')} "
                                    f"of type {f.get('type')}")
                if f.get("type") == "link" and f.get("target") not in schema.get("tables", {}):
                    problems.append(f"record {name}: link {f['name']} names no table ({f.get('target')})")
                if f["name"] in known:
                    a = {k: v for k, v in known[f["name"]].items() if k != "note"}
                    b = {k: v for k, v in f.items() if k != "note"}
                    if a != b:
                        problems.append(f"record {name}: field {f['name']} differs from the field of {base}")
                elif not any(lo <= f["offset"] and f["offset"] + f["size"] <= hi for lo, hi in unknown):
                    problems.append(f"record {name}: field {f['name']} is not inside an unknown field of {base}")
            if end != n.get("size"):
                problems.append(f"record {name}: the fields cover {end} of {n.get('size')} bytes")
            for k in known:
                if k not in seen:
                    problems.append(f"record {name} lacks the field {k} of {base}")
            now = {f["name"]: {k: v for k, v in f.items() if k != "note"} for f in n.get("fields", [])}
            for k, f in before.items():
                if now.get(k) != f:
                    problems.append(f"record {name} changes or drops the field {k} of the named record before it")
            before = {k: v for k, v in now.items() if not k.startswith("unknown_")}
    return problems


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
    problems += named(schema)
    setup = schema.get("text_files", {}).get("player_setup.cfg", {})
    line_fields = {"name", "kind", "bytes_compared", "optional", "note"}
    for f in setup.get("person_fields", []):
        for k in set(f) - line_fields:
            problems.append(f"person field {f.get('name')} has the key {k}, which no version knows")
    for name, t in setup.get("line_types", {}).items():
        for k in set(t) - {"mask", "applied", "fields", "note"}:
            problems.append(f"line type {name} has the key {k}, which no version knows")
        for f in t.get("fields", []):
            for k in set(f) - line_fields:
                problems.append(f"field {name}.{f.get('name')} has the key {k}, which no version knows")
        if t.get("applied") not in ("start", "before_start", "national_teams", "front_end", "never"):
            problems.append(f"line type {name} has the applied value {t.get('applied')}, which no version knows")
    for f in setup.get("person_fields", []) + [f for t in setup.get("line_types", {}).values()
                                               for f in t.get("fields", [])]:
        if f.get("kind") not in ("text", "club", "number", "day_month_year"):
            problems.append(f"field {f.get('name')} has the kind {f.get('kind')}, which no version knows")
    for key in ("injuries", "injury_aliases"):
        for e in setup.get(key, []):
            for k in set(e) - {"name", "bytes_compared", "id"}:
                problems.append(f"{key} item {e.get('name')} has the key {k}, which no version knows")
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
    problems += database_formats(schema, ids)
    problems += needed_names(schema)
    return problems


# database_formats (editor slice G7, make_schema.c put_database_formats): a second record form of a table id, for a
# format that database.table_ids does not list for it (staff in format 2, the Update Team databases). The list grows
# at its end; an entry keeps its keys.
GROWING += ("schema.database_formats",)


def database_formats(schema, ids):
    """Each entry has the keys table_id, table, format and record, and may have a note (free text); its table id has
    a database entry and
    belongs to its table; its format is a whole number that the database entry does not list (else two records
    would claim the same bytes) and no other entry of the list repeats; its record is a record. The record may
    differ from the database entry's record in size and links: the 110-byte staff record links the preferences
    table, the 157-byte staff_file record holds the preferences inline."""
    problems, seen = [], set()
    entries = {e.get("table_id"): e for e in schema.get("database", {}).get("table_ids", [])}
    formats = schema.get("database_formats", [])
    if not isinstance(formats, list):
        return ["database_formats is not a list"]
    for e in formats:
        if not isinstance(e, dict) or not {"table_id", "table", "format", "record"} <= set(e) <= \
                {"table_id", "table", "format", "record", "note"}:
            problems.append(f"database_formats entry {e} does not have the keys table_id, table, format, record "
                            f"(and at most a note)")
            continue
        tid, fmt = e["table_id"], e["format"]
        if tid not in entries:
            problems.append(f"database_formats: table id {tid} has no entry in database.table_ids")
        elif fmt in entries[tid].get("formats", []):
            problems.append(f"database_formats: table id {tid} format {fmt} is listed in database.table_ids too")
        if ids.get(tid) != e["table"]:
            problems.append(f"database_formats: table id {tid} names table {e['table']}, the tables say "
                            f"{ids.get(tid)}")
        if not isinstance(fmt, int) or isinstance(fmt, bool):
            problems.append(f"database_formats: table id {tid} has the format {fmt!r}")
        if e["record"] not in schema.get("records", {}):
            problems.append(f"database_formats: table id {tid} names record {e['record']}, which is not a record")
        if (tid, fmt) in seen:
            problems.append(f"database_formats: table id {tid} format {fmt} is listed twice")
        seen.add((tid, fmt))
    return problems


# needed_names (editor slice G8, make_schema.c put_needed_names): for a table, the key ids of the game that need a row
# of one of their names. A table's list grows at its end, a table or a reason may be added; an entry keeps its keys.
GROWING += ("schema.needed_names.tables.*",)
GROWING_OBJECTS += ("schema.needed_names", "schema.needed_names.tables", "schema.needed_names.reasons")


def needed_names(schema):
    """needed_names has a hash text, reasons (text by name) and tables: each table of it is a table of the schema,
    and each entry has exactly the keys key, names and why; its key ("0x" hex) is in no other entry; names is a list
    of at least one hash of 16 lowercase hex digits; why is a list of at least one reason of reasons."""
    nn = schema.get("needed_names")
    if nn is None:
        return []
    if not isinstance(nn, dict) or not isinstance(nn.get("tables"), dict) or not isinstance(nn.get("reasons"), dict) \
            or not isinstance(nn.get("hash"), str):
        return ["needed_names needs the keys hash (text), reasons and tables (objects)"]
    problems, keys = [], set()
    for table, entries in nn["tables"].items():
        if table not in schema.get("tables", {}):
            problems.append(f"needed_names lists table {table}, which is not a table")
        if not isinstance(entries, list):
            problems.append(f"needed_names.tables.{table} is not a list")
            continue
        for e in entries:
            if not isinstance(e, dict) or set(e) != {"key", "names", "why"}:
                problems.append(f"needed_names.tables.{table}: entry {e} does not have exactly key, names and why")
                continue
            key = e["key"]
            if not isinstance(key, str) or not key.startswith("0x") or key in keys:
                problems.append(f"needed_names.tables.{table}: key {key!r} is not hex or is listed twice")
            keys.add(key)
            names = e["names"]
            if not isinstance(names, list) or not names or len(set(names)) != len(names) or not all(
                    isinstance(n, str) and len(n) == 16 and all(c in "0123456789abcdef" for c in n) for n in names):
                problems.append(f"needed_names.tables.{table}: key {key} has names {names!r}")
            why = e["why"]
            if not isinstance(why, list) or not why or not all(w in nn["reasons"] for w in why):
                problems.append(f"needed_names.tables.{table}: key {key} has the reasons {why!r}")
    return problems


def main(argv):
    path = argv[1] if len(argv) > 1 else os.path.join(REPO, "packaging", "schema.json")
    new = json.load(open(path))
    released = {}
    for f in sorted(glob.glob(os.path.join(HERE, "released", "schema-v*.json"))):
        old = json.load(open(f))
        released.setdefault(old["schema_version"], []).append((f, old))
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
    for f, old in released[version]:
        problems = []
        contained(old, new, "schema", problems)
        for p in problems[:20]:
            print(f"FAIL  {p}")
        if problems:
            print(f"FAIL  {path} breaks version {version} ({os.path.basename(f)}): raise SCHEMA_VERSION in "
                  f"tools/schema/make_schema.c, or keep the released fields")
            return 1
    names = ", ".join(os.path.basename(f) for f, _ in released[version])
    print(f"PASS  {path} keeps every promise of version {version} ({names})")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
