#!/usr/bin/env python3
"""Reads a save through the schema file and compares it with the game's own load (Bosman Editor slice 1).

Usage:
    python3 tests/schema/save_check.py <cm0102_recomp> <game folder> <save> [--schema <schema.json>]
        [--dump <folder>] [--keep <folder>]

<save> is a path, or a name in the test fixtures folder (tests/fixtures/fixtures.py, FIXTURES_DIR). The script loads
the save in the game with the load steps of tests/fixtures/fixtures.py, the rules table and RECOMP_SCHEMA_DUMP
(src/recomp_rt/win/schema_dump.c): when the original's load load_game_data 0x82a9c0 returns, the game writes the rows
of each table as the load left them, and ends. Then, for each table of the schema file with save parts, it reads each
record of the parts through the record layout of the schema and compares each field with the same row of the game:
    - a field that is not a link: the same bytes
    - a link: the save holds the row of the target table (counted from the first row of its first part), the game a
      pointer to that row. -1, or a value outside the rows of the target, gives 0 (no record), or the game keeps the
      value as it is (the id pass leaves some, database_links.c).
It also checks that the parts of one table follow one another in the game's array (the national clubs after the
clubs, and so on; the game's count of a second part may leave out reserve rows at its end, as the nation comps do),
that each part is a whole number of records, and that the game's table has a row for each record of the parts.

The load copies the bytes of each part, so the compare proves the record sizes and the place and target of each link
field, not the meaning of the other fields (two fields of one type and size could trade names). Three value checks
catch a field that is out of place: no text field has a control byte (but tab and line ends) before its end, each
date has a day from 0 to 365 and a year from 1850 to 2300 (or is all 0), and the id field equals the row in the tables
where the game numbers the rows so (ID_IS_ROW). Two changes of the load pass with a note: the values of load_changes,
and rows of a REORDERED table that the game holds in another order (the load sorts the competition history). The script lists
the link fields whose target no row of the save tests (every value -1 or outside the rows).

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
sys.path.insert(0, os.path.join(REPO, "tests", "seasons"))
import savfile  # noqa: E402

SKIP = 77
# The pointer of a part that is not the first of its table (schema_dump.c), by part name.
# The tables whose id field equals the row, counted across the parts (start.sav and cp-2008.sav: every row).
ID_IS_ROW = {"club", "colour", "continent", "nation", "stadium", "staff", "official", "player", "staff_comp",
             "club_comp", "first_name", "second_name", "common_name", "city"}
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
        if os.path.exists(save + ".shapes"):     # a checkpoint save of the season runs needs its shapes file
            shutil.copyfile(save + ".shapes", os.path.join(user, os.path.basename(save) + ".shapes"))
        fixtures.write_settings(user, "classic", [])
        steps = smoke_run.scaled_steps("classic", work, fixtures.LOAD_STEPS) + ["600000 quit"]
        # The rules table (RECOMP_RULES_TABLE): a season save loaded without it stops at "call to 0 (from
        # 0x51f968)" (tests/seasons/rules_report_check.py rules_table).
        import rules_report_check as rrc
        env = {"RECOMP_SCHEMA_DUMP": dump, "RECOMP_RULES_TABLE": rrc.rules_table(program, game)}
        r, took = fixtures.run(program, game, "classic", user, steps, env, 1800)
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


def check_values(name, table, record, rows_save, first_row, problems):
    """The value checks of the docstring."""
    size = record["size"]
    for field in record["fields"]:
        off, fsize, kind = field["offset"], field["size"], field["type"]
        bad = 0
        for r in range(len(rows_save) // size):
            at = r * size + off
            if kind == "text":
                text = rows_save[at:at + fsize].split(b"\0")[0]
                bad += any(c < 0x20 and c not in (9, 10, 13) for c in text)   # the data has "Masashi\r\n"
            elif kind == "date":
                for k in range(field["count"]):
                    day, year = struct.unpack_from("<hH", rows_save, at + 8 * k)
                    bad += not ((day, year) == (0, 0) or (0 <= day <= 365 and 1850 <= year <= 2300))
            elif field["name"] == "id" and table in ID_IS_ROW:
                bad += struct.unpack_from("<i", rows_save, at)[0] != first_row + r
        if bad:
            problems.append(f"{name} {field['name']} (+0x{off:x}): {bad} values out of range for a {kind}"
                            + (" (the id is not the row)" if field["name"] == "id" else ""))


def canonical(record, data, at, links, side):
    """One record as a tuple: the bytes of each field, a link as ("row", n) for a row of its target, ("none",) for -1
    or a null pointer, ("value", v) for any other value (an id outside the rows, which the game drops or keeps). side
    "save" reads the values of the save, "game" the pointers of the game."""
    out = []
    for f in record["fields"]:
        raw = data[at + f["offset"]:at + f["offset"] + f["size"]]
        if f["type"] != "link":
            out.append(raw)
            continue
        target = links.get(f["target"])
        for k in range(f["count"]):
            v = struct.unpack_from("<i", raw, 4 * k)[0]
            if side == "save":
                out.append(("none",) if v == -1 else ("row", v) if target and 0 <= v < target.rows else ("value", v))
            else:
                p = struct.unpack_from("<I", raw, 4 * k)[0]
                row = target.row(p) if target and p else None
                out.append(("none",) if p == 0 else ("row", row) if row is not None else ("value", v))
    return tuple(out)


def same(s, g):
    """A field of the save against the game: equal, or a value outside the rows that the game dropped."""
    for a, b in zip(s, g):
        if a != b and not (isinstance(a, tuple) and a[0] == "value" and b == ("none",)):
            return False
    return True


# Values that the load itself changes, found on cp-2008.sav (8 December 2026): the national job +0x28 of the human
# manager rows (+0x5f is 1) goes to 0.
def load_changes(record_name, field, row_bytes):
    return record_name == "staff" and field == "national_job" and row_bytes[0x5f] == 1


# The tables whose rows the load puts in another order: the competition history (cp-2008.sav, 113 rows).
REORDERED = {"comp_history"}


def compare_part(name, table, record_name, record, rows_save, mem, first_row, links, problems, tested):
    """Each record of the part against the rows of the game from first_row. tested gets the name of each link field
    with a value that points into its target. When rows differ but the part and the game hold the same records in
    another order (the load sorts the competition history), the part passes with a note."""
    size = record["size"]
    rows = len(rows_save) // size
    wrong, examples, excused = {}, {}, 0
    for r in range(rows):
        s = canonical(record, rows_save, r * size, links, "save")
        g = canonical(record, mem, (first_row + r) * size, links, "game")
        k = 0
        for f in record["fields"]:
            n = f["count"] if f["type"] == "link" else 1
            if not same(s[k:k + n], g[k:k + n]):
                if load_changes(record_name, f["name"], rows_save[r * size:(r + 1) * size]):
                    excused += 1
                else:
                    wrong[f["name"]] = wrong.get(f["name"], 0) + 1
                    examples.setdefault(f["name"], []).append(f"row {r}: save {s[k:k + n]} game {g[k:k + n]}")
            elif f["type"] == "link" and any(v[0] == "row" for v in s[k:k + n]):
                tested.add(f["name"])
            k += n
    if excused:
        print(f"note  {name}: {excused} values that the load changes (load_changes)")
    if not wrong:
        return
    from collections import Counter
    save_rows = Counter(canonical(record, rows_save, r * size, links, "save") for r in range(rows))
    game_rows = Counter(canonical(record, mem, (first_row + r) * size, links, "game") for r in range(rows))
    if table in REORDERED and save_rows == game_rows:
        print(f"note  {name}: the game holds the same records, {max(wrong.values())} of them in another order")
        return
    for field, n in wrong.items():
        problems.append(f"{name} {field}: {n} differences; " + "; ".join(str(e)[:120] for e in examples[field][:3]))


def main(argv):
    argv = list(argv)
    schema_path = arg(argv, "--schema") or os.path.join(REPO, "packaging", "schema.json")
    dump = arg(argv, "--dump")
    keep = arg(argv, "--keep")
    if len(argv) != 4:
        print(__doc__)
        return 2
    program, game, save = argv[1:4]
    if not os.path.exists(save):                 # a name in the test fixtures folder
        import fixtures
        save = os.path.join(fixtures.DEFAULT_DIR, save)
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
            print(f"FAIL  {name}: the game's table has records of {mem.get(name, {}).get('size')} bytes, "
                  f"the schema {size}")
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
                tested = set()
                compare_part(part, name, t["save"]["record"], record, data, mem[name]["data"], first, links, problems,
                             tested)
                untested = [f["name"] for f in record["fields"] if f["type"] == "link" and f["name"] not in tested]
                if untested:
                    print(f"note  {part}: no row tests the target of {', '.join(untested)}")
            check_values(part, name, record, data, first, problems)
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
