#!/usr/bin/env python3
"""Change the first, second or common name of people in a CM 01/02 saved game, and write the result as a new .sav file.

Usage:
    python3 tools/save/edit_names.py <in.sav> --show <staff row> [<staff row> ...]
    python3 tools/save/edit_names.py <in.sav> --club "<club name>"
    python3 tools/save/edit_names.py <in.sav> <out.sav> --set <staff row> <first|second|common> "<name>" [--set ...]
        [--bad-id] [--short-part]

A research tool of the names-in-a-save research (docs/research/2026-12-23-names-in-a-save.md). It never changes the
input file, and it stops if the output file exists. The name is windows-1252 text of at most 50 bytes.

What it does (cm0102.exe 3.9.68):
- A person's name is three links in staff.dat (staff +4 first, +8 second, +0xc common): the row of first_names.dat,
  second_names.dat and common_names.dat, each a table of 60-byte rows (text +0, its own row +0x33, nation +0x37, weight
  +0x3b). The load makes them pointers (0x5315a0, 0x532730) and the save writes the row's +0x33 back (0x52e434,
  0x52e44e, 0x52e468), so the +0x33 of a row must be its row.
- A name that a row holds already (the same bytes, any nation): the tool changes the link only.
- A new name: in a save whose table holds the rows that real_new_players reserves (nation -3208032), the tool writes
  the next free reserved row, with the same searches as the game (name_rows_find and name_rows_row of
  src/recomp_rt/win/name_rows_rule.c). Else it adds a row at the end
  of the table, after the human managers' rows: row = the old count, nation -1 (no nation, so the name index 0x539750
  of every nation stays), weight 1. The entry of the table in the save's index.dat gets the new count (+0x37), and the
  part grows by 60 bytes. The load reads the count of index.dat (0x550860), never the size of the part.
- --bad-id writes a wrong +0x33 into an added row, and --short-part leaves the count of index.dat one above the rows
  of the part: the two faults that the research shows the game's own reaction to.

--show prints the names of staff rows, --club the squad of a club with each staff row.
"""
import argparse
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import savfile  # noqa: E402

STAFF_SIZE = 0x6E
CLUB_SIZE = 0x245
NAME_SIZE = 0x3C
NAME_TEXT = 51
NAME_ID, NAME_NATION, NAME_WEIGHT = 0x33, 0x37, 0x3B
RESERVED_NATION = -3208032          # name_rows_rule.h NAME_ROWS_NATION
MANAGER_ROWS = 16
INDEX_HEADER, INDEX_ENTRY, INDEX_ENTRIES = 8, 67, 22
ENTRY_TABLE, ENTRY_COUNT, ENTRY_FORMAT = 51, 55, 63

# kind: (staff link offset, part, table id of index.dat)
KINDS = {"first": (4, "first_names.dat", 13), "second": (8, "second_names.dat", 14),
         "common": (12, "common_names.dat", 15)}


def s32(b, at):
    return struct.unpack_from("<i", b, at)[0]


def text_of(row):
    return row[:NAME_TEXT].split(b"\0")[0]


class Names:
    """The save's name tables, staff.dat and index.dat, read and changed in memory."""

    def __init__(self, sav):
        self.sav = sav
        self.index = bytearray(sav.read_member("index.dat"))
        self.staff = bytearray(sav.read_member("staff.dat"))
        self.tables, self.changed = {}, set()
        for kind, (_, part, tid) in KINDS.items():
            at = self.entry(tid)
            count = s32(self.index, at + ENTRY_COUNT)
            data = bytearray(sav.read_member(part))
            if s32(self.index, at + ENTRY_FORMAT) != 1 or len(data) < count * NAME_SIZE:
                raise SystemExit(f"{part}: index.dat says {count} rows of format "
                                 f"{s32(self.index, at + ENTRY_FORMAT)}, the part holds {len(data)} bytes")
            self.tables[kind] = data[:count * NAME_SIZE]

    def entry(self, tid):
        for k in range(INDEX_ENTRIES):
            at = INDEX_HEADER + k * INDEX_ENTRY
            if s32(self.index, at + ENTRY_TABLE) == tid and self.index[at]:
                return at
        raise SystemExit(f"index.dat has no entry of table id {tid}")

    def rows(self, kind):
        return len(self.tables[kind]) // NAME_SIZE

    def row(self, kind, r):
        return self.tables[kind][r * NAME_SIZE:(r + 1) * NAME_SIZE]

    def name(self, kind, r):
        return text_of(self.row(kind, r)).decode("cp1252", "replace") if 0 <= r < self.rows(kind) else ""

    def person(self, staff_row):
        rec = self.staff[staff_row * STAFF_SIZE:(staff_row + 1) * STAFF_SIZE]
        return {k: s32(rec, off) for k, (off, _, _) in KINDS.items()}

    def label(self, staff_row):
        p = self.person(staff_row)
        return {k: (p[k], self.name(k, p[k])) for k in KINDS}

    def reserved(self, kind, r):
        return s32(self.tables[kind], r * NAME_SIZE + NAME_NATION) == RESERVED_NATION

    def blank(self, kind, r):
        return not self.tables[kind][r * NAME_SIZE]

    def reserve(self, kind):
        """(from, free, end) of name_rows_find (name_rows_rule.c): binary searches, as the game does. from == end: no
        reserved rows."""
        end = max(self.rows(kind) - MANAGER_ROWS, 0)
        lo, hi = 0, end
        while lo < hi:
            mid = lo + (hi - lo) // 2
            if self.reserved(kind, mid):
                hi = mid
            else:
                lo = mid + 1
        first = lo
        if first == end:
            return None
        lo, hi = first + 1, end
        while lo < hi:
            mid = lo + (hi - lo) // 2
            if self.blank(kind, mid):
                hi = mid
            else:
                lo = mid + 1
        free = first if lo == first + 1 and self.blank(kind, first) else lo
        return first, free, end

    def empty_row(self, kind, end):
        return next((r for r in range(end) if self.blank(kind, r)), -1)

    def use(self, kind, text, bad_id=False):
        """The row of text, written if no row holds it, as name_rows_row does with a reserve. Returns (row, how)."""
        t = self.tables[kind]
        res = self.reserve(kind)
        if res and bad_id:
            raise SystemExit(f"{kind} names: --bad-id needs a table with no reserved rows (it changes an added row)")
        if res:
            first, free, end = res
            for r in range(free):
                if text_of(self.row(kind, r)) == text:
                    return r, "row that holds the name"
            # The first blank row of a table is its empty name: a new name never takes it.
            row = free + 1 if free == self.empty_row(kind, end) else free
            if row >= end:
                raise SystemExit(f"{kind} names: no free reserved row")
            at = row * NAME_SIZE
            t[at:at + NAME_TEXT] = text.ljust(NAME_TEXT, b"\0")
            self.changed.add(kind)
            return row, "free reserved row"
        for r in range(self.rows(kind)):
            if text_of(self.row(kind, r)) == text:
                return r, "row that holds the name"
        r = self.rows(kind)
        row = bytearray(NAME_SIZE)
        row[:len(text)] = text
        struct.pack_into("<iiB", row, NAME_ID, r + 1000 if bad_id else r, -1, 1)
        t += row
        self.changed.add(kind)
        return r, "new row at the end"

    def link(self, staff_row, kind, r):
        struct.pack_into("<i", self.staff, staff_row * STAFF_SIZE + KINDS[kind][0], r)
        self.changed.add("staff")

    def write(self, short_part=False):
        for kind in self.changed - {"staff"}:
            _, part, tid = KINDS[kind]
            count = self.rows(kind)
            struct.pack_into("<i", self.index, self.entry(tid) + ENTRY_COUNT, count + (1 if short_part else 0))
            self.sav.write_member(part, bytes(self.tables[kind]), resize=True)
        if self.changed - {"staff"}:
            self.sav.write_member("index.dat", bytes(self.index))
        if "staff" in self.changed:
            self.sav.write_member("staff.dat", bytes(self.staff))


def club_squad(sav, names, club):
    clubs = sav.read_member("club.dat")
    for row in range(len(clubs) // CLUB_SIZE):
        rec = clubs[row * CLUB_SIZE:(row + 1) * CLUB_SIZE]
        if text_of(rec[4:]).decode("cp1252").lower() == club.lower():
            squad = [s32(rec, 0xD7 + 4 * i) for i in range(50)]
            return [s for s in squad if s >= 0]
    raise SystemExit(f"no club {club!r}")


def encode(name):
    try:
        b = name.encode("cp1252")
    except UnicodeEncodeError:
        raise SystemExit(f"the name {name!r} holds a character that windows-1252 lacks")
    if b"\0" in b or not b:
        raise SystemExit(f"the name {name!r} is empty or holds a 0 byte")
    if len(b) >= NAME_TEXT:
        raise SystemExit(f"the name {name!r} is longer than 50 bytes")
    return b


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("save")
    ap.add_argument("out", nargs="?")
    ap.add_argument("--show", nargs="+", type=int)
    ap.add_argument("--club")
    ap.add_argument("--set", nargs=3, action="append", metavar=("STAFF", "KIND", "NAME"), default=[])
    ap.add_argument("--bad-id", action="store_true")
    ap.add_argument("--short-part", action="store_true")
    a = ap.parse_args(argv)
    sav = savfile.Sav(a.save)
    names = Names(sav)
    for kind in KINDS:
        res = names.reserve(kind)
        print(f"{kind} names: {names.rows(kind)} rows" +
              (f", reserved rows {res[0]} to {res[2] - 1}, first free {res[1]}" if res else ", no reserved rows"))
    if a.club:
        for s in club_squad(sav, names, a.club):
            print(s, {k: v[1] for k, v in names.label(s).items()})
    for s in a.show or []:
        print(s, names.label(s) if 0 <= s < len(names.staff) // STAFF_SIZE else "no such staff row")
    if not a.set:
        return 0
    if not a.out or os.path.exists(a.out):
        print("give an output file that does not exist")
        return 2
    staff_rows = len(names.staff) // STAFF_SIZE
    for staff, kind, text in a.set:
        if kind not in KINDS:
            print(f"no kind {kind}: first, second or common")
            return 2
        if not (staff.isascii() and staff.isdigit()) or int(staff) >= staff_rows:
            print(f"no staff row {staff}: the save has {staff_rows}")
            return 2
        before = names.label(int(staff))[kind]
        r, how = names.use(kind, encode(text), a.bad_id)
        names.link(int(staff), kind, r)
        print(f"staff {staff} {kind}: {before[1]!r} (row {before[0]}) -> {text!r} (row {r}, {how})")
    names.write(a.short_part)
    sav.save(a.out)
    print(f"wrote {a.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
