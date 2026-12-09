#!/usr/bin/env python3
"""Reads database folders through the schema file and compares them with the hand port's loader (Bosman Editor slice 1).

Usage:
    python3 tests/schema/database_check.py <make_schema> <data folder>... [--schema <schema.json>]

For each data folder (a Data folder with index.dat), the script reads index.dat with the index layout of the schema,
then each entry's records with the record of its table id, and compares every field with the tables that the hand
port's loader reads (make_schema --dump-database: database_read of src/cm3/database.c, before the id pass, so a link
holds the value of the file). The hand port's loader is checked against the original by the differential test
(tests/diff). Both sides use the record tables of database.c, so for a table other than staff the field compare
proves the index, the offsets of the entries and the record counts, not the layout itself; the differential test and
the save check prove that. The staff file form has its own table, which the compare checks against the loader's
conversion to the 110-byte record. The checks:
    - every table id of index.dat that has records is in the schema, once, with the entry's format listed
    - each record field equals the loader's field of the same name; for the staff file form, preferences_clubs and
      preferences_staff equal the clubs and staff of the preferences row of the same number. unknown_95 is not read
      by the loader. The club reader gives reputation 0 the value 1 (0x54dc35): that difference is allowed.
    - the rows of a table with two table ids follow one another in the loader's array (the national clubs after the
      clubs, and so on)
Exit code 0 when all pass, 1 on a difference, 77 (skip) when no data folder exists.
"""
import json
import os
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
SKIP = 77


def fields_of(layout):
    return layout["fields"]


def read_struct(layout, data, at):
    out = {}
    for f in fields_of(layout):
        raw = data[at + f["offset"]:at + f["offset"] + f["size"]]
        out[f["name"]] = raw.split(b"\0")[0] if f["type"] == "text" else raw
    return out


def run_dump(make_schema, data, out):
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    r = subprocess.run([make_schema, "--dump-database", data, out], env=env, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout + r.stderr)
        return None
    tables = {}
    for line in open(os.path.join(out, "tables.tsv")):
        tid, rows, size = (int(v) for v in line.split("\t"))
        tables[tid] = (rows, size, open(os.path.join(out, f"{tid}.bin"), "rb").read())
    return tables


def check_folder(schema, make_schema, data):
    problems = []
    index_path = os.path.join(data, "index.dat")
    index = open(index_path, "rb").read()
    db = schema["database"]
    header = read_struct(db["index_header"], index, 0)
    entries = []
    for k in range(db["index_entries"]):
        e = read_struct(db["index_entry"], index, db["index_header"]["size"] + k * db["index_entry"]["size"])
        entries.append({"file": e["file"].decode("cp1252"), "table_id": struct.unpack("<i", e["table_id"])[0],
                        "count": struct.unpack("<i", e["count"])[0], "offset": struct.unpack("<i", e["offset"])[0],
                        "format": struct.unpack("<i", e["format"])[0]})
    ids = {t["table_id"]: t for t in db["table_ids"]}
    seen = {}
    with tempfile.TemporaryDirectory(prefix="cm0102-schema-db-") as out:
        port = run_dump(make_schema, data, out)
        if port is None:
            return [f"the hand port's loader cannot read {data}"]
        records = schema["records"]
        for e in entries:
            tid = e["table_id"]
            if e["count"] <= 0:
                continue
            if tid in seen:
                problems.append(f"table id {tid} in two entries ({seen[tid]}, {e['file']})")
            seen[tid] = e["file"]
            if tid not in ids:
                problems.append(f"{e['file']}: table id {tid} is not in the schema")
                continue
            if e["format"] not in ids[tid]["formats"]:
                problems.append(f"{e['file']}: table id {tid} has format {e['format']}, the schema lists "
                                f"{ids[tid]['formats']}")
                continue
            layout = records[ids[tid]["record"]]
            size = layout["size"]
            path = next((os.path.join(data, n) for n in os.listdir(data) if n.lower() == e["file"].lower()), None)
            raw = open(path, "rb").read()[e["offset"]:e["offset"] + e["count"] * size]
            if len(raw) != e["count"] * size:
                problems.append(f"{e['file']}: {len(raw)} bytes from offset {e['offset']}, {e['count']} records "
                                f"of {size} need {e['count'] * size}")
                continue
            rows, psize, pdata = port[tid]
            if rows < e["count"]:
                problems.append(f"table id {tid}: the loader has {rows} rows, the file {e['count']}")
                continue
            memory = records[schema["tables"][ids[tid]["table"]]["save"]["record"]] \
                if ids[tid]["record"] == "staff_file" else layout
            mem_fields = {f["name"]: f for f in memory["fields"]}
            pref = records["preferences"]
            pref_fields = {f["name"]: f for f in pref["fields"]}
            wrong = {}
            for r in range(e["count"]):
                for f in layout["fields"]:
                    s = raw[r * size + f["offset"]:r * size + f["offset"] + f["size"]]
                    name = f["name"]
                    if name == "unknown_95":
                        continue
                    if name in ("preferences_clubs", "preferences_staff"):
                        pf = pref_fields[name.split("_")[1]]
                        prow, psz, pbytes = port[22]
                        m = pbytes[r * psz + pf["offset"]:r * psz + pf["offset"] + pf["size"]]
                    else:
                        mf = mem_fields.get(name)
                        if mf is None or mf["size"] != f["size"]:
                            wrong[name] = wrong.get(name, 0) + 1
                            continue
                        m = pdata[r * psize + mf["offset"]:r * psize + mf["offset"] + mf["size"]]
                    if s != m and not (name == "reputation" and ids[tid]["record"] == "club"
                                       and s == b"\0\0" and m == b"\1\0"):
                        wrong[name] = wrong.get(name, 0) + 1
            for name, n in wrong.items():
                problems.append(f"{e['file']} table id {tid} field {name}: {n} of {e['count']} records differ")
        # The rows of a table with two table ids follow one another.
        for name, t in schema["tables"].items():
            if t.get("database") and len(t["database"]["table_ids"]) == 2:
                a, b = t["database"]["table_ids"]
                arows, asize, adata = port[a]
                brows, _, bdata = port[b]
                count_a = sum(e["count"] for e in entries if e["table_id"] == a)
                start = count_a * asize
                if adata[start:start + brows * asize] != bdata:
                    problems.append(f"table {name}: the rows of table id {b} do not follow the {count_a} rows of "
                                    f"table id {a} in the loader's array")
    print(f"{'FAIL' if problems else 'ok  '}  {data}: {len(seen)} tables, index header "
          f"reserve_nation_comps {struct.unpack('<i', header['reserve_nation_comps'])[0]} "
          f"manager_rows {struct.unpack('<i', header['manager_rows'])[0]}")
    for p in problems:
        print(f"      {p}")
    return problems


def main(argv):
    argv = list(argv)
    schema_path = os.path.join(REPO, "packaging", "schema.json")
    if "--schema" in argv:
        k = argv.index("--schema")
        schema_path = argv[k + 1]
        del argv[k:k + 2]
    if len(argv) < 3:
        print(__doc__)
        return 2
    make_schema, folders = argv[1], [d for d in argv[2:] if os.path.exists(os.path.join(d, "index.dat"))]
    if not folders:
        print("skip: no data folder with index.dat")
        return SKIP
    schema = json.load(open(schema_path))
    bad = sum(1 for d in folders if check_folder(schema, make_schema, d))
    print("PASS" if not bad else f"FAIL: {bad} data folders differ")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
