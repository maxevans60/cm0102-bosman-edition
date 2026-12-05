#!/usr/bin/env python3
"""Finds the careers of the November 2007 and September 2008 databases that the Update Team did not update for the
season before their start, and gives each the career from the first later Update Team database that holds that
season (data reports of 5 December 2026, tests/audit/cross_season.py).

Usage:
    python3 -I tools/seasons/career_rows.py <folder of databases> [--write]

The folder holds the database folders of rules_report_check.SEASON_DATABASES names (test-fixtures/databases). All
databases used are Update Team databases (their permission; the credit of season_screen.c). A target holds many
careers as the data of the season before wrote them: they end one season early, and the shift of season_dates.c shows
them a year late with no row of the last season (November 2007, Ballack: 2006 FC Bayern München, which is 2005/06).

The targets and, in order, the later databases that may give a career:
    November 2007 (2007/08, last season 2006/07): September 2008, September 2009, September 2010 ODB,
                  September 2011 ODB, September 2012
    September 2008 (2008/09, last season 2007/08): September 2009, September 2010 ODB, September 2011 ODB,
                  September 2012
Only players (staff with player data) count. A career of a target takes the rows of the first later database (a source) for which all of these hold:
- the person is one person in both files: first and second name, the day of birth within one day and the year of
  birth apart by the difference of the birth shifts (databases-date-shifts.tsv), and no other person of the target
  has the same;
- the source rewrote the career: its rows (year, club, appearances, goals) differ from the target's and from the
  last source before it that holds the person, and it does not keep them at the 3.9.68 years (the careers bitmap
  of databases-date-shifts-careers.tsv);
- the source holds a row of the last season with appearances;
- every club of the rows taken is a club of the target (by name and nation name).
A source that fails one rule gives nothing and the next one is tried. A career whose rows of the last season already
match the source (club, appearances, goals) stays. The new career: the target's rows of the seasons before the first
season of the source rows, then the source rows up to the last season. No row after the last season comes in. Years
are real start years (2006 = 2006/07): the file year plus the careers shift, or the file year for a kept career.

--write writes docs/research/careers-2007/careers.tsv (by database, then person) and counts.tsv. Without it the
counts are printed. The counts give, for the people of each target with no row of the last season, why a career
stays: no later database holds the person (retired or left the data), or none of them holds an updated career with
the last season, or a club of the rows is not in the target.
"""
import collections
import csv
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(HERE, "own_db"))
sys.path.insert(0, os.path.join(ROOT, "tests", "seasons"))
import cmdb  # noqa: E402

OUT = os.path.join(ROOT, "docs", "research", "careers-2007")
SHIFTS = os.path.join(ROOT, "docs", "research", "rules-0.6.0", "databases-date-shifts.tsv")
KEPT = os.path.join(ROOT, "docs", "research", "rules-0.6.0", "databases-date-shifts-careers.tsv")
LATER = ["September 2008", "September 2009", "September 2010 ODB", "September 2011 ODB", "September 2012"]
TARGETS = [("November 2007", 2007, LATER), ("September 2008", 2008, LATER[1:])]


def shifts():
    with open(SHIFTS, newline="", encoding="utf-8") as f:
        return {r["database"]: r for r in csv.DictReader(f, delimiter="\t")}


def kept_bits(name):
    with open(KEPT, encoding="utf-8") as f:
        for line in f:
            p = line.rstrip("\n").split("\t")
            if p[0] == name:
                return bytes.fromhex(p[2])
    return b""


def is_kept(bits, row):
    return row // 8 < len(bits) and bits[row // 8] >> (row % 8) & 1


def folder_of(databases, name):
    import rules_report_check as rrc
    names = sorted(n for n in os.listdir(databases) if n == name or n.startswith(name + " "))
    if not names:
        raise SystemExit(f"career_rows.py: no folder {name!r} in {databases}")
    return rrc.data_folder(os.path.join(databases, names[0]))


class Db:
    def __init__(self, databases, name, table):
        row = table[name]
        self.name, self.birth, self.careers_shift = name, int(row["birth"]), int(row["staff_history"])
        F = cmdb.Folder(folder_of(databases, name))
        staff, _ = cmdb.staff_view(F)
        nations = {struct.unpack_from("<i", r, 0)[0]: cmdb.cstr(r, 4, 51) for r in F.rows(4)}
        self.clubs = {}
        for tid in (0, 1):
            for r in F.rows(tid):
                self.clubs[struct.unpack_from("<i", r, 0)[0]] = (
                    cmdb.cstr(r, 4, 51), nations.get(struct.unpack_from("<i", r, 0x53)[0], ""))
        bits = kept_bits(name)
        careers = collections.defaultdict(list)
        for r in F.rows(17):
            _, who, year, club = struct.unpack_from("<iiHi", r, 0)
            careers[who].append((year, club, r[0x0e], r[0x0f], r[0x10]))
        self.people = collections.defaultdict(list)
        for i, s in enumerate(staff):
            s["kept"] = bool(is_kept(bits, i))
            s["careers"] = sorted(careers.get(s["id"], []))
            sh = 0 if s["kept"] else self.careers_shift
            s["real"] = [(y + sh, c, lo, ap, gl) for y, c, lo, ap, gl in s["careers"]]
            s["rows"] = [(y + sh, self.clubs.get(c, ("",))[0], ap, gl) for y, c, lo, ap, gl in s["careers"]]
            self.people[(cmdb.norm(s["first"]), cmdb.norm(s["second"]))].append(s)

    def find(self, key, p, birth_diff):
        hits = [q for q in self.people.get(key, []) if abs(q["dob"][0] - p["dob"][0]) <= 1
                and q["dob"][1] == p["dob"][1] + birth_diff]
        return hits[0] if len(hits) == 1 else None


def plan_target(t, sources, last, c):
    club_of = {-1: -1}
    by_key = collections.defaultdict(list)
    for cid, k in t.clubs.items():
        by_key[k].append(cid)
    out = []
    for key, rows in t.people.items():
        if not key[1]:
            continue
        for p in rows:
            same = [o for o in rows if abs(o["dob"][0] - p["dob"][0]) <= 1 and o["dob"][1] == p["dob"][1]]
            if len(same) != 1 or p["dob"][1] <= 1900 or p["np"] < 0:      # players only (player data)
                continue
            has_last = any(y == last and ap for y, _, ap, _ in p["rows"])
            c[f"{t.name}: players"] += 1
            if not has_last:
                c[f"{t.name}: no row of {last} with appearances"] += 1
            found, why, before = None, "no later database holds the person", [r for r in p["rows"]]
            raw_before = [r[:2] + r[3:] for r in p["careers"]]
            for s in sources:
                q = s.find(key, p, t.birth - s.birth)
                if q is None:
                    continue
                if why == "no later database holds the person":
                    why = "no later database has an updated career with the last season"
                raw = [r[:2] + r[3:] for r in q["careers"]]
                theirs = [r for r in q["rows"] if r[0] == last and r[2]]
                if q["kept"] or not q["careers"] or raw == raw_before or not theirs:
                    raw_before = raw if q["careers"] else raw_before
                    continue
                raw_before = raw
                if any(r in p["rows"] for r in theirs):
                    why = "already right"
                    break
                take = [r for r in q["real"] if r[0] <= last]
                mapped = {}
                for cl in {r[1] for r in take}:
                    m = club_of.get(cl) if cl == -1 else by_key.get(s.clubs.get(cl, ("", "")), [])
                    mapped[cl] = m if cl == -1 else (m[0] if len(m) == 1 else None)
                if any(v is None for v in mapped.values()):
                    why = "a club of the rows is not in the target"
                    continue
                found = (s, take, mapped)
                break
            if found is None:
                if not has_last:
                    c[f"{t.name}: stays without {last}: {why}"] += 1
                if why == "already right":
                    c[f"{t.name}: already right"] += 1
                continue
            s, take, mapped = found
            first = min(r[0] for r in take)
            new = [r for r in p["real"] if r[0] < first] + [(y, mapped[cl], lo, ap, gl) for y, cl, lo, ap, gl in take]
            c[f"{t.name}: career from {s.name}"] += 1
            c[f"{t.name}: of them no career in the target"] += not p["careers"]
            out.append((p, sorted(new)))
    out.sort(key=lambda x: x[0]["id"])
    return out


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    table = shifts()
    dbs = {}
    for name in ["November 2007"] + LATER:
        dbs[name] = Db(argv[1], name, table)
    c = collections.Counter()
    plans = []
    for name, season, later in TARGETS:
        plans.append((dbs[name], season, plan_target(dbs[name], [dbs[x] for x in later], season - 1, c)))
    for k in sorted(c):
        print(f"{k}: {c[k]}")
    if "--write" in argv:
        os.makedirs(OUT, exist_ok=True)
        with open(os.path.join(OUT, "careers.tsv"), "w", encoding="utf-8", newline="") as f:
            f.write("database\tseason\tstaff_id\tname\tyear\tclub_id\tclub\tloan\tapps\tgoals\n")
            for t, season, out in plans:
                for p, rows in out:
                    name = " ".join(x for x in (p["first"], p["second"]) if x) + \
                        (f" ({p['common']})" if p["common"] else "")
                    for y, cl, lo, ap, gl in rows:
                        f.write(f"{t.name}\t{season}\t{p['id']}\t{name}\t{y}\t{cl}\t{t.clubs.get(cl, ('',))[0]}\t"
                                f"{lo}\t{ap}\t{gl}\n")
        with open(os.path.join(OUT, "counts.tsv"), "w", encoding="utf-8", newline="") as f:
            f.write("count\tvalue\n")
            for k in sorted(c):
                f.write(f"{k}\t{c[k]}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
