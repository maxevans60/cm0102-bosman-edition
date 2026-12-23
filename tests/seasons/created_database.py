#!/usr/bin/env python3
"""Writes a test database with the records of created competitions (Bosman Editor G6-2; docs/format-file.md).

Usage:
    python3 -I tests/seasons/created_database.py <data folder> <new folder> --add "<nation>|<record>|<clubs>" ...
        [--short <short name>] [--tag "<record>|<other record place>"]

The new folder gets the .dat files of the data folder (index.dat included). For each --add, nation_comp.dat gets one
record after its last record, and index.dat its new count: the record of a created competition as Bosman Editor writes
it (the spec's decision G6-D2). It is laid out as the game's own new records (season_comps.c grow): all zero, the id
its place in the competition records (the club comps, then the nation comps), the long name at +4, the short name at
+0x38, the continent, nation and colour ids (+0x59, +0x5d, +0x61, +0x65) of the nation's highest division, and a level
(+0x69) one below the lowest level of the nation's divisions, so it counts as the nation's last division. Then <clubs>
clubs of the nation that hold no division (club +0x57 not a record) get the record as their division (club +0x57), as
the editor gives clubs to a created league (G6-D13). A cup takes 0 clubs.

--tag gives the first club of a record a group or zone tag (club +0x60) of another record: a planted fault (a club of
another division). The same --add twice makes two records of one nation and name (another planted fault).

Prints one line for each record: its place, nation, name and clubs. Exit 0, or 2 with a reason.
"""
import os
import shutil
import struct
import sys

COMP, CLUB, NATION = 107, 581, 290


def entries(index):
    """{table id: [at, file, count, offset]} of index.dat."""
    out = {}
    for at in range(8, len(index) - 66, 67):
        tid, count, offset = struct.unpack_from("<iii", index, at + 51)
        out.setdefault(tid, [at, index[at:at + 51].split(b"\0")[0].decode("latin-1"), count, offset])
    return out


def name(rec):
    return rec[4:55].split(b"\0")[0]


def main(argv):
    if len(argv) < 3 or "--add" not in argv:
        print(__doc__)
        return 2
    src, dst = argv[0], argv[1]
    adds, tags, short = [], [], None
    k = 2
    while k < len(argv):
        if argv[k] in ("--add", "--tag", "--short") and k + 1 < len(argv):
            {"--add": adds, "--tag": tags}.get(argv[k], []).append(argv[k + 1])
            if argv[k] == "--short":
                short = argv[k + 1]
            k += 2
        else:
            print(f"created_database.py: unknown argument {argv[k]}")
            return 2
    if os.path.exists(dst):
        print(f"created_database.py: {dst} exists")
        return 2
    os.makedirs(dst)
    for f in sorted(os.listdir(src)):
        if f.lower().endswith(".dat") and os.path.isfile(os.path.join(src, f)):
            shutil.copyfile(os.path.join(src, f), os.path.join(dst, f))
    index = bytearray(open(os.path.join(dst, "index.dat"), "rb").read())
    e = entries(index)
    read = lambda tid: bytearray(open(os.path.join(dst, e[tid][1]), "rb").read())  # noqa: E731
    nations = read(4)
    nation_names = [name(nations[e[4][3] + i * NATION:]) for i in range(e[4][2])]
    club_comps = read(12)
    cc = [club_comps[e[12][3] + i * COMP:e[12][3] + (i + 1) * COMP] for i in range(e[12][2])]
    nc_file = read(16)
    clubs = read(0)
    total = e[12][2] + e[16][2]
    places = {}
    for spec in adds:
        try:
            nation, record, nclubs = spec.split("|")
            nclubs = int(nclubs)
        except ValueError:
            print(f"created_database.py: --add {spec!r} is not nation|record|clubs")
            return 2
        nat = nation.encode("cp1252")
        if nat not in nation_names:
            print(f"created_database.py: no nation {nation}")
            return 2
        nid = nation_names.index(nat)
        divisions = [r for r in cc if struct.unpack_from("<i", r, 0x5d)[0] == nid]
        if not divisions:
            print(f"created_database.py: {nation} has no division")
            return 2
        top = max(divisions, key=lambda r: struct.unpack_from("<h", r, 0x69)[0])
        low = min(struct.unpack_from("<h", r, 0x69)[0] for r in divisions)
        place = e[12][2] + e[16][2]
        rec = bytearray(COMP)
        struct.pack_into("<i", rec, 0, place)
        rec[4:4 + 51] = record.encode("cp1252")[:50].ljust(51, b"\0")
        rec[0x38:0x38 + 26] = (short or record).encode("cp1252")[:25].ljust(26, b"\0")
        rec[0x59:0x69] = top[0x59:0x69]
        if low <= 0:        # the record's level must be below every division of the nation (docs/format-file.md)
            print(f"created_database.py: {nation} has a division of level {low}, so no level lies below it")
            return 2
        struct.pack_into("<h", rec, 0x69, low - 1)
        at = e[16][3] + e[16][2] * COMP
        nc_file[at:at] = rec
        for t in e.values():                    # later tables of the same file move with the record
            if t[1] == e[16][1] and t[3] > e[16][3]:
                t[3] += COMP
                struct.pack_into("<i", index, t[0] + 59, t[3])
        e[16][2] += 1
        struct.pack_into("<i", index, e[16][0] + 55, e[16][2])
        total += 1
        given = []
        for i in range(e[0][2]):
            at = e[0][3] + i * CLUB
            if len(given) == nclubs:
                break
            div = struct.unpack_from("<i", clubs, at + 0x57)[0]
            if struct.unpack_from("<i", clubs, at + 0x53)[0] == nid and not 0 <= div < place:
                struct.pack_into("<i", clubs, at + 0x57, place)
                given.append(at)
        if len(given) < nclubs:
            print(f"created_database.py: {nation} has {len(given)} clubs with no division, not {nclubs}")
            return 2
        places.setdefault(record, (place, given))
        print(f"record\t{place}\t{nation}\t{record}\t{len(given)} clubs\tlevel {max(low - 1, 0)}")
    for spec in tags:
        record, other = spec.split("|")
        place, given = places[record]
        struct.pack_into("<i", clubs, given[0] + 0x60, int(other))
        print(f"tag\t{record}\t{int(other)}")
    open(os.path.join(dst, e[16][1]), "wb").write(nc_file)
    open(os.path.join(dst, e[0][1]), "wb").write(clubs)
    open(os.path.join(dst, "index.dat"), "wb").write(index)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
