#!/usr/bin/env python3
"""Reads the walked parts of a save through the schema file, with no game (Bosman Editor slice GE4).

Usage:
    python3 tests/schema/walked_check.py <save> [--schema <schema.json>]

<save> is a path, or a name in the test fixtures folder (tests/fixtures/fixtures.py, FIXTURES_DIR). For each part of
the schema's save.walked_parts (injury.dat, discipline.dat, transfer.dat) the script walks the sections as the
schema's walked_parts_note says: counts before records, rows_of (the rows of staff.dat, or of club.dat and
nat_club.dat), rows_where, groups with rows, and the ruling bodies that the save has (repeat_of ruling_bodies, from
nation.dat and continent.dat). Each part must end with its last section. Then it checks the links between the
records, which the research names (docs/research/2026-12-23-injuries-bans-transfers.md):
    - injury.dat: each fitness current_injury is -1 or an injury that is not free, and no two players share one
    - discipline.dat: each slot of a player names a body the save has and entry -1 or an entry of that body that
      holds him; each
      held ban names entry -1 or an entry that holds him and held_count counts them; each entry ban is -1 or a ban that is not
      free; the nation ban rows are as many as the live bans with an international body
    - transfer.dat: offer indexes are unique; each future transfer names an offer in state 19 and each state 19 offer
      has one; staff_info offers equals the offers of each player
A "note" line names the sections with no rows in the save: the run tests no record of those.
Exit code 0 when every part reads and every check holds, 1 on a failure, 77 (skip) when the save is missing.
"""
import json
import os
import re
import struct
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "save"))
import savfile  # noqa: E402

SKIP = 77
TYPES = {"s8": "<b", "u8": "<B", "s16": "<h", "u16": "<H", "s32": "<i", "u32": "<I"}


def fields(schema, record, data):
    """The records of data as dicts of the integer fields (link, s8 to u32) by name."""
    rec = schema["records"][record]
    size, out = rec["size"], []
    for k in range(len(data) // size):
        row = {}
        for f in rec["fields"]:
            fmt = "<i" if f["type"] == "link" else TYPES.get(f["type"])
            if fmt and f["count"] == 1:
                row[f["name"]] = struct.unpack_from(fmt, data, k * size + f["offset"])[0]
        out.append(row)
    return out


def bodies_of(schema, part, sav):
    """The slots of the ruling bodies that the save has (walked_parts_note)."""
    nat_size = schema["records"]["nation"]["size"]
    nations = sav.read_member("nation.dat")
    con_size = schema["records"]["continent"]["size"]
    continents = sav.read_member("continent.dat")

    def name_at(data, size, row):
        return data[row * size + 4:row * size + 4 + 51].split(b"\0")[0].decode("cp1252")

    bodies = schema["save"]["walked_parts"][part]["ruling_bodies"]
    wanted = {b["name"].lower() for b in bodies if "name" in b}

    def rows_by_name(data, size):   # names compared with case ignored (match_nation_key_id 0x60d810)
        out = {}
        for r in range(len(data) // size):
            key = name_at(data, size, r).lower()
            if key in out and key in wanted:    # the schema note: a body name held by two rows is not read
                raise ValueError(f"two rows are named {key!r}")
            out[key] = r
        return out

    by_name = rows_by_name(nations, nat_size)
    con_rows = rows_by_name(continents, con_size)
    selected = lambda r: nations[r * nat_size + 0x11c] != 0  # noqa: E731
    key = {b["name"].lower() for b in bodies if b["built"] == "nation"}
    out = []
    for b in bodies:
        if b["built"] == "always":
            out.append(b["slot"])
        elif b["built"] == "nation":
            if b["name"].lower() not in by_name:
                raise ValueError(f"nation.dat has no nation {b['name']!r}")
            if selected(by_name[b["name"].lower()]):
                out.append(b["slot"])
        elif b["built"] == "continent":
            want = con_rows[b["name"].lower()]
            if any(selected(by_name[n]) and struct.unpack_from("<i", nations, by_name[n] * nat_size + 0x71)[0] == want
                   for n in key if n in by_name):
                out.append(b["slot"])
        else:
            raise ValueError(f"ruling body built {b['built']!r}")
    return out


def walk(schema, part, sav, data):
    """A dict of section path to (record name, bytes, count); a group section's paths are path[k]/sub."""
    rows = {"staff": len(sav.read_member("staff.dat")) // schema["records"]["staff"]["size"],
            "club": (len(sav.read_member("club.dat")) + len(sav.read_member("nat_club.dat")))
            // schema["records"]["club"]["size"]}
    desc = schema["save"]["walked_parts"][part]
    out = {}

    def run(sections, o, prefix):
        local = {}
        for sec in sections:
            name = prefix + sec["name"]
            if "value" in sec:
                fmt = TYPES[sec["value"]]
                v = struct.unpack_from(fmt, data, o)[0]
                o += struct.calcsize(fmt)
                out[name] = (None, v, 1)
                continue
            if "count" in sec:
                fmt = TYPES[sec["count"]]
                n = max(0, struct.unpack_from(fmt, data, o)[0])   # a signed count below 0 reads nothing
                o += struct.calcsize(fmt)
            elif "rows" in sec:
                n = sec["rows"]
            elif "rows_of" in sec:
                n = rows[sec["rows_of"]]
            elif "count_field" in sec:
                s, f = sec["count_field"].split(".")
                n = local[s][0][f]
            elif "rows_where" in sec:
                s, f = sec["rows_where"].split(".")
                n = sum(1 for r in local[s] if r[f])
            elif "repeat_of" in sec:
                n = len(bodies_of(schema, part, sav))
            else:
                raise ValueError(f"{part} {name}: no count")
            if n < 0 or n > 10_000_000:
                raise ValueError(f"{part} {name}: count {n}")
            if "group" in sec:
                for k in range(n):
                    o = run(sec["group"], o, f"{name}[{k}]/")
                out[name] = (None, None, n)
                continue
            size = schema["records"][sec["record"]]["size"]
            chunk = data[o:o + n * size]
            if len(chunk) != n * size:
                raise ValueError(f"{part} {name}: {n} records pass the end of the part")
            o += n * size
            out[name] = (sec["record"], chunk, n)
            local[sec["name"]] = fields(schema, sec["record"], chunk) if n < 200_000 else []
        return o

    end = run(desc["sections"], 0, "")
    if end != len(data):
        raise ValueError(f"{part}: the sections end at byte {end}, the part has {len(data)}")
    return out


def check_injury(schema, w, problems):
    fit = fields(schema, "fitness", w["fitness"][1])
    inj = fields(schema, "injury", w["injuries"][1])
    cur = [f["current_injury"] for f in fit if f["current_injury"] != -1]
    bad = [c for c in cur if not 0 <= c < len(inj) or inj[c]["type"] == -1]
    if bad:
        problems.append(f"injury.dat: {len(bad)} players name a free or missing injury, first {bad[:5]}")
    twice = [c for c, n in Counter(cur).items() if n > 1]
    if twice:
        problems.append(f"injury.dat: injuries named by two players: {twice[:5]}")
    live = sum(1 for e in inj if e["type"] != -1)
    return f"{len(fit)} fitness records, {len(cur)} injured, {live} live injuries of {len(inj)}"


def check_discipline(schema, w, slots, problems):
    players = fields(schema, "discipline_player", w["players"][1])
    blocks = {slot: fields(schema, "ruling_body_entry", w[f"bodies[{k}]/entries"][1]) for k, slot in enumerate(slots)}
    bans = fields(schema, "ban", w["bans"][1])
    held = fields(schema, "held_ban", w["held_bans"][1])
    free = lambda b: b["matches"] == -1 and b["days"] == -1  # noqa: E731
    used = 0
    for s, p in enumerate(players):
        for kind in ("league", "cup", "continental", "international"):
            body, entry = p[f"{kind}_body"], p[f"{kind}_entry"]
            if body == 0xff:
                continue
            used += 1
            if entry == -1 and body in blocks:   # the season start frees the entry and keeps the body (0x7e7f4b)
                continue
            if body not in blocks or not 0 <= entry < len(blocks[body]) or blocks[body][entry]["staff"] != s:
                problems.append(f"discipline.dat: staff {s} {kind} slot names body {body} entry {entry}")
    count = Counter(h["staff"] for h in held)
    for h in held:
        if h["entry"] == -1 and h["body"] in blocks:   # freed at the season start (0x7e7f26)
            continue
        if h["body"] not in blocks or not 0 <= h["entry"] < len(blocks[h["body"]]) \
                or blocks[h["body"]][h["entry"]]["staff"] != h["staff"]:
            problems.append(f"discipline.dat: held ban {h} names another entry")
    off = [s for s, p in enumerate(players) if p["held_count"] != count.get(s, 0)]
    if off:
        problems.append(f"discipline.dat: held_count differs for staff {off[:5]}")
    linked = Counter()
    for slot, entries in blocks.items():
        for e in entries:
            if e["ban"] != -1:
                if not 0 <= e["ban"] < len(bans) or free(bans[e["ban"]]):
                    problems.append(f"discipline.dat: body {slot} staff {e['staff']} names free ban {e['ban']}")
                linked[e["ban"]] += 1
    raw = w["bans"][1]
    bodies_at = schema["records"]["ban"]["fields"]
    off_bodies = next(f["offset"] for f in bodies_at if f["name"] == "bodies")
    intl_staff, intl_bans = Counter(), set()
    for entries in blocks.values():
        for e in entries:
            b = e["ban"]
            if b != -1 and 0 <= b < len(bans) and not free(bans[b]) and raw[b * 20 + off_bodies + 3] != 0xff:
                intl_staff[e["staff"]] += 1
                intl_bans.add(b)
    nb = fields(schema, "nation_ban", w["nation_bans"][1])
    live = sum(1 for b in bans if not free(b))
    stray = [r["staff"] for r in nb if not intl_staff.get(r["staff"])]
    if stray:
        problems.append(f"discipline.dat: nation ban rows of staff with no international ban: {stray[:5]}")
    if len(nb) != len(intl_bans):       # add_ban 0x556940 adds a row for each international ban
        problems.append(f"discipline.dat: {len(nb)} nation ban rows, {len(intl_bans)} international bans")
    return (f"{len(players)} players, {used} slots, {len(slots)} bodies, {live} live bans of {len(bans)}, "
            f"{len(nb)} nation ban rows, {len(held)} held")


def check_transfer(schema, w, problems):
    n = w["offers"][2]
    offers = [fields(schema, "transfer_offer", w[f"offers[{k}]/offer"][1])[0] for k in range(n)]
    idx = Counter(o["index"] for o in offers)
    if any(c > 1 for c in idx.values()):
        problems.append("transfer.dat: two offers share an index")
    by_index = {o["index"]: o for o in offers}
    fut = fields(schema, "future_transfer", w["future_transfers"][1])
    for f in fut:
        o = by_index.get(f["offer"])
        if not o or o["state"] != 19:
            problems.append(f"transfer.dat: future transfer names offer {f['offer']}, not in state 19")
    agreed = {o["index"] for o in offers if o["state"] == 19}
    if agreed != {f["offer"] for f in fut}:
        problems.append(f"transfer.dat: state 19 offers {sorted(agreed)[:5]} and future transfers differ")
    info = fields(schema, "transfer_staff_info", w["staff_info"][1])
    per = Counter(o["player"] for o in offers)
    off = [s for s, i in enumerate(info) if i["offers"] != per.get(s, 0)]
    if off:
        problems.append(f"transfer.dat: staff_info offers differs for staff {off[:5]}")
    return f"{n} offers, {len(fut)} agreed future transfers, {w['work_permits'][2]} work permits"


def main(argv):
    schema_path = os.path.join(REPO, "packaging", "schema.json")
    if "--schema" in argv:
        k = argv.index("--schema")
        schema_path = argv[k + 1]
        del argv[k:k + 2]
    if len(argv) != 2:
        print(__doc__)
        return 2
    save = argv[1]
    if not os.path.exists(save):   # the fixtures folder of tests/fixtures/fixtures.py (DEFAULT_DIR)
        save = os.path.join(os.environ.get("FIXTURES_DIR", "/Users/max/Projects/cm0102/test-fixtures"), save)
    if not os.path.exists(save):
        print(f"SKIP  {argv[1]} is missing")
        return SKIP
    schema = json.load(open(schema_path))
    sav = savfile.Sav(save)
    gen = sav.read_member("general.dat")
    version = abs(struct.unpack_from("<i", gen, 0)[0])
    failures = 0
    for part, desc in schema["save"]["walked_parts"].items():
        problems = []
        if version < desc["min_data_version"]:
            print(f"note  {part}: data version {version:#x} is below {desc['min_data_version']:#x}")
            continue
        try:
            w = walk(schema, part, sav, sav.read_member(part))
            seen = {}
            for name, (record, _, n) in w.items():
                if record:
                    key = re.sub(r"\[\d+\]", "[]", name)
                    seen[key] = seen.get(key, 0) + n
            empty = sorted(k for k, n in seen.items() if n == 0)
            if empty:   # the save tests no record of these sections
                print(f"note  {part}: no rows in {', '.join(empty)}")
            if part == "injury.dat":
                line = check_injury(schema, w, problems)
            elif part == "discipline.dat":
                line = check_discipline(schema, w, bodies_of(schema, part, sav), problems)
            else:
                line = check_transfer(schema, w, problems)
        except (ValueError, KeyError, IndexError, struct.error) as e:
            problems.append(f"{type(e).__name__}: {e}")
            line = "not read"
        if problems:
            failures += 1
            print(f"FAIL  {part}: {line}")
            for p in problems[:20]:
                print(f"      {p}")
        else:
            print(f"ok    {part}: {line}")
    print("PASS" if not failures else f"FAIL: {failures} parts")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
