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
KNOWN_VERSIONS = (1,)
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
            cols = line.rstrip("\n").split("\t")
            name, address, count, size, data = cols[:5]
            tables[name] = {"address": int(address), "count": int(count), "size": int(size),
                            "bytes": data.replace(":", "_"), "links": cols[5] if len(cols) > 5 else "pointers"}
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


def canonical(record, data, at, links, side, mem_links="pointers"):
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
            if side == "save" or mem_links == "rows":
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


def compare_part(name, table, record_name, record, rows_save, mem, first_row, links, problems, tested,
                 mem_links="pointers"):
    """Each record of the part against the rows of the game from first_row. tested gets the name of each link field
    with a value that points into its target. When rows differ but the part and the game hold the same records in
    another order (the load sorts the competition history), the part passes with a note."""
    size = record["size"]
    rows = len(rows_save) // size
    wrong, examples, excused = {}, {}, 0
    for r in range(rows):
        s = canonical(record, rows_save, r * size, links, "save")
        g = canonical(record, mem, (first_row + r) * size, links, "game", mem_links)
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
    game_rows = Counter(canonical(record, mem, (first_row + r) * size, links, "game", mem_links) for r in range(rows))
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
    if schema.get("schema_version") not in KNOWN_VERSIONS:
        print(f"FAIL  {schema_path}: schema version {schema.get('schema_version')}, this check knows "
              f"{', '.join(map(str, KNOWN_VERSIONS))}")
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
        if t.get("save"):
            size = records[t["save"]["record"]]["size"]
            save_rows[name] = sum(sav.member(p).size // size for p in t["save"]["parts"])
    links = {}
    for name in tables:
        if name in mem:
            links[name] = Link(mem[name], max(mem[name]["count"], save_rows.get(name, 0)))
    for name, t in tables.items():
        if not t.get("save"):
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
                             tested, mem[name]["links"])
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
    failures += check_sectioned(schema, sav, mem, links)
    failures += check_index(schema, sav, mem)
    if "sectioned_parts" in schema["save"]:
        try:
            failures += check_meanings(schema, sav)
        except (KeyError, ValueError, IndexError, struct.error) as e:
            print(f"FAIL  meaning: the checks cannot read the parts: {type(e).__name__} {e}")
            failures += 1
    print("PASS" if not failures else f"FAIL: {failures} parts differ")
    return 0 if not failures else 1


# Sectioned parts (slice 3): a part of the schema's save.sectioned_parts is a row of sections. A section is a count and
# that many records, a fixed number of records, or one value. The game dump (schema_dump.c) holds each section that
# the game keeps in an array as a table named <part>:<section>, and each value as a table of one 4-byte row.
VALUE_TYPES = {"s8": "<b", "u8": "<B", "s16": "<h", "u16": "<H", "s32": "<i", "u32": "<I"}


def read_sections(schema, part, data):
    """The sections of one sectioned part: a dict of section path ("searches/results" for a section of a group) to
    {"sec", "data" (the records of every repeat, one after the other), "count"}, in file order. Raises ValueError when
    the bytes do not fit the sections."""
    records = schema["records"]
    out = {}

    def field_value(seen, ref):
        name, field = ref.split(".")
        rec, at = seen[name]
        f = next(f for f in records[rec]["fields"] if f["name"] == field)
        return struct.unpack_from("<i", data, at + f["offset"])[0]

    def walk(sections, at, prefix):
        seen = {}                     # section name: (record, offset of its one record) in this repeat
        for sec in sections:
            path = prefix + sec["name"]
            entry = out.setdefault(path, {"sec": sec, "data": bytearray(), "count": 0})
            if sec.get("if_field") and field_value(seen, sec["if_field"]) < sec["if_at_least"]:
                continue
            if sec.get("optional") and at == len(data):
                continue
            if "value" in sec:
                n = struct.calcsize(VALUE_TYPES[sec["value"]])
                if at + n > len(data):
                    raise ValueError(f"{path}: the part ends at {len(data)}, the value needs {at + n}")
                entry["data"] += data[at:at + n]
                entry["count"] += 1
                at += n
                continue
            if "count" in sec:
                fmt = VALUE_TYPES[sec["count"]]
                if at + struct.calcsize(fmt) > len(data):
                    raise ValueError(f"{path}: the part ends before the count")
                count = struct.unpack_from(fmt, data, at)[0]
                at += struct.calcsize(fmt)
            elif "count_field" in sec:
                count = field_value(seen, sec["count_field"])
            else:
                count = sec["rows"]
            if "group" in sec:
                if count < 0:
                    raise ValueError(f"{path}: count {count}")
                for _ in range(count):
                    at = walk(sec["group"], at, path + "/")
                entry["count"] += count
                continue
            size = records[sec["record"]]["size"]
            if count < 0 or at + count * size > len(data):
                raise ValueError(f"{path}: {count} records of {size} bytes from {at} pass the part end {len(data)}")
            if count == 1:
                seen[sec["name"]] = (sec["record"], at)
            entry["data"] += data[at:at + count * size]
            entry["count"] += count
            at += count * size
        return at

    end = walk(schema["save"]["sectioned_parts"][part]["sections"], 0, "")
    if end != len(data):
        raise ValueError(f"the sections end at {end}, the part has {len(data)} bytes")
    return out


# Meaning checks (slice 3). The compare with the game proves the size and place of each field, not its meaning: two
# fields of one size could trade names. These rules tie fields of the new save part records to other data of the save
# (the staff records) or to the ranges the original's code gives them. Each reads the fields by their schema names.
def fields_of(schema, record_name, data):
    """The records of data as dicts of field name to value (numbers, dates as (day, year), links as s32)."""
    record = schema["records"][record_name]
    fmt = {"s8": "<b", "u8": "<B", "s16": "<h", "u16": "<H", "s32": "<i", "u32": "<I", "link": "<i", "s64": "<q",
           "f32": "<f", "date": "<hH"}
    out = []
    for r in range(len(data) // record["size"]):
        d = {}
        for f in record["fields"]:
            if f["type"] in fmt and f["count"] == 1:
                v = struct.unpack_from(fmt[f["type"]], data, r * record["size"] + f["offset"])
                d[f["name"]] = v if f["type"] == "date" else v[0]
        out.append(d)
    return out


def days(date):
    return date[1] * 366 + date[0]


def index_entries(schema, sav):
    """{part name in lower case: (table id, count, format)} of the save's index.dat, read with save.index_part and
    the layouts of database.index_header and database.index_entry, and the header's reserve_nation_comps."""
    ip, db = schema["save"]["index_part"], schema["database"]
    data = sav.read_member(ip["part"])
    fields = {f["name"]: f for f in db["index_entry"]["fields"]}
    head = {f["name"]: f for f in db["index_header"]["fields"]}
    reserve = struct.unpack_from("<i", data, head["reserve_nation_comps"]["offset"])[0]
    out = {}
    for k in range(ip["entries"]):
        at = db["index_header"]["size"] + k * db["index_entry"]["size"]
        if at + db["index_entry"]["size"] > len(data):
            break
        name = data[at:at + fields["file"]["size"]].split(b"\0")[0].decode("latin-1").lower()
        tid, count, fmt = (struct.unpack_from("<i", data, at + fields[n]["offset"])[0]
                           for n in ("table_id", "count", "format"))
        if name and count > 0:
            out.setdefault(name, (tid, count, fmt))
    return out, reserve


def check_index(schema, sav, mem):
    """save.index_part and save.name_rows (editor research GE2): the count of each part's entry in the save's
    index.dat is the part's rows (the part of table id 16 holds reserve_nation_comps rows more, 0x52bbd4), and the
    game's name tables have as many rows (a saved game adds no manager rows). The name tables have the format 1,
    the id of each row is its row, and every name link of staff.dat and officials.dat is below the count of its
    table."""
    if "index_part" not in schema["save"]:
        return 0
    problems = []
    entries, reserve = index_entries(schema, sav)
    records, tables = schema["records"], schema["tables"]
    for name, t in tables.items():
        if not t.get("save") or not t.get("database"):
            continue
        size = records[t["save"]["record"]]["size"]
        for part in t["save"]["parts"]:
            e = entries.get(part.lower())
            rows = sav.member(part).size // size
            if e is None:
                problems.append(f"{part}: no entry in index.dat")
            elif e[0] not in t["database"]["table_ids"]:
                problems.append(f"{part}: index.dat names table id {e[0]}, the schema {t['database']['table_ids']}")
            elif e[1] + (max(reserve, 0) if e[0] == 16 else 0) != rows:
                more = f" and {reserve} reserve rows" if e[0] == 16 else ""
                problems.append(f"{part}: index.dat counts {e[1]} rows{more}, the part holds {rows}")
    nr = schema["save"].get("name_rows")
    counts = {}
    for name in (nr or {}).get("tables", []):
        part = tables[name]["save"]["parts"][0]
        tid, count, fmt = entries.get(part.lower(), (None, 0, None))
        counts[name] = count
        if fmt != 1:
            problems.append(f"{part}: format {fmt} in index.dat, the load takes only 1")
        if name in mem and mem[name]["count"] != count:
            problems.append(f"{name}: the game counts {mem[name]['count']} rows, index.dat {count}")
        data = sav.read_member(part)
        rsize = records[tables[name]["save"]["record"]]["size"]
        if len(data) < count * rsize:
            problems.append(f"{part}: index.dat counts {count} rows, the part holds {len(data) // rsize}")
            count = len(data) // rsize
            counts[name] = count
        id_at = next(f["offset"] for f in records[tables[name]["save"]["record"]]["fields"] if f["name"] == "id")
        bad = [r for r in range(count) if struct.unpack_from("<i", data, r * rsize + id_at)[0] != r]
        if nr.get("id_is_row") and bad:
            problems.append(f"{part}: {len(bad)} rows whose id is not their row, first {bad[0]}")
    for owner in ("staff", "official"):
        t = tables[owner]["save"]
        rec = records[t["record"]]
        data = b"".join(sav.read_member(p) for p in t["parts"])
        for f in rec["fields"]:
            if f["type"] == "link" and f.get("target") in counts:
                vals = [struct.unpack_from("<i", data, r * rec["size"] + f["offset"])[0]
                        for r in range(len(data) // rec["size"])]
                high = [v for v in vals if v >= counts[f["target"]]]
                if high:
                    problems.append(f"{owner} {f['name']}: {len(high)} links at or past the {counts[f['target']]} "
                                    f"rows of {f['target']}, first {high[0]}")
    if problems:
        print(f"FAIL  index.dat and the name rows: {len(problems)} problems")
        for line in problems:
            print(f"      {line}")
        return 1
    print(f"ok    index.dat: the count of each part's entry is its rows; the name tables have format 1, ids equal "
          f"their rows and no staff or official link past their " +
          ", ".join(f"{c} {n}" for n, c in counts.items()) + " rows")
    return 0


def check_meanings(schema, sav):
    problems = []
    staff = fields_of(schema, "staff", sav.read_member("staff.dat"))
    n_staff = len(staff)
    n_club = sum(sav.member(p).size for p in schema["tables"]["club"]["save"]["parts"]) // \
        schema["records"]["club"]["size"]

    def rule(name, rows, ok):
        bad = [i for i, r in enumerate(rows) if not ok(i, r)]
        if bad:
            problems.append(f"{name}: {len(bad)} of {len(rows)} rows, first row {bad[0]}: "
                            f"{str(rows[bad[0]])[:160]}")

    def same_person(r, prefix, link):
        s = staff[r[link]]
        return (r[prefix + "first_name"], r[prefix + "second_name"], r[prefix + "common_name"], r[prefix + "born"]) == \
            (s["first_name"], s["second_name"], s["common_name"], s["born"])

    fin = fields_of(schema, "finance", sav.read_member("finance.dat"))
    rule("finance: club is the row (0x59625a)", fin, lambda i, r: r["club"] == i)
    old = schema["tables"]["finance"]["save"].get("old_bytes", {})      # national team rows hold old bytes
    names = {f["name"] for f in schema["records"]["finance"]["fields"]}
    if not old or not set(old.get("fields_set", [])) <= names or old.get("link") not in names:
        problems.append(f"finance: old_bytes names fields the record does not have: {old}")
    n_own = sav.member("club.dat").size // schema["records"]["club"]["size"]
    if old.get("target_part") != "nat_club.dat":
        problems.append(f"finance: old_bytes names the part {old.get('target_part')}, the game nat_club.dat")
    rule("finance: crisis_state 0 to 2 (0x59ed70), club.dat rows", fin[:n_own], lambda i, r: 0 <= r["crisis_state"] <= 2)

    parts = {p: read_sections(schema, p, sav.read_member(p)) for p in schema["save"]["sectioned_parts"]}
    c = parts["contract.dat"]
    contracts = [r for r in fields_of(schema, "contract", bytes(c["contracts"]["data"])) if r["staff"] != -1]
    offers = fields_of(schema, "contract_offer", bytes(c["offers"]["data"]) + bytes(c["held_offers"]["data"]))
    for name, rows in (("contract", contracts), ("contract_offer", offers)):
        rule(f"{name}: staff and club are rows", rows,
             lambda i, r: 0 <= r["staff"] < n_staff and 0 <= r["club"] < n_club)
        rule(f"{name}: type 1 to 6 (0x85fa20 .. 0x85e685)", rows, lambda i, r: 1 <= r["type_and_flags"] & 63 <= 6)
        rule(f"{name}: wage -1 or more, bonuses -1 or more", rows,
             lambda i, r: min(r["wage"], r["goal_bonus"], r["assist_bonus"], r["clean_sheet_bonus"]) >= -1)
        rule(f"{name}: clause bytes 0 to 2 (0x867b50)", rows,
             lambda i, r: max(r[k] for k in r if k.startswith("clause_")) <= 2)
        rule(f"{name}: fluency 0 to 10 (0x85ea33)", rows, lambda i, r: r["squad_status_and_fluency"] & 15 <= 10)
        rule(f"{name}: start_date not after end_date", rows, lambda i, r: days(r["start_date"]) <= days(r["end_date"]))
    normal = [r for r in contracts if r["type_and_flags"] & 63 == 2]
    paid = sum(1 for r in normal if r["wage"] > 0)
    if normal and paid * 2 < len(normal):
        problems.append(f"contract: only {paid} of {len(normal)} normal contracts have a wage above 0")
    same_end = sum(1 for r in normal if r["end_date"] == staff[r["staff"]]["contract_end"])
    if normal and same_end * 10 < len(normal) * 9:
        problems.append(f"contract: end_date equals the staff contract_end in {same_end} of {len(normal)} normal "
                        f"contracts, below 90% (0x85ec8d)")
    loans = [r for r in contracts if r["type_and_flags"] & 63 == 6]
    from collections import Counter
    per_staff = Counter(r["staff"] for r in contracts)
    rule("contract: a loan is the second contract of its staff (0x4cf6d0)", loans, lambda i, r: per_staff[r["staff"]] == 2)
    rule("decision_date: staff -1 or a row", fields_of(schema, "decision_date", bytes(c["decision_dates"]["data"])),
         lambda i, r: -1 <= r["staff"] < n_staff)
    rule("squad_status_offer: player a row, manager a human manager (last 16 staff rows), club a row",
         fields_of(schema, "squad_status_offer", bytes(c["squad_status_offers"]["data"])),
         lambda i, r: 0 <= r["player"] < n_staff and n_staff - 16 <= r["manager"] < n_staff and 0 <= r["club"] < n_club)

    sm = parts["scout_manager.dat"]
    searches = fields_of(schema, "player_search", bytes(sm["searches/search"]["data"]))
    rule("player_search: manager and slot follow the index (0x7f69a9, 0x7f6a05)", searches,
         lambda i, r: r["manager"] == n_staff - 16 + i // 10 and r["slot"] == i % 10)
    rule("player_search: magic 0x24a9e and file_version 1 (0x7ae422)", searches,
         lambda i, r: r["magic"] == 0x24a9e and r["file_version"] == 1)
    rule("player_search: list type 1 to 4 by slot (0x7f6a23)", searches,
         lambda i, r: r["list_type"] == (1, 2, 3)[r["slot"]] if r["slot"] < 3 else r["list_type"] == 4)
    rule("player_search: a scout's name rows and birth date are his staff record's (0x7ae8a7)",
         [r for r in searches if r["scout"] != -1],
         lambda i, r: 0 <= r["scout"] < n_staff and same_person(r, "scout_", "scout"))
    results = fields_of(schema, "search_result", bytes(sm["searches/results"]["data"]))
    rule("search_result: name rows and birth date are the staff record's (0x53e990)", results,
         lambda i, r: 0 <= r["staff"] < n_staff and same_person(r, "", "staff"))
    rule("scout_request: club and player are rows", fields_of(schema, "scout_request", bytes(sm["requests"]["data"])),
         lambda i, r: 0 <= r["club"] < n_club and 0 <= r["player"] < n_staff)
    rule("selected_lists: 0 to 9 (0x7f7f71)", [bytes(sm["selected_lists"]["data"])], lambda i, r: max(r) <= 9)

    # Each link of the new records holds -1 or a row of its target table. Old bytes: the rest of a free contract slot
    # (staff -1) and a search's scout name rows when it has no scout.
    def table_rows(name):
        t = schema["tables"][name]["save"]
        return sum(sav.member(p).size for p in t["parts"]) // schema["records"][t["record"]]["size"]

    rows_of = {}
    checks = [("finance", fin, None)]
    for part, secs in parts.items():
        for path, e in secs.items():
            if "record" in e["sec"]:
                checks.append((e["sec"]["record"], fields_of(schema, e["sec"]["record"], bytes(e["data"])), path))
    for record_name, rows, path in checks:
        for f in schema["records"][record_name]["fields"]:
            if f["type"] != "link" or f["count"] != 1:
                continue
            n = rows_of.setdefault(f["target"], table_rows(f["target"]))
            skip = (lambda r: r.get("staff") == -1) if record_name in ("contract", "contract_offer") else \
                (lambda r: f["name"].startswith("scout_") and r["scout"] == -1) if record_name == "player_search" else \
                (lambda r: False)
            rule(f"{record_name}.{f['name']}: -1 or a row of {f['target']}", [r for r in rows if not skip(r)],
                 lambda i, r: r[f["name"]] == -1 or 0 <= r[f["name"]] < n)
    for p in problems:
        print(f"FAIL  meaning: {p}")
    if not problems:
        print(f"ok    meanings: finance {len(fin)}, contracts {len(contracts)}, offers {len(offers)}, searches "
              f"{len(searches)}, results {len(results)}")
    return 1 if problems else 0


def check_sectioned(schema, sav, mem, links):
    failures = 0
    for part, desc in schema["save"].get("sectioned_parts", {}).items():
        problems, notes = [], []
        if not any(m.name == part for m in sav.members):
            print(f"note  {part}: not in this save")
            continue
        try:
            sections = read_sections(schema, part, sav.read_member(part))
        except ValueError as e:
            print(f"FAIL  {part}: {e}")
            failures += 1
            continue
        for path, e in sections.items():
            sec, data, count = e["sec"], bytes(e["data"]), e["count"]
            if "group" in sec:
                continue
            key = f"{part}:{path}"
            if key not in mem:
                notes.append(f"{path} ({count})")
                continue
            m = mem[key]
            if "value" in sec:
                got = struct.unpack_from("<I", m["data"], 0)[0] if len(m["data"]) >= 4 else None
                want = struct.unpack_from(VALUE_TYPES[sec["value"]], data, 0)[0] if data else None
                if got != want:
                    problems.append(f"{path}: save {want}, game {got}")
                continue
            record = schema["records"][sec["record"]]
            if m["size"] != record["size"]:
                problems.append(f"{path}: the game's records have {m['size']} bytes, the schema {record['size']}")
                continue
            if m["count"] != count:
                problems.append(f"{path}: the save holds {count} records, the game {m['count']}")
                continue
            tested = set()
            compare_part(f"{part} {path}", key, sec["record"], record, data, m["data"], 0, links, problems,
                         tested, m["links"])
            check_values(f"{part} {path}", key, record, data, 0, problems)
        line = ", ".join(f"{p} {e['count']}" for p, e in sections.items())
        if problems:
            failures += 1
            print(f"FAIL  {part}: {line}")
            for p in problems:
                print(f"      {p}")
        else:
            print(f"ok    {part}: {line}" + (f"; not kept by the game: {', '.join(notes)}" if notes else ""))
    return failures


if __name__ == "__main__":
    sys.exit(main(sys.argv))
