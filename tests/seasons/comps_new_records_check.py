#!/usr/bin/env python3
"""The new competitions module (src/recomp_rt/win/season_comps.c) makes at most MAX_NEW new records in a game. Every
SeasonCompDef with `like` (its sixth field, a record that the data lacks) may need one. This check fails when the defs
with `like` are more than MAX_NEW, so that a later slice raises the limit before a def is dropped. It also fails when two defs share a record.

Usage: python3 tests/seasons/comps_new_records_check.py <source folder src/recomp_rt/win>
"""
import glob
import os
import re
import sys


def defs_with_like(folder):
    found = []
    for path in sorted(glob.glob(os.path.join(folder, "*.c"))):
        text = open(path, encoding="utf-8", errors="replace").read()
        for m in re.finditer(r"const SeasonCompDef (\w+) = \{(.*?)\};", text, re.S):
            fields = [f.strip() for f in re.split(r",(?![^(]*\))", m.group(2))]
            if len(fields) > 5 and fields[5] not in ("NULL", "0"):
                found.append(f"{os.path.basename(path)}:{m.group(1)}")
    return found


def records(folder):
    """The record of each def (its third field, a macro of the same file resolved): {record: [defs]}."""
    found = {}
    for path in sorted(glob.glob(os.path.join(folder, "*.c"))):
        text = open(path, encoding="utf-8", errors="replace").read()
        names = dict(re.findall(r'#define (\w+) ("[^"]*")', text))
        for m in re.finditer(r"const SeasonCompDef (\w+) = \{(.*?)\};", text, re.S):
            fields = [f.strip() for f in re.split(r',(?=(?:[^"]*"[^"]*")*[^"]*$)', " ".join(m.group(2).split()))]
            if len(fields) > 2:
                record = names.get(fields[2], fields[2])
                found.setdefault(record, []).append(f"{os.path.basename(path)}:{m.group(1)}")
    return found


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    folder = argv[1]
    text = open(os.path.join(folder, "season_comps.c"), encoding="utf-8").read()
    m = re.search(r"#define MAX_NEW (\d+)", text)
    if not m:
        print("FAIL: no MAX_NEW in season_comps.c")
        return 1
    limit, found = int(m.group(1)), defs_with_like(folder)
    if len(found) < 10:
        print(f"FAIL: only {len(found)} defs with like found; the pattern no longer matches the sources")
        return 1
    print(f"{len(found)} defs with like, MAX_NEW {limit}: {', '.join(found)}")
    if len(found) > limit:
        print(f"FAIL: {len(found)} defs may need a new record, but MAX_NEW is {limit}: raise it")
        return 1
    shared = {r: d for r, d in records(folder).items() if r.startswith('"') and len(d) > 1}
    if shared or len(records(folder)) < 10:
        print(f"FAIL: two defs share a record (a load gives its file to both): {shared}")
        return 1
    print("PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
