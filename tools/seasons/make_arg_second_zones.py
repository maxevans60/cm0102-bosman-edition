#!/usr/bin/env python3
"""Makes src/recomp_rt/win/season_arg_second_table.c: the zones and the inter-zone derby pairs of the Argentine second
division (0.7.4 slice 20, item S19).

Usage:
    python3 -I tools/seasons/make_arg_second_zones.py [--check]

Input: docs/research/arg-zones-0.7.4/second.tsv (season, zone, derby, club, db_club_id, db_club, source). The season is
the rules row (2023/24 is the 2024 season). Two clubs of one derby number above 0 are a pair, one in each zone. Each club
is written with its database id and its long name (club.dat +4). --check exits with code 1 when the committed file
differs (ctest arg_second_zones).
"""
import argparse
import collections
import csv
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
TSV = os.path.join(ROOT, "docs", "research", "arg-zones-0.7.4", "second.tsv")
TRANSITION = 1      # SEASON_ARG_TRANSITION of season_arg_cal.h: the zones of 2014 are no list of a later row
OUT = os.path.join(ROOT, "src", "recomp_rt", "win", "season_arg_second_table.c")


def c_str(s):
    b = s.encode("cp1252")
    if not b or len(b) > 51:
        raise SystemExit(f"make_arg_second_zones.py: name {s!r}")
    return '"' + "".join(chr(x) if 32 <= x < 127 and chr(x) not in '"\\' else f"\\{x:03o}" for x in b) + '"'


def make(path=TSV):
    with open(path, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))
    pairs = collections.defaultdict(list)
    for r in rows:
        if r["zone"] not in ("A", "B") or not r["source"]:
            raise SystemExit(f"make_arg_second_zones.py: {r}")
        if int(r["derby"]):
            pairs[(r["season"], r["derby"])].append(r["zone"])
    for k, z in pairs.items():
        if sorted(z) != ["A", "B"]:
            raise SystemExit(f"make_arg_second_zones.py: derby {k}: zones {z}")
    out = ["/* The zones and the derby pairs of the Argentine second division (season_sizes_arg.h). Made by",
           " * tools/seasons/make_arg_second_zones.py from docs/research/arg-zones-0.7.4/second.tsv: do not edit by hand. */",
           '#include "season_sizes_arg.h"', "", "const SeasonArgSecondZone season_arg_second_zone_table[] = {"]
    for r in rows:
        out.append(f"    {{{TRANSITION if r['season'] == '2014 transition' else r['season'][:4]}, '{r['zone']}', {r['derby']}, {r['db_club_id']}, {c_str(r['db_club'])}}},")
    out += ["};", f"const int season_arg_second_zone_count = {len(rows)};"]
    return "\n".join(out) + "\n"


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args(argv)
    text = make()
    if a.check:
        with open(OUT, encoding="utf-8") as f:
            if f.read() != text:
                print(f"make_arg_second_zones.py: {OUT} is not up to date", file=sys.stderr)
                return 1
        print("make_arg_second_zones.py: up to date")
        return 0
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print(f"make_arg_second_zones.py: wrote {OUT}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
