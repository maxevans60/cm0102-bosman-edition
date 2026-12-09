#!/usr/bin/env python3
"""Reads a save through the schema file and compares it with the game's own load (Bosman Editor slice 1).

Usage:
    python3 tests/schema/save_check.py <cm0102_recomp> <game folder> <save> [--schema <schema.json>]
        [--dump <folder>] [--keep <folder>]

The script loads the save in the game with the load steps of tests/fixtures/fixtures.py and RECOMP_SCHEMA_DUMP
(src/recomp_rt/win/schema_dump.c): at the first human turn the game writes the rows of each table as its load left
them, and ends. Then, for each table of the schema file with save parts, it reads each record of the parts through
the record layout of the schema and compares each field with the same row in the game's memory:
    - a field that is not a link: the same bytes
    - a link: the save holds the row of the target table (counted from the first row of its first part), the game
      a pointer to that row. A save value of -1 or past the last row of the target gives 0 in the game (no record). A link that the id pass leaves as an id (database.c, database_resolve) holds
      the same id in both.
It also checks that the parts of one table follow one another in the game's array (the national clubs after the
clubs, and so on; the game's count of a second part may leave out reserve rows at its end, as the nation comps do),
that each part is a whole number of records, and that the game's table has a row for each record
of the parts.

--dump <folder> compares with the dump in that folder and does not start the game. --keep <folder> keeps the dump.
The default schema is packaging/schema.json. Exit code 0 when every part matches, 1 on a difference, 77 (skip) when
the program, the game folder or the save is missing.
"""
import json
import os
import shutil
import struct
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "save"))
sys.path.insert(0, os.path.join(REPO, "tests", "fixtures"))
import savfile  # noqa: E402

SKIP = 77
# The pointer of a part that is not the first of its table (schema_dump.c), by part name.
PART_POINTER = {"nat_club.dat": "nat_club", "nation_comp.dat": "nation_comp",
                "nation_comp_history.dat": "nation_comp_history"}


def arg(argv, name):
    if name in argv:
        k = argv.index(name)
        value = argv[k + 1]
        del argv[k:k + 2]
        return value
    return None


def run_game(program, game, save, dump):
    import fixtures  # tests/fixtures/fixtures.py
    import smoke_run  # tests/smoke/smoke_run.py, on the path of fixtures
    with tempfile.TemporaryDirectory(prefix="cm0102-schema-") as work:
        user = os.path.join(work, "user")
        os.makedirs(user)
        shutil.copyfile(save, os.path.join(user, os.path.basename(save)))
        fixtures.write_settings(user, "classic", [])
        steps = smoke_run.scaled_steps("classic", work, fixtures.LOAD_STEPS) + ["600000 quit"]
        r, took = fixtures.run(program, game, "classic", user, steps, {"RECOMP_SCHEMA_DUMP": dump}, 1800)
    if not os.path.exists(os.path.join(dump, "done.txt")):
        print(r.stderr[-3000:])
        print(f"FAIL  the game wrote no table dump (code {r.returncode} after {took:.0f} s)")
        return False
    print(f"ok    the game loaded {os.path.basename(save)} and wrote its tables in {took:.0f} s")
    return True


def read_dump(dump):
    tables = {}
    with open(os.path.join(dump, "tables.tsv")) as f:
        next(f)
        for line in f:
            name, address, count, size, data = line.rstrip("\n").split("\t")
            tables[name] = {"address": int(address), "count": int(count), "size": int(size), "bytes": data}
    cache = {}
    for t in tables.values():
        if t["bytes"] not in cache:
            path = os.path.join(dump, t["bytes"] + ".bin")
            cache[t["bytes"]] = open(path, "rb").read() if os.path.exists(path) else b""
        t["data"] = cache[t["bytes"]]
    return tables


class Link:
    """Resolves a pointer of the game to a row of a table."""

    def __init__(self, table, rows):
        self.base, self.size, self.rows = table["address"], table["size"], rows

    def row(self, p):
        at = p - self.base
        if 0 <= at < self.rows * self.size and at % self.size == 0:
            return at // self.size
        return None


def compare_part(name, record, rows_save, mem, first_row, links, problems):
    """Each record of the part against the rows of the game from first_row. Returns the number of differences."""
    size = record["size"]
    bad = 0
    for field in record["fields"]:
        off, fsize, kind = field["offset"], field["size"], field["type"]
        wrong, examples = 0, []
        for r in range(len(rows_save) // size):
            s = rows_save[r * size + off:r * size + off + fsize]
            m_at = (first_row + r) * size + off
            m = mem[m_at:m_at + fsize]
            if kind != "link":
                if s != m:
                    wrong += 1
                    if len(examples) < 3:
                        examples.append(f"row {r}: save {s.hex()} game {m.hex()}")
                continue
            target = links[field["target"]]
            for k in range(field["count"]):
                v = struct.unpack_from("<i", s, 4 * k)[0]
                p = struct.unpack_from("<I", m, 4 * k)[0]
                if p == 0:
                    # -1, or a row past the end of the target: the id pass gives no record.
                    ok = v == -1 or (target is not None and not 0 <= v < target.rows)
                else:
                    row = target.row(p) if target else None
                    ok = v == (row if row is not None else struct.unpack_from("<i", m, 4 * k)[0])
                if not ok:
                    wrong += 1
                    if len(examples) < 3:
                        examples.append(f"row {r} link {k}: save {v} game 0x{p:x}")
        if wrong:
            bad += 1
            problems.append(f"{name} {field['name']} (+0x{off:x}): {wrong} differences; " + "; ".join(examples))
    return bad


def main(argv):
    argv = list(argv)
    schema_path = arg(argv, "--schema") or os.path.join(REPO, "packaging", "schema.json")
    dump = arg(argv, "--dump")
    keep = arg(argv, "--keep")
    if len(argv) != 4:
        print(__doc__)
        return 2
    program, game, save = argv[1:4]
    for path in (save,) + (() if dump else (program, game)):
        if not os.path.exists(path):
            print(f"skip: {path} is missing")
            return SKIP
    schema = json.load(open(schema_path))
    if schema.get("schema_version") != 1:
        print(f"FAIL  {schema_path}: schema version {schema.get('schema_version')}, this check knows 1")
        return 1
    work = None
    if not dump:
        work = tempfile.mkdtemp(prefix="cm0102-schema-dump-")
        dump = keep or os.path.join(work, "dump")
        os.makedirs(dump, exist_ok=True)
        if not run_game(os.path.abspath(program), os.path.abspath(game), os.path.abspath(save), dump):
            return 1
    try:
        return check(schema, savfile.Sav(save), read_dump(dump))
    finally:
        if work:
            shutil.rmtree(work, ignore_errors=True)


def check(schema, sav, mem):
    records, tables = schema["records"], schema["tables"]
    failures = 0
    # The rows of each table in the save, for the link targets.
    save_rows = {}
    for name, t in tables.items():
        if t["save"]:
            size = records[t["save"]["record"]]["size"]
            save_rows[name] = sum(sav.member(p).size // size for p in t["save"]["parts"])
    links = {}
    for name in tables:
        if name in mem:
            links[name] = Link(mem[name], max(mem[name]["count"], save_rows.get(name, 0)))
    for name, t in tables.items():
        if not t["save"]:
            continue
        record = records[t["save"]["record"]]
        size = record["size"]
        if name not in mem or mem[name]["size"] != size:
            print(f"FAIL  {name}: the game's table has records of {mem.get(name, {}).get('size')} bytes, the schema {size}")
            failures += 1
            continue
        first = 0
        for part in t["save"]["parts"]:
            problems = []
            data = sav.read_member(part)
            rows = len(data) // size
            if len(data) % size:
                problems.append(f"{len(data)} bytes, not a whole number of {size}-byte records")
            pointer = PART_POINTER.get(part)
            if pointer and first:
                p = mem[pointer]
                if p["address"] != mem[name]["address"] + first * size:
                    problems.append(f"the game's {pointer} rows start at row "
                                    f"{(p['address'] - mem[name]['address']) / size}, the schema says {first}")
                if p["count"] > rows:
                    problems.append(f"the game counts {p['count']} {pointer} rows, the part has {rows}")
            if (first + rows) * size > len(mem[name]["data"]):
                problems.append(f"the game's table has {len(mem[name]['data']) // size} rows, the parts "
                                f"{first + rows}")
            else:
                compare_part(part, record, data, mem[name]["data"], first, links, problems)
            note = f"{rows} rows from row {first} of {name}, game count {mem[name]['count']}"
            if problems:
                failures += 1
                print(f"FAIL  {part}: {note}")
                for line in problems:
                    print(f"      {line}")
            else:
                print(f"ok    {part}: {note}, {len(record['fields'])} fields equal")
            first += rows
    print("PASS" if not failures else f"FAIL: {failures} parts differ")
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
