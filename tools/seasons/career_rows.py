#!/usr/bin/env python3
"""Finds the careers of the November 2007 database that the Update Team did not update for 2006/07, and gives each its
career from the September 2008 database (data reports of 5 December 2026, tests/audit/cross_season.py).

Usage:
    python3 -I tools/seasons/career_rows.py <November 2007 folder> <September 2008 folder> [--write]

Both databases are Update Team databases (their permission; season_screen.c credits). The November 2007 file holds
many careers as the 2006 data wrote them: the rows end with 2005/06, and the shift of the database (+6) shows them a
year late with no 2006/07 row (Ballack: 2006 FC Bayern München 26/14, which is 2005/06). September 2008 rewrote most
of those careers and holds 2006/07 at the year of its own shift (+7).

A career of November 2007 takes the rows of September 2008 when all of these hold:
- the person is one person in both files: first and second name, the day of birth within one day and the year of
  birth one year apart in the file (the shifts 6 and 7), and no other person of November 2007 has the same;
- September 2008 rewrote the career (its rows differ from the November 2007 rows) and does not keep it at the
  3.9.68 years (the careers bitmap of databases-date-shifts-careers.tsv);
- September 2008 holds a row of 2006/07 with appearances, and November 2007 holds no row of 2006/07 with the same
  club, appearances and goals (a career that November 2007 updated stays);
- every club of the rows that come from September 2008 is a club of November 2007 (by name and nation name).
The new career: the November 2007 rows of the seasons before the first season of the September 2008 rows, then the
September 2008 rows up to 2006/07. Years are real start years (2006 = 2006/07, as season_dates.c gives them: the
file year plus the shift, or the file year for a kept career).

--write writes docs/research/careers-2007/careers.tsv (one line per row, by person) and summary.md; without it the
counts are printed.
"""
import collections
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(HERE, "own_db"))
import cmdb  # noqa: E402

OUT = os.path.join(ROOT, "docs", "research", "careers-2007")
KEPT = os.path.join(ROOT, "docs", "research", "rules-0.6.0", "databases-date-shifts-careers.tsv")
SHIFT_OLD, SHIFT_NEW = 6, 7         # databases-date-shifts.tsv: November 2007 and September 2008
LAST = 2006                         # the last season November 2007 should hold: 2006/07


def kept_bits(name):
    with open(KEPT, encoding="utf-8") as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if p[0] == name:
                return bytes.fromhex(p[2])
    return b""


def is_kept(bits, row):
    return row // 8 < len(bits) and bits[row // 8] >> (row % 8) & 1


def load(path, kept_name, shift):
    F = cmdb.Folder(path)
    staff, clubs = cmdb.staff_view(F)
    nations = {struct.unpack_from("<i", r, 0)[0]: cmdb.cstr(r, 4, 51) for r in F.rows(4)}
    club_key = {}
    for tid in (0, 1):
        for r in F.rows(tid):
            cid = struct.unpack_from("<i", r, 0)[0]
            club_key[cid] = (cmdb.cstr(r, 4, 51), nations.get(struct.unpack_from("<i", r, 0x53)[0], ""))
    rows_of = {s["id"]: i for i, s in enumerate(staff)}
    bits = kept_bits(kept_name)
    careers = collections.defaultdict(list)
    for r in F.rows(17):
        _, who, year, club = struct.unpack_from("<iiHi", r, 0)
        careers[who].append([year, club, r[0x0e], r[0x0f], r[0x10]])
    people = collections.defaultdict(list)
    for s in staff:
        kept = is_kept(bits, rows_of[s["id"]])
        s["kept"] = kept
        s["careers"] = sorted(careers.get(s["id"], []))
        s["real"] = [(y if kept else y + shift, c, lo, ap, gl) for y, c, lo, ap, gl in s["careers"]]
        people[(cmdb.norm(s["first"]), cmdb.norm(s["second"]))].append(s)
    return people, club_key


def plan(old_path, new_path):
    old, old_clubs = load(old_path, "November 2007", SHIFT_OLD)
    new, new_clubs = load(new_path, "September 2008", SHIFT_NEW)
    club_of = {-1: -1}               # a row with no club stays one
    by_key = collections.defaultdict(list)
    for cid, k in old_clubs.items():
        by_key[k].append(cid)
    for cid, k in new_clubs.items():
        if len(by_key.get(k, [])) == 1:
            club_of[cid] = by_key[k][0]
    c = collections.Counter()
    out = []
    for key, rows in old.items():
        if not key[1] or key not in new:
            continue
        for p in rows:
            same = [o for o in rows if abs(o["dob"][0] - p["dob"][0]) <= 1 and o["dob"][1] == p["dob"][1]]
            hits = [q for q in new[key] if abs(q["dob"][0] - p["dob"][0]) <= 1 and q["dob"][1] == p["dob"][1] - 1]
            if len(same) == 1 and len(hits) == 1 and p["dob"][1] > 1900:
                take_one(p, hits[0], c, out, old_clubs, new_clubs, club_of)
    out.sort(key=lambda t: t[0]["id"])
    return c, out


def take_one(p, q, c, out, old_clubs, new_clubs, club_of):
    """Adds the new career of person p (November 2007) from person q (September 2008) to out when the rules hold."""
    c["matched"] += 1
    if q["kept"] or not q["careers"] or [r[:5] for r in q["careers"]] == [r[:5] for r in p["careers"]]:
        return
    c["rewritten in September 2008"] += 1
    mine = [(y, ap, gl, old_clubs.get(cl, ("",))[0]) for y, cl, lo, ap, gl in p["real"] if y == LAST]
    theirs = [(y, ap, gl, new_clubs.get(cl, ("",))[0]) for y, cl, lo, ap, gl in q["real"] if y == LAST and ap]
    if not theirs:
        return
    if any(t in mine for t in theirs):
        c["2006/07 already in November 2007"] += 1
        return
    take = [r for r in q["real"] if r[0] <= LAST]
    if any(r[1] not in club_of for r in take):
        c["a club not in November 2007"] += 1
        return
    first = min(r[0] for r in take)
    rows = [(y, cl, lo, ap, gl) for y, cl, lo, ap, gl in p["real"] if y < first]
    rows += [(y, club_of[cl], lo, ap, gl) for y, cl, lo, ap, gl in take]
    c["career from September 2008"] += 1
    c["of them no career in November 2007"] += not p["careers"]
    c["of them November 2007 kept at the 3.9.68 years"] += bool(p["kept"])
    out.append((p, sorted(rows), old_clubs))


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    c, out = plan(argv[1], argv[2])
    for k, v in c.items():
        print(f"{k}: {v}")
    print(f"rows: {sum(len(r) for _, r, _ in out)}")
    if "--write" in argv:
        os.makedirs(OUT, exist_ok=True)
        with open(os.path.join(OUT, "careers.tsv"), "w", encoding="utf-8", newline="") as f:
            f.write("staff_id\tname\tyear\tclub_id\tclub\tloan\tapps\tgoals\n")
            for p, rows, clubs in out:
                name = " ".join(x for x in (p["first"], p["second"]) if x) + (f" ({p['common']})" if p["common"] else "")
                for y, cl, lo, ap, gl in rows:
                    f.write(f"{p['id']}\t{name}\t{y}\t{cl}\t{clubs.get(cl, ('',))[0]}\t{lo}\t{ap}\t{gl}\n")
        with open(os.path.join(OUT, "counts.tsv"), "w", encoding="utf-8", newline="") as f:
            f.write("count\tvalue\n")
            for k, v in c.items():
                f.write(f"{k}\t{v}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
