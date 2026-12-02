#!/usr/bin/env python3
"""Reads every Update Team database and the original 3.9.68 data into one index for make_list.py (0.8.0 slice 31).

Usage: nice python3 -I tools/real_players/index.py <index folder> <folder of database folders> [...]

A database is named by its content (docs/research/rules-0.6.0/databases-signatures.tsv), never by its folder
name. A folder that the table does not know is left out, and so are the Summer databases (they take facts from
another game), 3.9.60, 3.9.65, October 2003 and September 2005 (LEFT_OUT says why). The years go back to the real ones with the birth and staff_history shifts of
databases-date-shifts.tsv. The data is input: every table read is checked against the file length (cmdb.py).

Writes <index folder>/rows.pkl: {"dbs": [{name, season, role}], "rows": {name: [tuple]}, "clubs": {name: {id:
(long, short, nation)}}, "careers": {name: {staff id: [(year, club id, loan, apps)]}}}. A row tuple is FIELDS.
"""
import collections
import csv
import hashlib
import os
import pickle
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
RULES = os.path.join(ROOT, "docs", "research", "rules-0.6.0")
sys.path.insert(0, os.path.join(ROOT, "tools", "seasons", "own_db"))
import cmdb  # noqa: E402

# mental: the 8 bytes at staff +0x56. player: the 12 position bytes and 42 attribute bytes at player +0x0f.
FIELDS = ("sid first second common day year nation nation2 club ca pa mental player").split()
# October 2003 and September 2005: it is not settled that the Update Team's permission covers them, and the list
# never uses another database maker's work. So no row, CA, PA, attribute, club or date comes from them.
LEFT_OUT = ("Summer ", "3.9.60", "3.9.65", "October 2003", "September 2005")


def read_tsv(name):
    with open(os.path.join(RULES, name), newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def sha(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def find(folders):
    """{database name: (signature row, folder)} of the known databases under the folders."""
    known = {(r["club_sha256"], r["staff_sha256"]): r for r in read_tsv("databases-signatures.tsv")}
    out = {}
    for top in folders:
        for at, dirs, files in os.walk(top):
            dirs.sort()
            if "club.dat" in files and "staff.dat" in files and "index.dat" in files:
                r = known.get((sha(os.path.join(at, "club.dat")), sha(os.path.join(at, "staff.dat"))))
                if r and r["data_season"] != "none" and not r["database"].startswith(LEFT_OUT):
                    out.setdefault(r["database"], (r, at))
    return out


def read(path, shifts):
    F = cmdb.Folder(path)
    fn, sn, cn = cmdb.names(F, 13), cmdb.names(F, 14), cmdb.names(F, 15)
    nations = {struct.unpack_from("<i", r, 0)[0]: cmdb.cstr(r, 4, 51) for r in F.rows(4)}
    clubs = {}
    for r in F.rows(0):
        i = struct.unpack_from("<i", r, 0)[0]
        clubs[i] = (cmdb.cstr(r, 4, 51), cmdb.cstr(r, 0x38, 26), nations.get(struct.unpack_from("<i", r, 0x53)[0], ""))
    fmt = F.idx[6]["ver"]
    if fmt not in (1, 2):
        raise SystemExit(f"{path}: staff table version {fmt}")
    if fmt == 1:        # the original: 157 bytes a row, the player row id at +0x91
        e = F.idx[6]
        b, size, n = F.raw[e["file"]], 157, e["count"]
        if e["off"] < 0 or e["off"] + n * size > len(b):
            raise SystemExit(f"{path}: the staff table runs past the end")
        rows = [memoryview(b)[e["off"] + i * size:e["off"] + (i + 1) * size] for i in range(n)]
        at_player = 0x91
    else:
        rows, at_player = F.rows(6), 0x61
    players = F.rows(10)
    birth, career = int(shifts["birth"]), int(shifts["staff_history"])
    out = []
    for r in rows:
        if not r[0x5f] & 2:
            continue
        p = struct.unpack_from("<i", r, at_player)[0]
        if not 0 <= p < len(players):
            continue
        sid, f, s, c = struct.unpack_from("<iiii", r, 0)
        day, year = struct.unpack_from("<hH", r, 0x10)
        n1, n2 = struct.unpack_from("<ii", r, 0x1a)
        ca, pa = struct.unpack_from("<hh", players[p], 5)
        out.append((sid, fn.get(f, ""), sn.get(s, ""), cn.get(c, "") if c > 0 else "", day,
                    year + birth if year > 1900 else 0, nations.get(n1, ""), nations.get(n2, ""),
                    struct.unpack_from("<i", r, 0x39)[0], ca, pa, bytes(r[0x56:0x5e]), bytes(players[p][0x0f:0x45])))
    careers = collections.defaultdict(list)
    if shifts["careers_kept"] == "0":           # a database that mixes two year conventions gives no careers
        for r in F.rows(17):
            _, sid, year, club = struct.unpack_from("<iiHi", r, 0)
            careers[sid].append((year + career, club, r[14], r[15]))
    return out, clubs, dict(careers)


def main(argv):
    if len(argv) < 3:
        raise SystemExit(__doc__)
    shifts = {r["database"]: r for r in read_tsv("databases-date-shifts.tsv")}
    found = find(argv[2:])
    data = {"dbs": [], "rows": {}, "clubs": {}, "careers": {}}
    for name, (r, path) in sorted(found.items(), key=lambda x: (x[1][0]["data_season"], x[1][0]["role"] != "season database", x[0])):
        data["dbs"].append({"name": name, "season": int(r["data_season"][:4]), "role": r["role"], "birth": int(shifts[name]["birth"])})
        data["rows"][name], data["clubs"][name], data["careers"][name] = read(path, shifts[name])
        print(name, len(data["rows"][name]), "players", len(data["clubs"][name]), "clubs", flush=True)
    want = [r["database"] for r in read_tsv("databases-signatures.tsv")
            if r["data_season"] != "none" and not r["database"].startswith(LEFT_OUT)]
    for name in sorted(set(want) - set(found)):
        print("not found:", name)
    os.makedirs(argv[1], exist_ok=True)
    with open(os.path.join(argv[1], "rows.pkl"), "wb") as f:
        pickle.dump(data, f, protocol=4)


if __name__ == "__main__":
    main(sys.argv)
