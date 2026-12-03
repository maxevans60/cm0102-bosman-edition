#!/usr/bin/env python3
"""Checks the real new players of a save against the list (0.8.0 slice 33, issue 208).

    real_players_check.py <save> <log of the run with RECOMP_REAL_PLAYERS_LOG=1> [--all] [--season Y]

Each "joined" line of the log names a row of the list and a staff id. The staff of the save must have his names, his
birth date and his nation, and his PA. Each player joined once. --all (the test aid RECOMP_REAL_PLAYERS_NOW=1): every
listed player joined or was held; the birth year is then the year that gives him the age of his entry in --season.
--season Y alone: every player of entry Y joined or was held (he can join up to two seasons late, so a save of Y + 2 is
the final check). Prints the clubs (his own, of his nation, none) and
faults an attribute out of range. Exit 1 on a fault.
"""
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, "tools", "save"))
import savfile

DAYS = (0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334)


def text(b, at):
    return b[at:at + 51].split(b"\0")[0].decode("latin-1")


def records(sav, part, size):
    b = sav.read_member(part)
    return [b[o:o + size] for o in range(0, len(b), size)]


def main(argv):
    all_due = "--all" in argv
    season = int(argv[argv.index("--season") + 1]) if "--season" in argv else None
    save, log = argv[:2]
    if all_due and season is None:
        raise SystemExit("--all needs --season")
    path = os.path.join(REPO, "docs", "research", "real-players-0.8.0", "real_players.tsv")
    with open(path, encoding="latin-1", newline="\n") as f:
        rows = [x.rstrip("\n").split("\t") for x in f][1:]
    cols, rows = rows[0], [dict(zip(rows[0], r)) for r in rows[1:]]
    with open(os.path.join(os.path.dirname(path), "real_player_nations.tsv"), encoding="latin-1", newline="\n") as f:
        other = dict(x.rstrip("\n").split("\t")[:2] for x in f.readlines()[2:])
    joined, held, kinds = {}, set(), {}
    for line in open(log, encoding="latin-1"):
        m = re.search(r"real players: joined: \S+ (\d+) staff (\d+) ([^:]+):", line)
        if m:
            i = int(m[1])
            if i in joined:
                raise SystemExit(f"player {i} joined twice")
            joined[i] = int(m[2])
            kinds[m[3]] = kinds.get(m[3], 0) + 1
        m = re.search(r"real players: held: (\d+) ", line)
        if m:
            held.add(int(m[1]))
    sav = savfile.Sav(save)
    faults = []
    names = []
    for part in ("first_names.dat", "second_names.dat", "common_names.dat"):
        b = sav.read_member(part)
        names.append({struct.unpack_from("<i", b, o + 0x33)[0]: text(b, o) for o in range(0, len(b), 0x3c)})
    nations = {struct.unpack_from("<i", r, 0)[0]: text(r, 4) for r in records(sav, "nation.dat", 0x122)}
    staff = {struct.unpack_from("<i", r, 0)[0]: r for r in records(sav, "staff.dat", 0x6e)}
    players = records(sav, "player.dat", 0x46)
    for i, sid in joined.items():
        want, s = rows[i], staff[sid]
        got = [names[k].get(struct.unpack_from("<i", s, 4 + 4 * k)[0], "") for k in range(3)]
        if got != [want["first"], want["second"], want["common"]]:
            faults.append(f"{i}: names {got}")
            continue
        y, mo, d = (int(x) for x in want["born"].split("-"))
        if all_due:
            y += season - int(want["entry"])
        if struct.unpack_from("<hH", s, 0x10) != (DAYS[mo - 1] + d - 1, y):
            faults.append(f"{i}: born {struct.unpack_from('<hH', s, 0x10)}")
        want_nation = want["nation"] if want["nation"] in nations.values() else other.get(want["nation"], want["nation"])
        got_nation = nations.get(struct.unpack_from("<i", s, 0x1a)[0])
        # The game can move a player with two nations to the second one, when he plays for it.
        if got_nation != want_nation and got_nation != want["nation2"]:
            faults.append(f"{i}: nation {got_nation}, not {want_nation}")
        p = players[struct.unpack_from("<i", s, 0x61)[0]]
        if struct.unpack_from("<h", p, 7)[0] != int(want["pa"]):
            faults.append(f"{i}: PA {struct.unpack_from('<h', p, 7)[0]}, not {want['pa']}")
        if any(not 1 <= p[o] <= 20 for o in (0x1b, 0x2f, 0x30, 0x36, 0x3b, 0x3c, 0x3d, 0x40, 0x44)):    # not converted
            faults.append(f"{i}: an attribute out of range")
    squads = {}
    for s in staff.values():
        c = struct.unpack_from("<i", s, 0x39)[0]
        if c >= 0 and struct.unpack_from("<i", s, 0x61)[0] >= 0:
            squads[c] = squads.get(c, 0) + 1
    print("clubs with more than 50 players:", sum(v > 50 for v in squads.values()))
    need = [i for i, r in enumerate(rows) if all_due or int(r["entry"]) == season]
    if season is not None:
        missing = [i for i in need if i not in joined and i not in held]
        print(f"{len(need)} due, {len(missing)} missing", missing[:20])
        faults += [f"{i}: did not join" for i in missing]
    print(f"{len(joined)} joined, {len(held)} held, clubs: {kinds}")
    for x in faults[:40]:
        print("FAULT", x)
    print(f"{len(faults)} faults")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
