#!/usr/bin/env python3
"""Compares the players of two database folders as the files hold them (no game): the data side of the cross-season
audit (tests/audit/cross_season.py). Plays no game and changes no file.

Usage:
    python3 -I tests/audit/db_pair.py <older folder> <newer folder> [--shifts 5,6] [--examples 8] [--names a,b]

The shifts are the birth shifts of the two databases (season_dates_table.c): a real birth year is the year of the file
plus the shift. Without --shifts the script takes the most common difference of the raw birth years.

Players are matched by first, second and common name and the day of birth within one day. For each matched player:
    birth     the raw birth year difference against the shift difference (equal: right; 0 while the shifts differ:
              the newer file holds the older file's year, so the player is a year too young there)
    career    the raw career rows (year, club): the newer file should hold every row of the older one at the same
              offset as the births, and more; "identical" means the raw rows are the same, years included
    joined    the raw joined date
    position  the 11 ratings of the player data +0x0f; identical, or the best position changes
    copy      birth year, career, club and positions all as in the older file (the row was copied, not updated)
"""
import collections
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools", "seasons", "own_db"))
import cmdb  # noqa: E402

POS = ["GK", "SW", "D", "DM", "M", "AM", "FC", "WB", "R", "L", "C"]


def load(path):
    F = cmdb.Folder(path)
    staff, clubs = cmdb.staff_view(F)
    players = {struct.unpack_from("<i", r, 0)[0]: bytes(r[0x0f:0x1a]) for r in F.rows(10)}
    careers = collections.defaultdict(list)
    for r in F.rows(17):
        _, who, year, club = struct.unpack_from("<iiHi", r, 0)
        careers[who].append((year, clubs.get(club, str(club)), r[0x0e], r[0x0f], r[0x10]))
    by = collections.defaultdict(list)
    for s in staff:
        if s["np"] < 0 or s["np"] not in players:
            continue
        s["pos"] = players[s["np"]]
        s["careers"] = sorted(careers.get(s["id"], []))
        s["club_name"] = clubs.get(s["club"], "")
        by[(cmdb.norm(s["first"]), cmdb.norm(s["second"]), cmdb.norm(s["common"]))].append(s)
    return by


def match(a, b):
    out = []
    for k, rows in a.items():
        if len(rows) != 1 or k not in b or not k[1]:
            continue
        p = rows[0]
        hits = [q for q in b[k] if abs(q["dob"][0] - p["dob"][0]) <= 1]
        if len(hits) == 1 and p["dob"][1] > 1900 and hits[0]["dob"][1] > 1900:
            out.append((p, hits[0]))
    return out


def best(pos):
    m = max(pos[:7])
    return "/".join(POS[i] for i in range(7) if pos[i] == m)


def name(p):
    return f"{p['first']} {p['second']}" + (f" ({p['common']})" if p["common"] else "")


def fmt(c):
    return ", ".join(f"{y} {cl} ({ap}/{gl})" for y, cl, _, ap, gl in c[-4:]) or "-"


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    A, B = load(argv[1]), load(argv[2])
    pairs = match(A, B)
    diffs = collections.Counter(q["dob"][1] - p["dob"][1] for p, q in pairs)
    if "--shifts" in argv:
        sa, sb = (int(x) for x in argv[argv.index("--shifts") + 1].split(","))
        expect = sa - sb
    else:
        expect = diffs.most_common(1)[0][0]
    n_ex = int(argv[argv.index("--examples") + 1]) if "--examples" in argv else 8
    want = set(argv[argv.index("--names") + 1].split(",")) if "--names" in argv else set()
    c = collections.Counter()
    ex = collections.defaultdict(list)
    for p, q in pairs:
        c["matched"] += 1
        d = q["dob"][1] - p["dob"][1]
        tag = "right" if d == expect else "same raw year" if d == 0 else "other"
        c["birth " + tag] += 1
        pc = [(y, cl) for y, cl, *_ in p["careers"]]
        qc = [(y, cl) for y, cl, *_ in q["careers"]]
        if pc:
            c["with career"] += 1
            if p["careers"] == q["careers"]:
                c["career identical (years, clubs, apps, goals)"] += 1
            # rows of the older file that the newer one lacks, at the birth offset
            moved = {(y - expect, cl) for y, cl in pc} if expect else set(pc)
            lost = moved - set(qc)
            if lost and (set(pc) - set(qc)):
                c["career rows lost"] += 1
                if not qc:
                    c["career empty in newer"] += 1
                if len(ex["career"]) < n_ex:
                    ex["career"].append(f"{name(p)}: {fmt(p['careers'])} | {fmt(q['careers'])}")
            if qc and pc and max(y for y, _ in qc) - (-expect) <= max(y for y, _ in pc) and set(qc) <= set(pc):
                c["career not newer"] += 1
        # The offset of the career: the year difference that makes the most rows (club, apps, goals) agree. With the
        # shift difference (expect) the newer file holds the same seasons at the right years; at 0 it holds the older
        # file's rows at the older file's years, so after its own shift they lie a year late.
        if len(p["careers"]) >= 2 and len(q["careers"]) >= 2:
            seen = collections.Counter()
            qs = {(y, cl, ap, gl) for y, cl, _, ap, gl in q["careers"] if ap}
            for o in range(-3, 4):
                seen[o] = sum((y + o, cl, ap, gl) in qs for y, cl, _, ap, gl in p["careers"] if ap)
            o, hits = max(seen.items(), key=lambda kv: (kv[1], -abs(kv[0] - expect)))
            if hits >= 2:
                c["career offset measured"] += 1
                c[f"career offset {o:+d}" + (" (right)" if o == expect else " (older file's years)" if o == 0 else "")] += 1
                if o == 0 and len(ex["offset0"]) < n_ex:
                    ex["offset0"].append(f"{name(p)} ({q['club_name']}): {fmt(p['careers'])} | {fmt(q['careers'])}")
        if p["joined"] == q["joined"]:
            c["joined identical"] += 1
        if p["pos"] == q["pos"]:
            c["positions identical"] += 1
        elif best(p["pos"]) != best(q["pos"]):
            c["best position changes"] += 1
            if len(ex["position"]) < n_ex:
                ex["position"].append(f"{name(p)} ({q['club_name']}): {best(p['pos'])} {list(p['pos'])} | "
                                      f"{best(q['pos'])} {list(q['pos'])}")
        copy = d == 0 and p["careers"] == q["careers"] and p["pos"] == q["pos"] and p["club_name"] == q["club_name"]
        c["copied row (birth, career, club, positions as older)"] += copy
        if tag != "right" and len(ex["birth"]) < n_ex:
            ex["birth"].append(f"{name(p)}: {p['dob'][1]} | {q['dob'][1]} (expected difference {expect})")
        if want and (p["second"] in want or p["common"] in want):
            ex["named"].append(f"{name(p)}: born {p['dob']} | {q['dob']}; club {p['club_name']} | {q['club_name']}; "
                               f"joined {p['joined']} | {q['joined']}; career {fmt(p['careers'])} | "
                               f"{fmt(q['careers'])}; positions {list(p['pos'])} | {list(q['pos'])}")
    m = c["matched"]
    print(f"older {argv[1]}\nnewer {argv[2]}\nexpected raw birth difference {expect}; "
          f"raw birth differences (top 5): {diffs.most_common(5)}")
    for k, v in sorted(c.items()):
        print(f"  {k}: {v} ({100.0 * v / m:.1f} %)")
    for k, rows in ex.items():
        print(f"examples, {k}:")
        for r in rows:
            print("  " + r)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
