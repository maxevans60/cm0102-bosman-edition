#!/usr/bin/env python3
"""The Turkish people of every database, as C tables (src/recomp_rt/win/turkish_name.h, struct TurkishPeople).

Usage: make_people.py <data/turkish/people folder> <out .c>

One <database name>.tsv for each database (the names of the table in seasons_table.c). Each row: stored first,
second and common name, the birth day of the year from 0, the stored birth year, the Turkish first, second and
common name, in UTF-8. The tables hold game bytes (code page 1252 with the six Turkish slots). A Turkish name has
the length of the stored name, so the game keeps its room. No pointer is in a table: an index of offsets and one
block of records, so the program loads only the pages that a search touches.
"""
import os
import struct
import sys

SLOTS = {"Ğ": 0x81, "ğ": 0x8D, "İ": 0x8F, "ı": 0x90, "Ş": 0x9D, "ş": 0xA4}


def game_bytes(text):
    return b"".join(bytes([SLOTS[c]]) if c in SLOTS else c.encode("cp1252") for c in text)


def c_literal(data, per_line=24):
    out, line = [], ""
    for b in data:
        piece = chr(b) if 32 <= b < 127 and b not in b'"\\?' else "\\%03o" % b
        if len(line) + len(piece) > per_line * 4:
            out.append('    "%s"' % line)
            line = ""
        line += piece
    out.append('    "%s"' % line)
    return "\n".join(out)


def table(path):
    people = {}
    with open(path, encoding="utf-8") as f:
        for number, line in enumerate(f, 1):
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            p = line.split("\t")
            if len(p) != 8:
                sys.exit("%s:%d: %d fields, not 8" % (path, number, len(p)))
            old, new = [game_bytes(v) for v in p[0:3]], [game_bytes(v) for v in p[5:8]]
            if [len(v) for v in old] != [len(v) for v in new]:
                sys.exit("%s:%d: a name changes its length: %s" % (path, number, p))
            day, year = int(p[3]), int(p[4])
            if not (0 <= day <= 365 and 0 <= year <= 3000):
                sys.exit("%s:%d: birth date %s %s" % (path, number, p[3], p[4]))
            key = (old[0], old[1], old[2], year, day)
            if key in people:
                sys.exit("%s:%d: person twice: %s" % (path, number, p[:5]))
            if any(b"\0" in v for v in old + new):
                sys.exit("%s:%d: a zero byte" % (path, number))
            people[key] = new
    return people


def main(folder, out):
    names = sorted(n[:-4] for n in os.listdir(folder) if n.endswith(".tsv"))
    with open(out, "w", encoding="ascii") as f:
        f.write('/* Made by tools/turkish/make_people.py from data/turkish/people. */\n#include "turkish_data.h"\n\n')
        for i, name in enumerate(names):
            people = table(os.path.join(folder, name + ".tsv"))
            blob, index = bytearray(), []
            for key in sorted(people):
                index.append(len(blob))
                blob += struct.pack("<HH", key[4], key[3]) + b"".join(v + b"\0" for v in key[:3] + tuple(people[key]))
            f.write("static const unsigned char records_%d[%d] =\n%s;\n" % (i, len(blob), c_literal(blob)))
            f.write("static const uint32_t index_%d[%d] = {\n" % (i, len(index) or 1))
            f.write(",\n".join(", ".join(str(v) for v in index[j:j + 12]) for j in range(0, len(index), 12)) or "0")
            f.write("\n};\n\n")
        f.write("const struct TurkishPeople turkish_people_tables[] = {\n")
        for i, name in enumerate(names):
            n = sum(1 for _ in open(os.path.join(folder, name + ".tsv"), encoding="utf-8") if _[0] != "#" and _.strip())
            f.write('    {"%s", index_%d, records_%d, %d},\n' % (name, i, i, n))
        f.write("};\nconst size_t turkish_people_table_count = %d;\n" % len(names))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
